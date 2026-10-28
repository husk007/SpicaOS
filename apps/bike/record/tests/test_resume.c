#define _POSIX_C_SOURCE 200809L
#include "spica_record.h"
#include "spica_record_probe.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define UTC_0 INT64_C(1792746000123)

static spica_gps_fix_t fix_at(int64_t utc, double lat)
{
    spica_gps_fix_t f;
    memset(&f, 0, sizeof(f));
    f.valid = true;
    f.latitude_deg = lat;
    f.longitude_deg = 21.0;
    f.speed_mps = 5.0f;
    f.utc_ms = utc;
    return f;
}

static void append_bytes(int dirfd, const char *name, const void *buf, size_t len)
{
    int fd = openat(dirfd, name, O_WRONLY | O_APPEND | O_NOFOLLOW);
    assert(fd >= 0);
    assert(write(fd, buf, len) == (ssize_t)len);
    assert(close(fd) == 0);
}

static uint64_t file_bytes(int dirfd, const char *name)
{
    struct stat st;
    assert(fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(st.st_size >= 0);
    return (uint64_t)st.st_size;
}

int main(void)
{
    char folder[] = "/tmp/spica-resume-XXXXXX";
    char *path = mkdtemp(folder);
    spica_gpx_config_t cfg = spica_gpx_default_config();
    spica_recorder_t first, recovered, simultaneous;
    spica_gps_fix_t fix = fix_at(UTC_0, 52.0);
    spica_record_probe_t probe;
    uint64_t before, end;
    int dirfd, fd;
    assert(path != NULL);
    dirfd = open(path, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);

    spica_record_init(&first);
    assert(spica_record_begin(&first, dirfd, "ride.srl", &cfg, 5000, 0).code == SPICA_OK);
    assert(spica_record_fix(&first, &fix, true, 1000).code == SPICA_OK);
    assert(spica_record_close(&first).code == SPICA_OK);
    /* Even a valid unfinished journal cannot reuse the same recorder object. */
    assert(spica_record_resume(&first, dirfd, "ride.srl", &cfg,
                               5000, 100).code == SPICA_ERR_INVALID);
    assert(spica_record_begin(&first, dirfd, "reused.srl", &cfg,
                              5000, 100).code == SPICA_ERR_INVALID);
    errno = 0;
    assert(fstatat(dirfd, "reused.srl", &(struct stat){0},
                   AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    assert(spica_record_probe(dirfd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.points == 1 && probe.segments == 1 && !probe.finished);

    /* A seemingly unused recorder with leftover inner SRL1 ownership or
     * failed storage state must not acquire or checkpoint this source. */
    before = file_bytes(dirfd, "ride.srl");
    for (unsigned variant = 0u; variant < 2u; ++variant) {
        spica_record_init(&simultaneous);
        if (variant == 0u)
            simultaneous.journal.dirfd = dirfd;
        else
            simultaneous.journal.failed = true;
        assert(spica_record_resume(&simultaneous, dirfd, "ride.srl", &cfg,
                                   5000, 100).code == SPICA_ERR_INVALID);
        assert(!simultaneous.used && !simultaneous.open &&
               simultaneous.journal.fd == -1);
        assert(file_bytes(dirfd, "ride.srl") == before);
    }

    spica_record_init(&recovered);
    assert(spica_record_resume(&recovered, dirfd, "ride.srl", &cfg, 5000, 100).code == SPICA_OK);
    assert(recovered.codec.points == 1 && recovered.codec.segments == 1);
    assert(recovered.codec.segment_break && recovered.codec.last_monotonic_ms == 100);
    assert(recovered.codec.last_utc_ms == UTC_0 && recovered.last_checkpoint_ms == 100);
    spica_record_init(&simultaneous);
    assert(spica_record_resume(&simultaneous, dirfd, "ride.srl", &cfg, 5000, 110).storage.code == SPICA_STORE_BUSY);
    /* Lock rejection follows successful journal acquisition. It consumes
     * this object even though the temporary descriptor was closed. */
    assert(simultaneous.used && !simultaneous.open && simultaneous.journal.fd == -1);
    assert(spica_record_resume(&simultaneous, dirfd, "ride.srl", &cfg,
                               5000, 120).code == SPICA_ERR_INVALID);
    assert(spica_record_begin(&simultaneous, dirfd, "reuse-blocked.srl", &cfg,
                              5000, 120).code == SPICA_ERR_INVALID);
    errno = 0;
    assert(fstatat(dirfd, "reuse-blocked.srl", &(struct stat){0},
                   AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);
    fix.utc_ms += 2000;
    fix.latitude_deg += 0.00001;
    assert(spica_record_fix(&recovered, &fix, true, 500).code == SPICA_ERR_AGAIN);
    assert(spica_record_fix(&recovered, &fix, true, 2000).code == SPICA_OK);
    assert(recovered.codec.points == 2 && recovered.codec.segments == 2);
    assert(spica_record_finish(&recovered, 3000).code == SPICA_OK);
    assert(spica_record_close(&recovered).code == SPICA_OK);
    assert(spica_record_probe(dirfd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(probe.finished && probe.points == 2 && probe.segments == 2);
    /* Finished-file rejection is a pre-acquisition refusal: use a new
     * instance so this tests that policy rather than the used flag. */
    spica_record_init(&simultaneous);
    before = file_bytes(dirfd, "ride.srl");
    assert(spica_record_resume(&simultaneous, dirfd, "ride.srl", &cfg, 5000, 4000).code == SPICA_ERR_INVALID);
    assert(!simultaneous.used);
    assert(file_bytes(dirfd, "ride.srl") == before);

    spica_record_init(&first);
    assert(spica_record_begin(&first, dirfd, "torn.srl", &cfg, 5000, 0).code == SPICA_OK);
    assert(spica_record_fix(&first, &fix, true, 2000).code == SPICA_OK);
    assert(spica_record_close(&first).code == SPICA_OK);
    append_bytes(dirfd, "torn.srl", "SRL", 3);
    before = file_bytes(dirfd, "torn.srl");
    assert(spica_record_resume(&simultaneous, dirfd, "torn.srl", &cfg, 5000, 0).storage.code == SPICA_STORE_TORN_TAIL);
    assert(file_bytes(dirfd, "torn.srl") == before); /* No implicit repair. */
    assert(spica_store_log_recover(dirfd, "torn.srl", &end).code == SPICA_STORE_OK);
    assert(end < before);
    assert(spica_record_resume(&simultaneous, dirfd, "torn.srl", &cfg, 5000, 100).code == SPICA_OK);
    fix.utc_ms += 1000;
    assert(spica_record_fix(&simultaneous, &fix, true, 2100).code == SPICA_OK);
    assert(simultaneous.codec.segments == 2);
    assert(spica_record_close(&simultaneous).code == SPICA_OK);
    /* A successful continuation consumes the instance too; failed attempts
     * before acquisition remain retryable after explicit inspection/repair. */
    before = file_bytes(dirfd, "torn.srl");
    assert(spica_record_resume(&simultaneous, dirfd, "torn.srl", &cfg,
                               5000, 2200).code == SPICA_ERR_INVALID);
    assert(spica_record_begin(&simultaneous, dirfd, "reused.srl", &cfg,
                              5000, 2200).code == SPICA_ERR_INVALID);
    assert(file_bytes(dirfd, "torn.srl") == before);

    spica_record_init(&first);
    assert(spica_record_begin(&first, dirfd, "bad.srl", &cfg, 5000, 0).code == SPICA_OK);
    assert(spica_record_close(&first).code == SPICA_OK);
    fd = openat(dirfd, "bad.srl", O_RDWR);
    assert(fd >= 0 && pwrite(fd, "X", 1, 0) == 1 && close(fd) == 0);
    before = file_bytes(dirfd, "bad.srl");
    spica_record_init(&simultaneous);
    assert(spica_record_resume(&simultaneous, dirfd, "bad.srl", &cfg, 5000, 100).storage.code == SPICA_STORE_CORRUPT);
    assert(file_bytes(dirfd, "bad.srl") == before);

    assert(symlinkat("ride.srl", dirfd, "link.srl") == 0);
    assert(spica_record_resume(&simultaneous, dirfd, "link.srl", &cfg, 5000, 0).code != SPICA_OK);
    assert(spica_record_resume(&simultaneous, dirfd, "../escape", &cfg, 5000, 0).code != SPICA_OK);
    assert(spica_record_resume(&simultaneous, dirfd, "missing.srl", &cfg, 5000, 0).storage.code == SPICA_STORE_MISSING);
    {
        spica_store_log_t store;
        struct stat missing;
        store.fd = -1;
        store.dirfd = -1;
        store.failed = false;
        assert(spica_store_log_open_existing(&store, dirfd, "missing.srl").code == SPICA_STORE_MISSING);
        assert(fstatat(dirfd, "missing.srl", &missing, AT_SYMLINK_NOFOLLOW) == -1);
        assert(errno == ENOENT); /* Reopen MUST NOT create a new journal. */
    }
    spica_record_init(&first);
    assert(spica_record_begin(&first, dirfd, "header.srl", &cfg, 5000, 0).code == SPICA_OK);
    assert(spica_record_close(&first).code == SPICA_OK);
    /* A second hard link aliases the same writable inode, potentially from
     * outside the ride directory. Clean continuation must reject it before
     * opening a writer and must leave the existing journal untouched. */
    assert(linkat(dirfd, "header.srl", dirfd, "alias.srl", 0) == 0);
    before = file_bytes(dirfd, "header.srl");
    spica_record_init(&simultaneous);
    assert(spica_record_resume(&simultaneous, dirfd, "header.srl", &cfg,
                               5000, 100).storage.code == SPICA_STORE_BUSY);
    assert(simultaneous.journal.fd == -1 && !simultaneous.open);
    assert(file_bytes(dirfd, "header.srl") == before);
    assert(unlinkat(dirfd, "alias.srl", 0) == 0);
    spica_record_init(&simultaneous);
    assert(spica_record_resume(&simultaneous, dirfd, "header.srl", &cfg, 5000, 100).code == SPICA_OK);
    assert(simultaneous.codec.points == 0 && simultaneous.codec.segments == 0);
    assert(spica_record_close(&simultaneous).code == SPICA_OK);
    assert(unlinkat(dirfd, "header.srl", 0) == 0);
    assert(spica_record_resume(&simultaneous, dirfd, "ride.srl", &cfg, 0, 0).code == SPICA_ERR_INVALID);

    assert(unlinkat(dirfd, "link.srl", 0) == 0);
    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(unlinkat(dirfd, "torn.srl", 0) == 0);
    assert(unlinkat(dirfd, "bad.srl", 0) == 0);
    assert(close(dirfd) == 0 && rmdir(path) == 0);
    puts("Spica GPX clean journal restart host tests: OK");
    return 0;
}
