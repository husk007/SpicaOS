#include "spica_power.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static spica_power_presence_t presence(char c)
{
    if (c == 'P') return SPICA_POWER_PRESENT;
    if (c == 'A') return SPICA_POWER_ABSENT;
    assert(c == 'U');
    return SPICA_POWER_UNKNOWN;
}

static spica_charge_state_t charge(char c)
{
    if (c == 'C') return SPICA_CHARGE_CHARGING;
    if (c == 'D') return SPICA_CHARGE_DISCHARGING;
    if (c == 'F') return SPICA_CHARGE_FULL;
    if (c == 'N') return SPICA_CHARGE_NOT_CHARGING;
    assert(c == 'U');
    return SPICA_CHARGE_UNKNOWN;
}

static void test_replay(void)
{
    FILE *f = fopen("tests/fixtures/power_trace.txt", "r");
    char line[160], action[24], pct_text[16], bat, ch, ext, expected;
    int percentage, expected_percent, rows = 0;
    unsigned long long now;
    spica_power_monitor_t m;
    assert(f && spica_power_monitor_init(&m, 500));
    while (fgets(line, sizeof(line), f)) {
        spica_power_sample_t s;
        spica_power_snapshot_t snap;
        if (line[0] == '#' || line[0] == '\n') continue;
        assert(sscanf(line, "%llu %23s %c %15s %c %c %c %d", &now,
                      action, &bat, pct_text, &ch, &ext, &expected,
                      &expected_percent) == 8);
        percentage = strcmp(pct_text, "-") == 0 ? -1 : atoi(pct_text);
        if (strcmp(action, "sample") == 0) {
            s.battery = presence(bat);
            s.percent_valid = percentage >= 0;
            s.percent = s.percent_valid ? (uint8_t)percentage : 0;
            s.charge = charge(ch);
            s.external_power = presence(ext);
            assert(spica_power_monitor_update(&m, &s, (uint64_t)now));
        } else if (strcmp(action, "unavailable") == 0) {
            spica_power_monitor_unavailable(&m);
        } else assert(strcmp(action, "tick") == 0);
        snap = spica_power_monitor_read(&m, (uint64_t)now);
        assert(snap.available == (expected == 'F'));
        assert(snap.stale == (expected == 'S'));
        assert((snap.sample.percent_valid ? (int)snap.sample.percent : -1) == expected_percent);
        ++rows;
    }
    assert(rows == 6);
    assert(fclose(f) == 0);
}

static void test_validation(void)
{
    spica_power_monitor_t m;
    spica_power_sample_t s = {SPICA_POWER_PRESENT, true, 40,
                              SPICA_CHARGE_DISCHARGING, SPICA_POWER_ABSENT};
    spica_power_snapshot_t snap;
    assert(!spica_power_monitor_init(NULL, 50));
    assert(!spica_power_monitor_init(&m, 0));
    assert(spica_power_monitor_init(&m, 100));
    snap = spica_power_monitor_read(&m, 0);
    assert(!snap.available && !snap.stale);
    assert(!spica_power_monitor_update(NULL, &s, 4));
    assert(!spica_power_monitor_update(&m, NULL, 4));
    s.percent = 101;
    assert(!spica_power_monitor_update(&m, &s, 4));
    s.percent = 40;
    s.battery = SPICA_POWER_ABSENT;
    assert(!spica_power_monitor_update(&m, &s, 4));
    s.battery = SPICA_POWER_PRESENT;
    s.charge = (spica_charge_state_t)55;
    assert(!spica_power_monitor_update(&m, &s, 4));
    s.charge = SPICA_CHARGE_DISCHARGING;
    s.external_power = (spica_power_presence_t)6;
    assert(!spica_power_monitor_update(&m, &s, 4));
    s.external_power = SPICA_POWER_ABSENT;
    assert(spica_power_monitor_update(&m, &s, 4));
    assert(!spica_power_monitor_update(&m, &s, 3));
    snap = spica_power_monitor_read(&m, 4);
    assert(snap.available && snap.sample.percent == 40);
    snap = spica_power_monitor_read(&m, 3);
    assert(!snap.available && snap.stale && !snap.sample.percent_valid);
    snap = spica_power_monitor_read(&m, 104);
    assert(snap.available);
    snap = spica_power_monitor_read(&m, 105);
    assert(!snap.available && snap.stale);
    spica_power_monitor_unavailable(&m);
    snap = spica_power_monitor_read(&m, 50);
    assert(!snap.available && snap.stale);
    assert(spica_power_monitor_update(&m, &s, 106));
    assert(spica_power_monitor_read(&m, 106).available);
}

static void test_policy(void)
{
    spica_power_policy_t p = spica_power_policy_default();
    spica_power_policy_result_t r;
    spica_power_snapshot_t s = {0};
    assert(!p.allow_blank && p.dim_after_ms == 30000);
    assert(spica_power_policy_evaluate(&s, &p, 10000, 0, false, &r));
    assert(r.display == SPICA_DISPLAY_KEEP && !r.sensor_reliable && !r.low_battery_warning);
    s.available = true;
    s.sample.battery = SPICA_POWER_PRESENT;
    s.sample.percent_valid = true;
    s.sample.percent = 10;
    s.sample.charge = SPICA_CHARGE_DISCHARGING;
    s.sample.external_power = SPICA_POWER_ABSENT;
    assert(spica_power_policy_evaluate(&s, &p, 30000, 0, false, &r));
    assert(r.display == SPICA_DISPLAY_DIM && r.low_battery_warning && r.sensor_reliable);
    assert(spica_power_policy_evaluate(&s, &p, 200000, 0, false, &r));
    assert(r.display == SPICA_DISPLAY_DIM); /* Blanking opt-in only. */
    p.allow_blank = true;
    assert(spica_power_policy_evaluate(&s, &p, 200000, 0, false, &r));
    assert(r.display == SPICA_DISPLAY_BLANK);
    assert(spica_power_policy_evaluate(&s, &p, 200000, 0, true, &r));
    assert(r.display == SPICA_DISPLAY_KEEP);
    assert(spica_power_policy_evaluate(&s, &p, 4, 100, false, &r));
    assert(r.display == SPICA_DISPLAY_KEEP); /* Monotonic clock rollback. */
    s.sample.external_power = SPICA_POWER_PRESENT;
    assert(spica_power_policy_evaluate(&s, &p, 0, 0, false, &r));
    assert(!r.low_battery_warning);
    s.sample.external_power = SPICA_POWER_UNKNOWN;
    s.stale = true;
    assert(spica_power_policy_evaluate(&s, &p, 0, 0, false, &r));
    assert(!r.low_battery_warning && !r.sensor_reliable);
    p.blank_after_ms = p.dim_after_ms;
    assert(!spica_power_policy_evaluate(&s, &p, 0, 0, false, &r));
    p.blank_after_ms = 120000;
    p.low_battery_percent = 101;
    assert(!spica_power_policy_evaluate(&s, &p, 0, 0, false, &r));
    assert(!spica_power_policy_evaluate(&s, &p, 0, 0, false, NULL));
}

int main(void)
{
    test_replay();
    test_validation();
    test_policy();
    puts("Spica power host tests: OK");
    return 0;
}
