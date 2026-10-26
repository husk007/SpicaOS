#define _POSIX_C_SOURCE 200809L
#include "spica_record_probe.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define HEADER "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" \
               "<gpx version=\"1.1\" creator=\"SpicaBike\" " \
               "xmlns=\"http://www.topografix.com/GPX/1/1\">\n" \
               "<trk><name>SpicaBike</name><trkseg>\n"

/* One-shot POSIX close failure after the descriptor is really closed. */
static int fail_probe_close;
int __real_close(int fd);
int __wrap_close(int fd)
{
    int rc = __real_close(fd);
    if (rc == 0 && fail_probe_close) {
        fail_probe_close = 0;
        errno = EIO;
        return -1;
    }
    return rc;
}

static uint32_t hash(const unsigned char *data, size_t n)
{
    uint32_t v = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < n; ++i) v = (v ^ data[i]) * UINT32_C(16777619);
    return v;
}

static void write_all(int fd, const void *p, size_t n)
{
    const unsigned char *bytes = p;
    while (n) {
        ssize_t got = write(fd, bytes, n);
        assert(got > 0);
        bytes += (size_t)got;
        n -= (size_t)got;
    }
}

static void make_journal(int dirfd, int torn)
{
    unsigned char frame[10] = {'S','R','L','1',0,0,0,0,0,0};
    char payload[] = "G1H:" HEADER;
    uint32_t checksum = hash((const unsigned char *)payload, sizeof(payload)-1u);
    unsigned n = (unsigned)sizeof(payload)-1u;
    int fd = openat(dirfd, "ride.srl", O_WRONLY|O_CREAT|O_TRUNC, 0600);
    assert(fd >= 0 && n <= 512u);
    frame[4] = (unsigned char)n;
    frame[5] = (unsigned char)(n >> 8);
    frame[6] = (unsigned char)checksum;
    frame[7] = (unsigned char)(checksum >> 8);
    frame[8] = (unsigned char)(checksum >> 16);
    frame[9] = (unsigned char)(checksum >> 24);
    write_all(fd, frame, sizeof(frame));
    write_all(fd, payload, n);
    if (torn) write_all(fd, "SRL", 3u);
    assert(close(fd) == 0);
}

static void check_probe(int dirfd, int torn)
{
    spica_record_probe_t probe;
    spica_store_status_t state;
    memset(&probe, 0x5a, sizeof(probe));
    state = spica_record_probe(dirfd, "ride.srl", &probe);
    assert(state.code == (torn ? SPICA_STORE_TORN_TAIL : SPICA_STORE_OK));
    assert(probe.verified_bytes > 0 && probe.torn_tail == (torn != 0));

    fail_probe_close = 1;
    memset(&probe, 0x5a, sizeof(probe));
    state = spica_record_probe(dirfd, "ride.srl", &probe);
    assert(fail_probe_close == 0);
    assert(state.code == SPICA_STORE_IO && state.sys_errno == EIO);
    assert(probe.verified_bytes == 0 && probe.points == 0);

    state = spica_record_probe(dirfd, "ride.srl", &probe);
    assert(state.code == (torn ? SPICA_STORE_TORN_TAIL : SPICA_STORE_OK));
    assert(probe.verified_bytes > 0);
}

int main(void)
{
    char dir[] = "/tmp/spica-probe-close-XXXXXX";
    char *path = mkdtemp(dir);
    int dirfd;
    assert(path != NULL);
    dirfd = open(path, O_RDONLY|O_DIRECTORY);
    assert(dirfd >= 0);
    make_journal(dirfd, 0);
    check_probe(dirfd, 0);
    make_journal(dirfd, 1);
    check_probe(dirfd, 1);
    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(path) == 0);
    puts("Probe close failure regression: PASS");
    return 0;
}
