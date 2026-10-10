#ifndef SPICA_INPUT_H
#define SPICA_INPUT_H

#include "spica_services.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SPICA_INPUT_MAX_KEY_BINDINGS 8u
#define SPICA_INPUT_MAX_TOUCH_ZONES 8u
#define SPICA_INPUT_MAX_HELD 8u
#define SPICA_INPUT_EVENT_QUEUE_CAPACITY 16u

typedef struct {
    uint32_t control_id;
    spica_input_action_t action;
} spica_input_key_binding_t;

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    spica_input_action_t action;
} spica_input_touch_zone_t;

typedef enum {
    SPICA_TOUCH_DOWN = 0,
    SPICA_TOUCH_MOVE,
    SPICA_TOUCH_UP
} spica_touch_phase_t;

typedef struct {
    uint32_t long_press_ms;
    uint32_t repeat_ms;
} spica_input_timing_t;

typedef struct {
    bool active;
    bool touch;
    uint32_t token;
    spica_input_action_t action;
    uint64_t pressed_ms;
    uint64_t next_repeat_ms;
} spica_input_held_t;

typedef struct {
    spica_input_key_binding_t keys[SPICA_INPUT_MAX_KEY_BINDINGS];
    size_t key_count;
    spica_input_touch_zone_t zones[SPICA_INPUT_MAX_TOUCH_ZONES];
    size_t zone_count;
    spica_input_timing_t timing;
    spica_input_held_t held[SPICA_INPUT_MAX_HELD];
    spica_input_event_t queue[SPICA_INPUT_EVENT_QUEUE_CAPACITY];
    size_t queue_head;
    size_t queue_count;
    uint64_t last_ms;
    bool has_time;
} spica_input_mapper_t;

typedef enum {
    SPICA_INPUT_REPLAY_KEY = 0,
    SPICA_INPUT_REPLAY_TOUCH,
    SPICA_INPUT_REPLAY_TICK
} spica_input_replay_kind_t;

typedef struct {
    spica_input_replay_kind_t kind;
    uint64_t monotonic_ms;
    uint32_t control_id;
    bool pressed;
    spica_touch_phase_t touch_phase;
    uint16_t x;
    uint16_t y;
} spica_input_replay_record_t;

spica_result_t spica_input_mapper_init(spica_input_mapper_t *mapper,
                                       const spica_input_key_binding_t *keys,
                                       size_t key_count,
                                       const spica_input_touch_zone_t *zones,
                                       size_t zone_count,
                                       spica_input_timing_t timing);
spica_result_t spica_input_feed_key(spica_input_mapper_t *mapper,
                                    uint32_t control_id,
                                    bool pressed,
                                    uint64_t monotonic_ms);
spica_result_t spica_input_feed_touch(spica_input_mapper_t *mapper,
                                      spica_touch_phase_t phase,
                                      uint16_t x,
                                      uint16_t y,
                                      uint64_t monotonic_ms);
spica_result_t spica_input_advance(spica_input_mapper_t *mapper, uint64_t monotonic_ms);
spica_result_t spica_input_poll(spica_input_mapper_t *mapper, spica_input_event_t *event);

spica_result_t spica_input_replay_parse(const char *line, spica_input_replay_record_t *record);
spica_result_t spica_input_replay_apply(spica_input_mapper_t *mapper,
                                        const spica_input_replay_record_t *record);

#endif
