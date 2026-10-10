#include "spica_input.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const spica_input_key_binding_t keys[] = {
    {100u, SPICA_INPUT_PAGE_NEXT}, {200u, SPICA_INPUT_BACK}
};
static const spica_input_touch_zone_t zones[] = {
    {0u, 0u, 100u, 100u, SPICA_INPUT_CONFIRM}
};

static void init(spica_input_mapper_t *m)
{
    assert(spica_input_mapper_init(m, keys, 2u, zones, 1u,
                                   (spica_input_timing_t){300u, 100u}) == SPICA_OK);
}

static void expect(spica_input_mapper_t *m, spica_input_action_t action,
                   bool pressed, bool repeat, uint64_t at)
{
    spica_input_event_t e;
    assert(spica_input_poll(m, &e) == SPICA_OK);
    assert(e.action == action && e.pressed == pressed && e.repeated == repeat &&
           e.monotonic_ms == at);
}

static void test_replay(void)
{
    spica_input_mapper_t m;
    char line[128];
    FILE *f = fopen("tests/fixtures/ride.input", "r");
    spica_input_replay_record_t rec;
    assert(f != NULL);
    init(&m);
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#') continue;
        assert(spica_input_replay_parse(line, &rec) == SPICA_OK);
        assert(spica_input_replay_apply(&m, &rec) == SPICA_OK);
    }
    fclose(f);
    expect(&m, SPICA_INPUT_PAGE_NEXT, true, false, 0u);
    expect(&m, SPICA_INPUT_PAGE_NEXT, true, true, 300u);
    expect(&m, SPICA_INPUT_PAGE_NEXT, true, true, 400u);
    expect(&m, SPICA_INPUT_PAGE_NEXT, false, false, 450u);
    expect(&m, SPICA_INPUT_CONFIRM, true, false, 500u);
    expect(&m, SPICA_INPUT_CONFIRM, false, false, 550u);
    expect(&m, SPICA_INPUT_BACK, true, false, 600u);
    expect(&m, SPICA_INPUT_BACK, false, false, 620u);
    assert(spica_input_poll(&m, &(spica_input_event_t){0}) == SPICA_ERR_AGAIN);
}

static void test_validation_and_state(void)
{
    spica_input_mapper_t m;
    spica_input_replay_record_t rec;
    spica_input_key_binding_t dup[] = {{1u, SPICA_INPUT_BACK}, {1u, SPICA_INPUT_CONFIRM}};
    assert(spica_input_mapper_init(NULL, keys, 2u, zones, 1u,
                                   (spica_input_timing_t){1u, 1u}) == SPICA_ERR_INVALID);
    assert(spica_input_mapper_init(&m, dup, 2u, zones, 1u,
                                   (spica_input_timing_t){1u, 1u}) == SPICA_ERR_INVALID);
    assert(spica_input_mapper_init(&m, keys, 2u, zones, 1u,
                                   (spica_input_timing_t){0u, 1u}) == SPICA_ERR_INVALID);
    init(&m);
    assert(spica_input_feed_key(&m, 999u, true, 9u) == SPICA_OK);
    assert(spica_input_feed_key(&m, 100u, true, 20u) == SPICA_OK);
    assert(spica_input_advance(&m, 19u) == SPICA_ERR_INVALID);
    assert(spica_input_feed_key(&m, 100u, false, 50u) == SPICA_OK);
    expect(&m, SPICA_INPUT_PAGE_NEXT, true, false, 20u);
    expect(&m, SPICA_INPUT_PAGE_NEXT, false, false, 50u);
    assert(spica_input_replay_parse("0 KEY -1 DOWN", &rec) == SPICA_ERR_INVALID);
    assert(spica_input_replay_parse("0 KEY 4294967296 DOWN", &rec) == SPICA_ERR_INVALID);
    assert(spica_input_replay_parse("0 TOUCH MOVE 65536 4", &rec) == SPICA_ERR_INVALID);
    assert(spica_input_replay_parse("0 TICK extra", &rec) == SPICA_ERR_INVALID);
    assert(spica_input_replay_parse("zzz TICK", &rec) == SPICA_ERR_INVALID);
    assert(spica_input_replay_parse("0 KEY 12 LEFT", &rec) == SPICA_ERR_INVALID);
    assert(spica_input_replay_parse("0 TOUCH DOWN 4 8", &rec) == SPICA_OK);
}

static void test_queue_resume_and_bounded_repeats(void)
{
    spica_input_mapper_t m;
    unsigned i;
    init(&m);
    assert(spica_input_feed_key(&m, 100u, true, 0u) == SPICA_OK);
    assert(spica_input_advance(&m, 5000u) == SPICA_ERR_AGAIN);
    assert(m.queue_count == SPICA_INPUT_EVENT_QUEUE_CAPACITY);
    expect(&m, SPICA_INPUT_PAGE_NEXT, true, false, 0u);
    for (i = 0u; i < 15u; ++i)
        expect(&m, SPICA_INPUT_PAGE_NEXT, true, true, 300u + i * 100u);
    assert(spica_input_advance(&m, 1600u) == SPICA_ERR_INVALID);
    assert(spica_input_advance(&m, 5000u) == SPICA_ERR_AGAIN);
    assert(m.queue_count == SPICA_INPUT_EVENT_QUEUE_CAPACITY);
    for (i = 15u; i < 31u; ++i)
        expect(&m, SPICA_INPUT_PAGE_NEXT, true, true, 300u + i * 100u);
    assert(spica_input_advance(&m, 5000u) == SPICA_ERR_AGAIN);
    for (i = 31u; i < 47u; ++i)
        expect(&m, SPICA_INPUT_PAGE_NEXT, true, true, 300u + i * 100u);
    assert(spica_input_advance(&m, 5000u) == SPICA_OK);
    expect(&m, SPICA_INPUT_PAGE_NEXT, true, true, 5000u);
    assert(spica_input_feed_key(&m, 100u, false, 5000u) == SPICA_OK);
    expect(&m, SPICA_INPUT_PAGE_NEXT, false, false, 5000u);
}

int main(void)
{
    test_replay();
    test_validation_and_state();
    test_queue_resume_and_bounded_repeats();
    puts("Spica input host tests: OK");
    return 0;
}
