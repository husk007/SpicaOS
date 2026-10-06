#ifndef SPICA_SIM_H
#define SPICA_SIM_H

#include "spica_services.h"

#define SPICA_SIM_QUEUE_CAPACITY 8u

typedef enum {
    SPICA_SIM_CLOCK = 0,
    SPICA_SIM_STORAGE,
    SPICA_SIM_DISPLAY,
    SPICA_SIM_INPUT,
    SPICA_SIM_POWER,
    SPICA_SIM_GPS,
    SPICA_SIM_SERVICE_COUNT
} spica_sim_service_id_t;

typedef struct {
    bool available[SPICA_SIM_SERVICE_COUNT];
    bool started[SPICA_SIM_SERVICE_COUNT];
    uint64_t monotonic_ms;
    int64_t unix_ms;
    spica_storage_info_t storage;
    spica_power_state_t power;
    spica_gps_fix_t gps_queue[SPICA_SIM_QUEUE_CAPACITY];
    size_t gps_count;
    size_t gps_index;
    spica_input_event_t input_queue[SPICA_SIM_QUEUE_CAPACITY];
    size_t input_count;
    size_t input_index;
    unsigned int frames_presented;
} spica_sim_t;

void spica_sim_init(spica_sim_t *sim);
void spica_sim_bind(spica_sim_t *sim, spica_services_t *services);
void spica_sim_set_available(spica_sim_t *sim, spica_sim_service_id_t service, bool available);
spica_result_t spica_sim_push_gps(spica_sim_t *sim, const spica_gps_fix_t *fix);
spica_result_t spica_sim_push_input(spica_sim_t *sim, const spica_input_event_t *event);

#endif
