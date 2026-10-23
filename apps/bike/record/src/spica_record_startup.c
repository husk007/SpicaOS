#include "spica_record_startup.h"

#include <string.h>

static spica_store_status_t store_status(spica_store_code_t code)
{
    spica_store_status_t s = {code, 0};
    return s;
}

static spica_owner_result_t invalid_owner(void)
{
    spica_owner_result_t r = {SPICA_ERR_INVALID, {SPICA_STORE_INVALID, 0}};
    return r;
}

static bool simple_name(const char *s)
{
    size_t i;
    if (!s) return false;
    for (i = 0u; i <= SPICA_STORE_MAX_NAME; ++i) {
        char c = s[i];
        if (!c) return i != 0u && !(i == 1u && s[0] == '.') &&
                       !(i == 2u && s[0] == '.' && s[1] == '.');
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.'))
            return false;
    }
    return false;
}

spica_store_status_t spica_record_startup_scan(int dirfd,
    const char *journal_name, spica_record_startup_t *startup)
{
    spica_store_status_t result;
    if (!startup) return store_status(SPICA_STORE_INVALID);
    memset(startup, 0, sizeof(*startup));
    startup->dirfd = -1;
    startup->kind = SPICA_STARTUP_UNSAFE;
    startup->inspection = store_status(SPICA_STORE_INVALID);
    if (dirfd < 0 || !simple_name(journal_name))
        return startup->inspection;

    result = spica_record_recovery_inspect(dirfd, journal_name,
                                            &startup->observed);
    startup->inspection = result;
    if (result.code == SPICA_STORE_MISSING) {
        startup->kind = SPICA_STARTUP_ABSENT;
    } else if (result.code == SPICA_STORE_OK ||
               result.code == SPICA_STORE_TORN_TAIL) {
        if (startup->observed.probe_code != result.code ||
            startup->observed.source.verified_bytes == 0u ||
            (result.code == SPICA_STORE_TORN_TAIL &&
             (startup->observed.source.finished ||
              !startup->observed.source.torn_tail)) ||
            (result.code == SPICA_STORE_OK &&
             startup->observed.source.torn_tail)) {
            startup->inspection = store_status(SPICA_STORE_CORRUPT);
            return startup->inspection;
        }
        startup->kind = startup->observed.source.finished ?
            SPICA_STARTUP_FINISHED :
            (result.code == SPICA_STORE_TORN_TAIL ?
             SPICA_STARTUP_TORN_UNFINISHED :
             SPICA_STARTUP_CLEAN_UNFINISHED);
    } else {
        return result;
    }
    startup->dirfd = dirfd;
    memcpy(startup->journal_name, journal_name, strlen(journal_name) + 1u);
    startup->scanned = true;
    return result;
}

spica_store_status_t spica_record_startup_recover(
    const spica_record_startup_t *startup, const char *gpx_name,
    const char *summary_name, bool approved,
    spica_record_publish_info_t *publication)
{
    if (publication) memset(publication, 0, sizeof(*publication));
    if (!startup || !startup->scanned || startup->dirfd < 0 || !approved ||
        !publication || (startup->kind != SPICA_STARTUP_CLEAN_UNFINISHED &&
                         startup->kind != SPICA_STARTUP_TORN_UNFINISHED))
        return store_status(SPICA_STORE_INVALID);
    return spica_record_recovery_publish(
        startup->dirfd, startup->journal_name, gpx_name, summary_name,
        &startup->observed, true, publication);
}

spica_owner_result_t spica_record_startup_new_ride(
    const spica_record_startup_t *startup, spica_ride_owner_t *owner,
    const char *new_journal_name, const char *gpx_name,
    const char *summary_name, bool approved_leave_previous,
    const spica_ride_config_t *ride_config,
    const spica_gpx_config_t *gpx_config,
    uint32_t checkpoint_interval_ms, uint64_t now_ms)
{
    if (!startup || !startup->scanned || startup->dirfd < 0 || !owner ||
        !simple_name(new_journal_name) ||
        (startup->kind != SPICA_STARTUP_ABSENT &&
         strcmp(new_journal_name, startup->journal_name) == 0) ||
        ((startup->kind == SPICA_STARTUP_CLEAN_UNFINISHED ||
          startup->kind == SPICA_STARTUP_TORN_UNFINISHED) &&
         !approved_leave_previous) ||
        startup->kind == SPICA_STARTUP_UNSAFE)
        return invalid_owner();
    return spica_ride_owner_begin(owner, startup->dirfd, new_journal_name,
                                   gpx_name, summary_name, ride_config,
                                   gpx_config, checkpoint_interval_ms, now_ms);
}
