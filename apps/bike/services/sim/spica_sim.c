#include "spica_sim.h"

#include <string.h>

static spica_result_t sim_start(spica_sim_t *sim, spica_sim_service_id_t service)
{
    if (sim == NULL || service >= SPICA_SIM_SERVICE_COUNT) {
        return SPICA_ERR_INVALID;
    }
    if (!sim->available[service]) {
        return SPICA_ERR_UNAVAILABLE;
    }
    sim->started[service] = true;
    return SPICA_OK;
}

static spica_result_t sim_stop(spica_sim_t *sim, spica_sim_service_id_t service)
{
    if (sim == NULL || service >= SPICA_SIM_SERVICE_COUNT) {
        return SPICA_ERR_INVALID;
    }
    sim->started[service] = false;
    return SPICA_OK;
}

static spica_result_t sim_ready(spica_sim_t *sim, spica_sim_service_id_t service)
{
    if (sim == NULL || service >= SPICA_SIM_SERVICE_COUNT) {
        return SPICA_ERR_INVALID;
    }
    if (!sim->available[service]) {
        return SPICA_ERR_UNAVAILABLE;
    }
    if (!sim->started[service]) {
        return SPICA_ERR_NOT_STARTED;
    }
    return SPICA_OK;
}

static spica_result_t clock_start(void *ctx) { return sim_start(ctx, SPICA_SIM_CLOCK); }
static spica_result_t clock_stop(void *ctx) { return sim_stop(ctx, SPICA_SIM_CLOCK); }
static spica_result_t storage_start(void *ctx) { return sim_start(ctx, SPICA_SIM_STORAGE); }
static spica_result_t storage_stop(void *ctx) { return sim_stop(ctx, SPICA_SIM_STORAGE); }
static spica_result_t display_start(void *ctx) { return sim_start(ctx, SPICA_SIM_DISPLAY); }
static spica_result_t display_stop(void *ctx) { return sim_stop(ctx, SPICA_SIM_DISPLAY); }
static spica_result_t input_start(void *ctx) { return sim_start(ctx, SPICA_SIM_INPUT); }
static spica_result_t input_stop(void *ctx) { return sim_stop(ctx, SPICA_SIM_INPUT); }
static spica_result_t power_start(void *ctx) { return sim_start(ctx, SPICA_SIM_POWER); }
static spica_result_t power_stop(void *ctx) { return sim_stop(ctx, SPICA_SIM_POWER); }
static spica_result_t gps_start(void *ctx) { return sim_start(ctx, SPICA_SIM_GPS); }
static spica_result_t gps_stop(void *ctx) { return sim_stop(ctx, SPICA_SIM_GPS); }

static spica_result_t clock_monotonic_ms(void *ctx, uint64_t *value)
{
    spica_sim_t *sim = ctx;
    spica_result_t result = sim_ready(sim, SPICA_SIM_CLOCK);
    if (result != SPICA_OK) return result;
    if (value == NULL) return SPICA_ERR_INVALID;
    *value = sim->monotonic_ms;
    return SPICA_OK;
}

static spica_result_t clock_unix_ms(void *ctx, int64_t *value)
{
    spica_sim_t *sim = ctx;
    spica_result_t result = sim_ready(sim, SPICA_SIM_CLOCK);
    if (result != SPICA_OK) return result;
    if (value == NULL) return SPICA_ERR_INVALID;
    *value = sim->unix_ms;
    return SPICA_OK;
}

static spica_result_t storage_get_info(void *ctx, spica_storage_info_t *info)
{
    spica_sim_t *sim = ctx;
    spica_result_t result = sim_ready(sim, SPICA_SIM_STORAGE);
    if (result != SPICA_OK) return result;
    if (info == NULL) return SPICA_ERR_INVALID;
    *info = sim->storage;
    return SPICA_OK;
}

static spica_result_t display_present(void *ctx, const spica_frame_t *frame)
{
    spica_sim_t *sim = ctx;
    spica_result_t result = sim_ready(sim, SPICA_SIM_DISPLAY);
    if (result != SPICA_OK) return result;
    if (frame == NULL || frame->pixels == NULL || frame->width == 0u || frame->height == 0u ||
        frame->format != SPICA_PIXEL_RGB565 || frame->stride_bytes < (uint32_t)frame->width * 2u) {
        return SPICA_ERR_INVALID;
    }
    sim->frames_presented++;
    return SPICA_OK;
}

static spica_result_t input_poll(void *ctx, spica_input_event_t *event)
{
    spica_sim_t *sim = ctx;
    spica_result_t result = sim_ready(sim, SPICA_SIM_INPUT);
    if (result != SPICA_OK) return result;
    if (event == NULL) return SPICA_ERR_INVALID;
    if (sim->input_index >= sim->input_count) return SPICA_ERR_AGAIN;
    *event = sim->input_queue[sim->input_index++];
    return SPICA_OK;
}

static spica_result_t power_read_state(void *ctx, spica_power_state_t *state)
{
    spica_sim_t *sim = ctx;
    spica_result_t result = sim_ready(sim, SPICA_SIM_POWER);
    if (result != SPICA_OK) return result;
    if (state == NULL) return SPICA_ERR_INVALID;
    *state = sim->power;
    return SPICA_OK;
}

static spica_result_t gps_next_fix(void *ctx, spica_gps_fix_t *fix)
{
    spica_sim_t *sim = ctx;
    spica_result_t result = sim_ready(sim, SPICA_SIM_GPS);
    if (result != SPICA_OK) return result;
    if (fix == NULL) return SPICA_ERR_INVALID;
    if (sim->gps_index >= sim->gps_count) return SPICA_ERR_END;
    *fix = sim->gps_queue[sim->gps_index++];
    return SPICA_OK;
}

void spica_sim_init(spica_sim_t *sim)
{
    size_t i;
    if (sim == NULL) return;
    memset(sim, 0, sizeof(*sim));
    for (i = 0; i < SPICA_SIM_SERVICE_COUNT; i++) sim->available[i] = true;
    sim->storage.available = true;
    sim->power.available = true;
}

void spica_sim_bind(spica_sim_t *sim, spica_services_t *services)
{
    if (sim == NULL || services == NULL) return;
    memset(services, 0, sizeof(*services));
    services->clock = (spica_clock_service_t){sim, clock_start, clock_stop, clock_monotonic_ms, clock_unix_ms};
    services->storage = (spica_storage_service_t){sim, storage_start, storage_stop, storage_get_info};
    services->display = (spica_display_service_t){sim, display_start, display_stop, display_present};
    services->input = (spica_input_service_t){sim, input_start, input_stop, input_poll};
    services->power = (spica_power_service_t){sim, power_start, power_stop, power_read_state};
    services->gps = (spica_gps_service_t){sim, gps_start, gps_stop, gps_next_fix};
}

void spica_sim_set_available(spica_sim_t *sim, spica_sim_service_id_t service, bool available)
{
    if (sim == NULL || service >= SPICA_SIM_SERVICE_COUNT) return;
    sim->available[service] = available;
    if (!available) sim->started[service] = false;
}

spica_result_t spica_sim_push_gps(spica_sim_t *sim, const spica_gps_fix_t *fix)
{
    if (sim == NULL || fix == NULL) return SPICA_ERR_INVALID;
    /* Finite buffer, but not a finite replay lifetime: reclaim only
     * consumed entries while preserving FIFO order for pending fixes. */
    if (sim->gps_count >= SPICA_SIM_QUEUE_CAPACITY && sim->gps_index > 0u) {
        size_t pending = sim->gps_count - sim->gps_index;
        memmove(sim->gps_queue, sim->gps_queue + sim->gps_index,
                pending * sizeof(sim->gps_queue[0]));
        sim->gps_count = pending;
        sim->gps_index = 0u;
    }
    if (sim->gps_count >= SPICA_SIM_QUEUE_CAPACITY) return SPICA_ERR_AGAIN;
    sim->gps_queue[sim->gps_count++] = *fix;
    return SPICA_OK;
}

spica_result_t spica_sim_push_input(spica_sim_t *sim, const spica_input_event_t *event)
{
    if (sim == NULL || event == NULL) return SPICA_ERR_INVALID;
    if (sim->input_count >= SPICA_SIM_QUEUE_CAPACITY && sim->input_index > 0u) {
        size_t pending = sim->input_count - sim->input_index;
        memmove(sim->input_queue, sim->input_queue + sim->input_index,
                pending * sizeof(sim->input_queue[0]));
        sim->input_count = pending;
        sim->input_index = 0u;
    }
    if (sim->input_count >= SPICA_SIM_QUEUE_CAPACITY) return SPICA_ERR_AGAIN;
    sim->input_queue[sim->input_count++] = *event;
    return SPICA_OK;
}
