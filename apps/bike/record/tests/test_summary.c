#define _POSIX_C_SOURCE 200809L
#include "spica_record_summary.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void expect(int dirfd, const char *gpx, const char *name,
                   const spica_record_publish_info_t *p,
                   const spica_ride_metrics_t *m, spica_store_code_t code)
{
    spica_store_status_t r = spica_record_summary_save(dirfd, gpx, name, p, m);
    if (r.code != code) {
        fprintf(stderr, "summary %s: expected %d, got %d errno %d\n",
                name, (int)code, (int)r.code, r.sys_errno);
        abort();
    }
}

static uint32_t fnv1a(const unsigned char *bytes, size_t length)
{
    uint32_t value = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < length; ++i)
        value = (value ^ bytes[i]) * UINT32_C(16777619);
    return value;
}

static void verify(int dirfd, const char *name, const char *needle)
{
    char text[1024];
    ssize_t n;
    int fd = openat(dirfd, name, O_RDONLY | O_NOFOLLOW);
    assert(fd >= 0);
    n = read(fd, text, sizeof(text) - 1u);
    assert(n > 0 && (size_t)n < sizeof(text));
    text[n] = 0;
    assert(strstr(text, "SPICA_RIDE_SUMMARY_V1\n") == text);
    assert(strstr(text, needle) != NULL);
    {
        const char *checksum = strstr(text, "fnv1a=");
        unsigned expected;
        int matched = 0;
        assert(checksum != NULL);
        assert(sscanf(checksum, "fnv1a=%8x%n", &expected, &matched) == 1);
        assert(matched > 0 && checksum[matched] == '\n' &&
               checksum[matched + 1] == '\0');
        assert(fnv1a((const unsigned char *)text,
                     (size_t)(checksum - text)) == (uint32_t)expected);
    }
    assert(close(fd) == 0);
}

int main(void)
{
    char directory[] = "/tmp/spica-summary-XXXXXX";
    spica_record_publish_info_t pub = {0};
    spica_ride_metrics_t metrics = {0};
    int dirfd, fd;
    assert(mkdtemp(directory) != NULL);
    dirfd = open(directory, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    fd = openat(dirfd, "ride.gpx", O_CREAT | O_EXCL | O_WRONLY, 0600);
    assert(fd >= 0);
    assert(write(fd, "<gpx/>\n", 7) == 7 && close(fd) == 0);
    pub.source.finished = true;
    pub.source.points = 3;
    pub.source.segments = 2;
    pub.source.last_utc_ms = INT64_C(1792746000000);
    metrics.state = SPICA_RIDE_STOPPED;
    metrics.distance_m = 1234.5;
    metrics.elapsed_ms = 90000;
    metrics.moving_ms = 80000;
    metrics.average_speed_mps = 2.5f;
    metrics.max_speed_mps = 7.5f;
    expect(dirfd, "ride.gpx", "ride.summary", &pub, &metrics, SPICA_STORE_OK);
    verify(dirfd, "ride.summary", "distance_m=1234.500\n");
    verify(dirfd, "ride.summary", "status=finished\n");
    /* Force carry into the integer part without involving process locale. */
    metrics.distance_m = 1234.9996;
    expect(dirfd, "ride.gpx", "rounding.summary", &pub, &metrics, SPICA_STORE_OK);
    verify(dirfd, "rounding.summary", "distance_m=1235.000\n");
    metrics.distance_m = 1234.5;
    /* Try a genuine comma-decimal locale when the host provides one.  C/Posix
     * remains mandatory; the optional locale branch must never affect V1. */
    {
        static const char *const candidates[] = {
            "pl_PL.UTF-8", "pl_PL.utf8", "de_DE.UTF-8", "de_DE.utf8",
            "fr_FR.UTF-8", "fr_FR.utf8", "pl_PL", "de_DE", "fr_FR"
        };
        char previous[128];
        const char *current = setlocale(LC_NUMERIC, NULL);
        size_t i;
        int have_comma = 0;
        assert(current != NULL && strlen(current) < sizeof(previous));
        strcpy(previous, current);
        for (i = 0; i < sizeof(candidates)/sizeof(candidates[0]); ++i) {
            if (setlocale(LC_NUMERIC, candidates[i]) != NULL &&
                strcmp(localeconv()->decimal_point, ".") != 0) {
                have_comma = 1;
                break;
            }
        }
        if (have_comma) {
            expect(dirfd, "ride.gpx", "locale.summary", &pub, &metrics,
                   SPICA_STORE_OK);
            verify(dirfd, "locale.summary", "distance_m=1234.500\n");
            verify(dirfd, "locale.summary", "average_speed_mps=2.500\n");
            verify(dirfd, "locale.summary", "max_speed_mps=7.500\n");
        } else {
            puts("summary comma-decimal locale: SKIP (not installed)");
        }
        assert(setlocale(LC_NUMERIC, previous) != NULL);
    }
    expect(dirfd, "ride.gpx", "ride.summary", &pub, &metrics, SPICA_STORE_BUSY);
    assert(symlinkat("ride.summary", dirfd, "link.summary") == 0);
    expect(dirfd, "ride.gpx", "link.summary", &pub, &metrics, SPICA_STORE_BUSY);
    assert(unlinkat(dirfd, "link.summary", 0) == 0);
    pub.source.finished = false;
    pub.recovered = true;
    expect(dirfd, "ride.gpx", "recovered.summary", &pub, NULL, SPICA_STORE_OK);
    verify(dirfd, "recovered.summary", "metrics=unavailable\n");
    verify(dirfd, "recovered.summary", "status=recovered\n");
    pub.recovered = false; pub.source.finished = true;
    assert(spica_record_summary_save_continued(dirfd,"ride.gpx","continued.summary",&pub).code==SPICA_STORE_OK);
    verify(dirfd,"continued.summary","status=continued_after_restart\n");
    verify(dirfd,"continued.summary","metrics=unavailable\n");
    expect(dirfd,"ride.gpx","wrong.summary",&pub,NULL,SPICA_STORE_INVALID);
    pub.recovered = true; pub.source.finished = false;
    assert(spica_record_summary_save_continued(dirfd,"ride.gpx","wrong.summary",&pub).code==SPICA_STORE_INVALID);
    expect(dirfd, "ride.gpx", "incorrect.summary", &pub, &metrics, SPICA_STORE_INVALID);
    pub.recovered = false;
    expect(dirfd, "ride.gpx", "incorrect.summary", &pub, &metrics, SPICA_STORE_INVALID);
    pub.source.finished = true;
    metrics.distance_m = NAN;
    expect(dirfd, "ride.gpx", "invalid.summary", &pub, &metrics, SPICA_STORE_INVALID);
    metrics.distance_m = 1000000000000.1;
    expect(dirfd, "ride.gpx", "invalid.summary", &pub, &metrics, SPICA_STORE_INVALID);
    metrics.distance_m = 1234.5;
    metrics.moving_ms = 90001;
    expect(dirfd, "ride.gpx", "invalid.summary", &pub, &metrics, SPICA_STORE_INVALID);
    metrics.moving_ms = 80000;
    expect(dirfd, "../ride.gpx", "invalid.summary", &pub, &metrics, SPICA_STORE_INVALID);
    expect(dirfd, "ride.gpx", "../invalid.summary", &pub, &metrics, SPICA_STORE_INVALID);
    expect(dirfd, "missing.gpx", "missing.summary", &pub, &metrics, SPICA_STORE_MISSING);
    assert(symlinkat("ride.gpx", dirfd, "symlink.gpx") == 0);
    expect(dirfd, "symlink.gpx", "symlink.summary", &pub, &metrics, SPICA_STORE_IO);
    assert(unlinkat(dirfd, "symlink.gpx", 0) == 0);
    fd = openat(dirfd, ".blocked.summary.pending", O_CREAT | O_EXCL | O_WRONLY, 0600);
    assert(fd >= 0 && close(fd) == 0);
    expect(dirfd, "ride.gpx", "blocked.summary", &pub, &metrics, SPICA_STORE_BUSY);
    assert(unlinkat(dirfd, ".blocked.summary.pending", 0) == 0);
    assert(close(dirfd) == 0);
    puts("GPX ride summary: PASS");
    return 0;
}
