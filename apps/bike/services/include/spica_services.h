#ifndef SPICA_SERVICES_H
#define SPICA_SERVICES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    SPICA_OK = 0,
    SPICA_ERR_NOT_STARTED = -1,
    SPICA_ERR_UNAVAILABLE = -2,
    SPICA_ERR_INVALID = -3,
    SPICA_ERR_IO = -4,
    SPICA_ERR_AGAIN = -5,
    SPICA_ERR_END = -6
} spica_result_t;

typedef struct {
    bool valid;
    bool stale;
    double latitude_deg;
    double longitude_deg;
    float speed_mps;
    float heading_deg;
    float altitude_m;
    int64_t utc_ms;
    uint8_t fix_quality;
} spica_gps_fix_t;

typedef enum {
    SPICA_INPUT_START_STOP = 0,
    SPICA_INPUT_CONFIRM,
    SPICA_INPUT_BACK,
    SPICA_INPUT_PAGE_NEXT,
    SPICA_INPUT_PAGE_PREV
} spica_input_action_t;

typedef struct {
    spica_input_action_t action;
    bool pressed;
    bool repeated;
    uint64_t monotonic_ms;
} spica_input_event_t;

typedef enum {
    SPICA_PIXEL_RGB565 = 0
} spica_pixel_format_t;

typedef struct {
    const void *pixels;
    uint16_t width;
    uint16_t height;
    uint32_t stride_bytes;
    spica_pixel_format_t format;
} spica_frame_t;

typedef struct {
    bool available;
    bool read_only;
    uint64_t total_bytes;
    uint64_t free_bytes;
} spica_storage_info_t;

typedef struct {
    bool available;
    bool stale;
    uint8_t percent;
    bool charging;
    bool external_power;
} spica_power_state_t;

typedef struct {
    void *ctx;
    spica_result_t (*start)(void *ctx);
    spica_result_t (*stop)(void *ctx);
    spica_result_t (*next_fix)(void *ctx, spica_gps_fix_t *fix);
} spica_gps_service_t;

typedef struct {
    void *ctx;
    spica_result_t (*start)(void *ctx);
    spica_result_t (*stop)(void *ctx);
    spica_result_t (*poll)(void *ctx, spica_input_event_t *event);
} spica_input_service_t;

typedef struct {
    void *ctx;
    spica_result_t (*start)(void *ctx);
    spica_result_t (*stop)(void *ctx);
    spica_result_t (*present)(void *ctx, const spica_frame_t *frame);
} spica_display_service_t;

typedef struct {
    void *ctx;
    spica_result_t (*start)(void *ctx);
    spica_result_t (*stop)(void *ctx);
    spica_result_t (*get_info)(void *ctx, spica_storage_info_t *info);
} spica_storage_service_t;

typedef struct {
    void *ctx;
    spica_result_t (*start)(void *ctx);
    spica_result_t (*stop)(void *ctx);
    spica_result_t (*read_state)(void *ctx, spica_power_state_t *state);
} spica_power_service_t;

typedef struct {
    void *ctx;
    spica_result_t (*start)(void *ctx);
    spica_result_t (*stop)(void *ctx);
    spica_result_t (*monotonic_ms)(void *ctx, uint64_t *value);
    spica_result_t (*unix_ms)(void *ctx, int64_t *value);
} spica_clock_service_t;

typedef struct {
    spica_clock_service_t clock;
    spica_storage_service_t storage;
    spica_display_service_t display;
    spica_input_service_t input;
    spica_power_service_t power;
    spica_gps_service_t gps;
} spica_services_t;

spica_result_t spica_services_validate(const spica_services_t *services);
spica_result_t spica_services_start_all(spica_services_t *services);
void spica_services_stop_all(spica_services_t *services);
const char *spica_result_name(spica_result_t result);

#endif
