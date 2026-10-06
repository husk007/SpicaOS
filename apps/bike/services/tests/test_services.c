#include "spica_services.h"
#include "spica_sim.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_validation_and_rollback(void)
{
    spica_sim_t sim;
    spica_services_t services;
    size_t i;

    spica_sim_init(&sim);
    spica_sim_bind(&sim, &services);
    assert(spica_services_validate(&services) == SPICA_OK);

    spica_sim_set_available(&sim, SPICA_SIM_INPUT, false);
    assert(spica_services_start_all(&services) == SPICA_ERR_UNAVAILABLE);
    assert(!sim.started[SPICA_SIM_CLOCK]);
    assert(!sim.started[SPICA_SIM_STORAGE]);
    assert(!sim.started[SPICA_SIM_DISPLAY]);
    assert(!sim.started[SPICA_SIM_INPUT]);

    spica_sim_set_available(&sim, SPICA_SIM_INPUT, true);
    assert(spica_services_start_all(&services) == SPICA_OK);
    spica_services_stop_all(&services);
    for (i = 0; i < SPICA_SIM_SERVICE_COUNT; i++) {
        assert(!sim.started[i]);
    }
}

static void test_deterministic_services(void)
{
    static const uint16_t pixels[4] = {0u, 1u, 2u, 3u};
    const spica_gps_fix_t gps_fixture = {
        true, false, 52.2297, 21.0122, 8.5f, 91.0f, 112.0f, 1791133200000LL, 1u
    };
    const spica_input_event_t input_fixture = {
        SPICA_INPUT_PAGE_NEXT, true, false, 1234u
    };
    spica_sim_t sim;
    spica_services_t services;
    spica_gps_fix_t fix;
    spica_input_event_t event;
    spica_storage_info_t storage;
    spica_power_state_t power;
    spica_frame_t frame = {pixels, 2u, 2u, 4u, SPICA_PIXEL_RGB565};
    uint64_t monotonic_ms = 0;
    int64_t unix_ms = 0;

    spica_sim_init(&sim);
    sim.monotonic_ms = 1234u;
    sim.unix_ms = 1791133200000LL;
    sim.storage = (spica_storage_info_t){true, false, 1024u, 768u};
    sim.power = (spica_power_state_t){true, false, 73u, true, true};
    assert(spica_sim_push_gps(&sim, &gps_fixture) == SPICA_OK);
    assert(spica_sim_push_input(&sim, &input_fixture) == SPICA_OK);
    spica_sim_bind(&sim, &services);

    assert(services.gps.next_fix(services.gps.ctx, &fix) == SPICA_ERR_NOT_STARTED);
    assert(spica_services_start_all(&services) == SPICA_OK);
    assert(services.clock.monotonic_ms(services.clock.ctx, &monotonic_ms) == SPICA_OK);
    assert(services.clock.unix_ms(services.clock.ctx, &unix_ms) == SPICA_OK);
    assert(monotonic_ms == 1234u);
    assert(unix_ms == 1791133200000LL);
    assert(services.storage.get_info(services.storage.ctx, &storage) == SPICA_OK);
    assert(storage.available && storage.total_bytes == 1024u && storage.free_bytes == 768u);
    assert(services.power.read_state(services.power.ctx, &power) == SPICA_OK);
    assert(power.available && power.percent == 73u && power.charging && power.external_power);
    assert(services.input.poll(services.input.ctx, &event) == SPICA_OK);
    assert(event.action == SPICA_INPUT_PAGE_NEXT && event.monotonic_ms == 1234u);
    assert(services.input.poll(services.input.ctx, &event) == SPICA_ERR_AGAIN);
    assert(services.gps.next_fix(services.gps.ctx, &fix) == SPICA_OK);
    assert(fix.valid && fix.latitude_deg == gps_fixture.latitude_deg && fix.speed_mps == 8.5f);
    assert(services.gps.next_fix(services.gps.ctx, &fix) == SPICA_ERR_END);
    assert(services.display.present(services.display.ctx, &frame) == SPICA_OK);
    assert(sim.frames_presented == 1u);
    spica_services_stop_all(&services);
}

int main(void)
{
    test_validation_and_rollback();
    test_deterministic_services();
    assert(spica_result_name(SPICA_ERR_AGAIN)[0] == 'a');
    puts("Spica service host tests: OK");
    return 0;
}
