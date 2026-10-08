#include "spica_input.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static bool action_valid(spica_input_action_t action)
{
    return action >= SPICA_INPUT_START_STOP && action <= SPICA_INPUT_PAGE_PREV;
}

static spica_result_t enqueue(spica_input_mapper_t *m, spica_input_action_t a,
                              bool pressed, bool repeated, uint64_t when)
{
    size_t index;
    if (m->queue_count == SPICA_INPUT_EVENT_QUEUE_CAPACITY) return SPICA_ERR_AGAIN;
    index = (m->queue_head + m->queue_count) % SPICA_INPUT_EVENT_QUEUE_CAPACITY;
    m->queue[index] = (spica_input_event_t){a, pressed, repeated, when};
    ++m->queue_count;
    return SPICA_OK;
}

static uint64_t next_due(uint64_t now, uint32_t delta)
{
    return delta != 0u && UINT64_MAX - now >= delta ? now + delta : 0u;
}

static spica_input_held_t *find_held(spica_input_mapper_t *m, bool touch, uint32_t token)
{
    size_t i;
    for (i = 0; i < SPICA_INPUT_MAX_HELD; ++i)
        if (m->held[i].active && m->held[i].touch == touch && m->held[i].token == token)
            return &m->held[i];
    return NULL;
}

static spica_input_held_t *free_held(spica_input_mapper_t *m)
{
    size_t i;
    for (i = 0; i < SPICA_INPUT_MAX_HELD; ++i)
        if (!m->held[i].active) return &m->held[i];
    return NULL;
}

spica_result_t spica_input_mapper_init(spica_input_mapper_t *m,
    const spica_input_key_binding_t *keys, size_t key_count,
    const spica_input_touch_zone_t *zones, size_t zone_count, spica_input_timing_t timing)
{
    size_t i, j;
    if (!m || key_count > SPICA_INPUT_MAX_KEY_BINDINGS ||
        zone_count > SPICA_INPUT_MAX_TOUCH_ZONES ||
        (key_count && !keys) || (zone_count && !zones) ||
        (timing.repeat_ms && !timing.long_press_ms)) return SPICA_ERR_INVALID;
    for (i = 0; i < key_count; ++i) {
        if (!action_valid(keys[i].action)) return SPICA_ERR_INVALID;
        for (j = 0; j < i; ++j)
            if (keys[j].control_id == keys[i].control_id) return SPICA_ERR_INVALID;
    }
    for (i = 0; i < zone_count; ++i)
        if (!action_valid(zones[i].action) || !zones[i].width || !zones[i].height)
            return SPICA_ERR_INVALID;
    memset(m, 0, sizeof(*m));
    if (key_count) memcpy(m->keys, keys, key_count * sizeof(*keys));
    if (zone_count) memcpy(m->zones, zones, zone_count * sizeof(*zones));
    m->key_count = key_count;
    m->zone_count = zone_count;
    m->timing = timing;
    return SPICA_OK;
}

spica_result_t spica_input_advance(spica_input_mapper_t *m, uint64_t now)
{
    size_t i;
    if (!m || (m->has_time && now < m->last_ms)) return SPICA_ERR_INVALID;
    for (;;) {
        spica_input_held_t *due = NULL;
        for (i = 0; i < SPICA_INPUT_MAX_HELD; ++i) {
            spica_input_held_t *h = &m->held[i];
            if (h->active && h->next_repeat_ms && h->next_repeat_ms <= now &&
                (!due || h->next_repeat_ms < due->next_repeat_ms)) due = h;
        }
        if (!due) break;
        if (enqueue(m, due->action, true, true, due->next_repeat_ms) != SPICA_OK)
            return SPICA_ERR_AGAIN;
        m->last_ms = due->next_repeat_ms;
        m->has_time = true;
        due->next_repeat_ms = next_due(due->next_repeat_ms, m->timing.repeat_ms);
    }
    m->last_ms = now;
    m->has_time = true;
    return SPICA_OK;
}

static spica_result_t change_held(spica_input_mapper_t *m, bool touch,
                                  uint32_t token, spica_input_action_t action,
                                  bool pressed, uint64_t now)
{
    spica_input_held_t *h = find_held(m, touch, token);
    spica_result_t result;
    if (pressed) {
        if (h) return SPICA_OK;
        h = free_held(m);
        if (!h) return SPICA_ERR_AGAIN;
        result = enqueue(m, action, true, false, now);
        if (result != SPICA_OK) return result;
        *h = (spica_input_held_t){true, touch, token, action, now,
                                   next_due(now, m->timing.long_press_ms)};
    } else if (h) {
        result = enqueue(m, h->action, false, false, now);
        if (result != SPICA_OK) return result;
        memset(h, 0, sizeof(*h));
    }
    return SPICA_OK;
}

spica_result_t spica_input_feed_key(spica_input_mapper_t *m,
                                    uint32_t control_id, bool pressed, uint64_t now)
{
    size_t i;
    spica_result_t result = spica_input_advance(m, now);
    if (result != SPICA_OK) return result;
    for (i = 0; i < m->key_count; ++i)
        if (m->keys[i].control_id == control_id)
            return change_held(m, false, control_id, m->keys[i].action, pressed, now);
    return SPICA_OK;
}

spica_result_t spica_input_feed_touch(spica_input_mapper_t *m,
    spica_touch_phase_t phase, uint16_t x, uint16_t y, uint64_t now)
{
    size_t i;
    spica_result_t result;
    if (phase < SPICA_TOUCH_DOWN || phase > SPICA_TOUCH_UP) return SPICA_ERR_INVALID;
    result = spica_input_advance(m, now);
    if (result != SPICA_OK) return result;
    if (phase == SPICA_TOUCH_UP)
        return change_held(m, true, 0u, SPICA_INPUT_CONFIRM, false, now);
    if (phase == SPICA_TOUCH_MOVE || find_held(m, true, 0u)) return SPICA_OK;
    for (i = 0; i < m->zone_count; ++i) {
        const spica_input_touch_zone_t *z = &m->zones[i];
        if ((uint32_t)x >= z->x && (uint32_t)y >= z->y &&
            (uint32_t)x - z->x < z->width && (uint32_t)y - z->y < z->height)
            return change_held(m, true, 0u, z->action, true, now);
    }
    return SPICA_OK;
}

spica_result_t spica_input_poll(spica_input_mapper_t *m, spica_input_event_t *event)
{
    if (!m || !event) return SPICA_ERR_INVALID;
    if (!m->queue_count) return SPICA_ERR_AGAIN;
    *event = m->queue[m->queue_head];
    m->queue_head = (m->queue_head + 1u) % SPICA_INPUT_EVENT_QUEUE_CAPACITY;
    --m->queue_count;
    return SPICA_OK;
}

static bool parse_u64(const char *s, uint64_t *out)
{
    char *end;
    unsigned long long value;
    if (!s || !*s || !isdigit((unsigned char)*s)) return false;
    errno = 0;
    value = strtoull(s, &end, 10);
    if (errno || *end || value > UINT64_MAX) return false;
    *out = (uint64_t)value;
    return true;
}

static bool parse_u32(const char *s, uint32_t *out)
{
    uint64_t v;
    if (!parse_u64(s, &v) || v > UINT32_MAX) return false;
    *out = (uint32_t)v;
    return true;
}

spica_result_t spica_input_replay_parse(const char *line, spica_input_replay_record_t *out)
{
    char tokens[6][32];
    size_t count = 0u;
    const char *p = line;
    spica_input_replay_record_t r;
    uint32_t x, y;
    if (!line || !out) return SPICA_ERR_INVALID;
    memset(&r, 0, sizeof(r));
    while (*p) {
        size_t length = 0u;
        while (isspace((unsigned char)*p)) ++p;
        if (!*p || *p == '#') break;
        if (count == 6u) return SPICA_ERR_INVALID;
        while (p[length] && !isspace((unsigned char)p[length])) {
            if (length == sizeof(tokens[0]) - 1u) return SPICA_ERR_INVALID;
            ++length;
        }
        memcpy(tokens[count], p, length);
        tokens[count++][length] = '\0';
        p += length;
    }
    if (count < 2u || !parse_u64(tokens[0], &r.monotonic_ms)) return SPICA_ERR_INVALID;
    if (!strcmp(tokens[1], "TICK") && count == 2u) r.kind = SPICA_INPUT_REPLAY_TICK;
    else if (!strcmp(tokens[1], "KEY") && count == 4u &&
             parse_u32(tokens[2], &r.control_id) &&
             (!strcmp(tokens[3], "DOWN") || !strcmp(tokens[3], "UP"))) {
        r.kind = SPICA_INPUT_REPLAY_KEY;
        r.pressed = !strcmp(tokens[3], "DOWN");
    } else if (!strcmp(tokens[1], "TOUCH") && count == 5u &&
               parse_u32(tokens[3], &x) && x <= UINT16_MAX &&
               parse_u32(tokens[4], &y) && y <= UINT16_MAX) {
        r.kind = SPICA_INPUT_REPLAY_TOUCH;
        r.x = (uint16_t)x;
        r.y = (uint16_t)y;
        if (!strcmp(tokens[2], "DOWN")) r.touch_phase = SPICA_TOUCH_DOWN;
        else if (!strcmp(tokens[2], "MOVE")) r.touch_phase = SPICA_TOUCH_MOVE;
        else if (!strcmp(tokens[2], "UP")) r.touch_phase = SPICA_TOUCH_UP;
        else return SPICA_ERR_INVALID;
    } else return SPICA_ERR_INVALID;
    *out = r;
    return SPICA_OK;
}

spica_result_t spica_input_replay_apply(spica_input_mapper_t *m,
                                        const spica_input_replay_record_t *r)
{
    if (!m || !r) return SPICA_ERR_INVALID;
    switch (r->kind) {
    case SPICA_INPUT_REPLAY_KEY:
        return spica_input_feed_key(m, r->control_id, r->pressed, r->monotonic_ms);
    case SPICA_INPUT_REPLAY_TOUCH:
        return spica_input_feed_touch(m, r->touch_phase, r->x, r->y, r->monotonic_ms);
    case SPICA_INPUT_REPLAY_TICK:
        return spica_input_advance(m, r->monotonic_ms);
    default:
        return SPICA_ERR_INVALID;
    }
}
