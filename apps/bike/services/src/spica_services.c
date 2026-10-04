#include "spica_services.h"

static bool lifecycle_valid(void *ctx,
                            spica_result_t (*start)(void *),
                            spica_result_t (*stop)(void *))
{
    return ctx != NULL && start != NULL && stop != NULL;
}

spica_result_t spica_services_validate(const spica_services_t *services)
{
    if (services == NULL) {
        return SPICA_ERR_INVALID;
    }
    if (!lifecycle_valid(services->clock.ctx, services->clock.start, services->clock.stop) ||
        services->clock.monotonic_ms == NULL || services->clock.unix_ms == NULL) {
        return SPICA_ERR_INVALID;
    }
    if (!lifecycle_valid(services->storage.ctx, services->storage.start, services->storage.stop) ||
        services->storage.get_info == NULL) {
        return SPICA_ERR_INVALID;
    }
    if (!lifecycle_valid(services->display.ctx, services->display.start, services->display.stop) ||
        services->display.present == NULL) {
        return SPICA_ERR_INVALID;
    }
    if (!lifecycle_valid(services->input.ctx, services->input.start, services->input.stop) ||
        services->input.poll == NULL) {
        return SPICA_ERR_INVALID;
    }
    if (!lifecycle_valid(services->power.ctx, services->power.start, services->power.stop) ||
        services->power.read_state == NULL) {
        return SPICA_ERR_INVALID;
    }
    if (!lifecycle_valid(services->gps.ctx, services->gps.start, services->gps.stop) ||
        services->gps.next_fix == NULL) {
        return SPICA_ERR_INVALID;
    }
    return SPICA_OK;
}

spica_result_t spica_services_start_all(spica_services_t *services)
{
    spica_result_t result = spica_services_validate(services);
    if (result != SPICA_OK) {
        return result;
    }

    result = services->clock.start(services->clock.ctx);
    if (result != SPICA_OK) {
        return result;
    }
    result = services->storage.start(services->storage.ctx);
    if (result != SPICA_OK) {
        services->clock.stop(services->clock.ctx);
        return result;
    }
    result = services->display.start(services->display.ctx);
    if (result != SPICA_OK) {
        services->storage.stop(services->storage.ctx);
        services->clock.stop(services->clock.ctx);
        return result;
    }
    result = services->input.start(services->input.ctx);
    if (result != SPICA_OK) {
        services->display.stop(services->display.ctx);
        services->storage.stop(services->storage.ctx);
        services->clock.stop(services->clock.ctx);
        return result;
    }
    result = services->power.start(services->power.ctx);
    if (result != SPICA_OK) {
        services->input.stop(services->input.ctx);
        services->display.stop(services->display.ctx);
        services->storage.stop(services->storage.ctx);
        services->clock.stop(services->clock.ctx);
        return result;
    }
    result = services->gps.start(services->gps.ctx);
    if (result != SPICA_OK) {
        services->power.stop(services->power.ctx);
        services->input.stop(services->input.ctx);
        services->display.stop(services->display.ctx);
        services->storage.stop(services->storage.ctx);
        services->clock.stop(services->clock.ctx);
        return result;
    }

    return SPICA_OK;
}

void spica_services_stop_all(spica_services_t *services)
{
    if (spica_services_validate(services) != SPICA_OK) {
        return;
    }
    services->gps.stop(services->gps.ctx);
    services->power.stop(services->power.ctx);
    services->input.stop(services->input.ctx);
    services->display.stop(services->display.ctx);
    services->storage.stop(services->storage.ctx);
    services->clock.stop(services->clock.ctx);
}

const char *spica_result_name(spica_result_t result)
{
    switch (result) {
    case SPICA_OK:
        return "ok";
    case SPICA_ERR_NOT_STARTED:
        return "not-started";
    case SPICA_ERR_UNAVAILABLE:
        return "unavailable";
    case SPICA_ERR_INVALID:
        return "invalid";
    case SPICA_ERR_IO:
        return "io";
    case SPICA_ERR_AGAIN:
        return "again";
    case SPICA_ERR_END:
        return "end";
    default:
        return "unknown";
    }
}
