#include "spica_keys_owner.h"

#include <string.h>

static bool active(const spica_record_runtime_t *runtime)
{
    return runtime && runtime->state == SPICA_RUNTIME_RECORDING &&
           runtime->owner.state == SPICA_OWNER_ACTIVE &&
           (runtime->owner.ride.metrics.state == SPICA_RIDE_RECORDING ||
            runtime->owner.ride.metrics.state == SPICA_RIDE_PAUSED);
}

void spica_keys_owner_init(spica_keys_owner_t *adapter)
{
    if (!adapter) return;
    memset(adapter, 0, sizeof(*adapter));
    /* No guessed device MAP adapter or hardware key mapping. */
    spica_keys_init(&adapter->keys, false);
}

spica_result_t spica_keys_owner_input(spica_keys_owner_t *adapter,
    spica_record_runtime_t *runtime, const spica_input_event_t *event,
    uint64_t now_ms, spica_keys_intent_t *intent)
{
    spica_result_t result;
    spica_owner_result_t owner;
    spica_keys_intent_t command = SPICA_KEYS_NONE;
    if (intent) *intent = SPICA_KEYS_NONE;
    if (!adapter || !event || !intent || !runtime ||
        !adapter->keys.initialized || adapter->faulted)
        return SPICA_ERR_INVALID;
    /* This bridge must never turn a menu key into a journal create/repair.
     * A terminal/inconsistent live owner is NOT permission to dispatch. */
    if (runtime->state != SPICA_RUNTIME_RECORDING) return SPICA_ERR_AGAIN;
    if (!active(runtime)) {
        adapter->faulted = true;
        return SPICA_ERR_IO;
    }
    result = spica_keys_input(&adapter->keys, event, now_ms,
                              runtime->owner.ride.metrics.state, &command);
    if (result != SPICA_OK) {
        if (result != SPICA_ERR_AGAIN || adapter->keys.faulted)
            adapter->faulted = true;
        return result;
    }
    if (command != SPICA_KEYS_PAUSE && command != SPICA_KEYS_RESUME &&
        command != SPICA_KEYS_STOP) {
        *intent = command;
        return SPICA_OK;
    }
    /* No silent retry: one accepted key edge can cause one runtime write. */
    if (command == SPICA_KEYS_PAUSE)
        owner = spica_record_runtime_pause(runtime, now_ms);
    else if (command == SPICA_KEYS_RESUME)
        owner = spica_record_runtime_resume(runtime, now_ms);
    else
        owner = spica_record_runtime_stop(runtime, now_ms);
    if (owner.code != SPICA_OK ||
        (command == SPICA_KEYS_STOP ?
         (runtime->state != SPICA_RUNTIME_COMPLETE ||
          runtime->owner.state != SPICA_OWNER_COMPLETE ||
          runtime->owner.ride.metrics.state != SPICA_RIDE_STOPPED) :
         (runtime->state != SPICA_RUNTIME_RECORDING ||
          runtime->owner.state != SPICA_OWNER_ACTIVE ||
          runtime->owner.ride.metrics.state !=
              (command == SPICA_KEYS_PAUSE ? SPICA_RIDE_PAUSED :
                                              SPICA_RIDE_RECORDING)))) {
        adapter->faulted = true;
        /* Even a benign code with a contradictory terminal state is IO. */
        return owner.code == SPICA_OK || owner.code == SPICA_ERR_AGAIN ?
               SPICA_ERR_IO : owner.code;
    }
    *intent = command;
    return SPICA_OK;
}

bool spica_keys_owner_stop_pending(const spica_keys_owner_t *adapter,
                                   const spica_record_runtime_t *runtime)
{
    return adapter && adapter->keys.initialized && !adapter->faulted &&
           !adapter->keys.faulted && adapter->keys.stop_pending &&
           active(runtime);
}

bool spica_keys_owner_draw_stop(const spica_keys_owner_t *adapter,
                                const spica_record_runtime_t *runtime,
                                spica_canvas_t *canvas)
{
    spica_frame_t frame;
    if (!adapter || !canvas) return false;
    frame = spica_canvas_frame(canvas);
    if (!frame.pixels || frame.width != 320u || frame.height != 480u ||
        frame.format != SPICA_PIXEL_RGB565 || frame.stride_bytes < 640u)
        return false;
    if (!spica_keys_owner_stop_pending(adapter, runtime)) return true;
    /* A warning, not a STOP action. The actual stop remains behind the
     * fresh BACK release and CONFIRM press checked by spica_keys_input. */
    spica_canvas_rect(canvas, 8, 346, 304, 100, UINT16_C(0xfd20));
    spica_canvas_rect(canvas, 14, 352, 292, 88, UINT16_C(0x0821));
    (void)spica_canvas_text(canvas, 23, 362, "STOP RIDE?", 16u, 2u,
                            UINT16_C(0xffff));
    (void)spica_canvas_text(canvas, 23, 398, "RELEASE BACK, CONFIRM", 24u,
                            1u, UINT16_C(0xfd20));
    (void)spica_canvas_text(canvas, 23, 418, "BACK AGAIN CANCELS", 24u,
                            1u, UINT16_C(0xffff));
    return true;
}
