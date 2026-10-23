#define _POSIX_C_SOURCE 200809L
#include "spica_record_repair.h"
#include "spica_record_probe.h"
#include "spica_record.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

static uint64_t size_at(int dirfd, const char *name)
{
    struct stat st;
    assert(fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(st.st_size >= 0);
    return (uint64_t)st.st_size;
}

static void append_bytes(int dirfd, const char *name,
                         const void *bytes, size_t count)
{
    int fd = openat(dirfd, name, O_WRONLY | O_APPEND | O_NOFOLLOW);
    assert(fd >= 0);
    assert(write(fd, bytes, count) == (ssize_t)count);
    assert(close(fd) == 0);
}

int main(void)
{
    char folder[] = "/tmp/spica-repair-XXXXXX";
    char *path = mkdtemp(folder);
    spica_recorder_t writer, resumed;
    spica_gpx_config_t config = spica_gpx_default_config();
    spica_record_probe_t probe;
    spica_store_status_t result;
    uint64_t good, total;
    int dirfd, fd;
    assert(path != NULL);
    dirfd = open(path, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);

    spica_record_init(&writer);
    assert(spica_record_begin(&writer, dirfd, "ride.srl", &config, 1000, 0).code == SPICA_OK);
    assert(spica_record_close(&writer).code == SPICA_OK);
    append_bytes(dirfd, "ride.srl", "SRL", 3);
    result = spica_record_probe(dirfd, "ride.srl", &probe);
    assert(result.code == SPICA_STORE_TORN_TAIL && probe.torn_tail);
    good = probe.verified_bytes;
    total = size_at(dirfd, "ride.srl");
    assert(total == good + 3u);

    assert(spica_record_repair_tail(dirfd, "ride.srl", good + 1, total).code == SPICA_STORE_BUSY);
    assert(spica_record_repair_tail(dirfd, "ride.srl", good, total + 1).code == SPICA_STORE_BUSY);
    assert(spica_record_repair_tail(dirfd, "ride.srl", 0, total).code == SPICA_STORE_INVALID);
    assert(size_at(dirfd, "ride.srl") == total);

    fd = openat(dirfd, "ride.srl", O_RDWR | O_NOFOLLOW);
    assert(fd >= 0 && flock(fd, LOCK_EX | LOCK_NB) == 0);
    assert(spica_record_repair_tail(dirfd, "ride.srl", good, total).code == SPICA_STORE_BUSY);
    assert(size_at(dirfd, "ride.srl") == total);
    assert(close(fd) == 0);

    assert(spica_record_repair_tail(dirfd, "ride.srl", good, total).code == SPICA_STORE_OK);
    assert(size_at(dirfd, "ride.srl") == good);
    assert(spica_record_probe(dirfd, "ride.srl", &probe).code == SPICA_STORE_OK);
    assert(!probe.torn_tail && !probe.finished);
    assert(spica_record_repair_tail(dirfd, "ride.srl", good, total).code == SPICA_STORE_INVALID);
    spica_record_init(&resumed);
    assert(spica_record_resume(&resumed, dirfd, "ride.srl", &config, 1000, 100).code == SPICA_OK);
    assert(spica_record_finish(&resumed, 200).code == SPICA_OK);
    assert(spica_record_close(&resumed).code == SPICA_OK);
    total = size_at(dirfd, "ride.srl");
    assert(spica_record_repair_tail(dirfd, "ride.srl", good, total).code == SPICA_STORE_INVALID);

    /* Post-footer torn data must never be discarded as if salvageable. */
    append_bytes(dirfd, "ride.srl", "SRL", 3);
    total = size_at(dirfd, "ride.srl");
    assert(spica_record_probe(dirfd, "ride.srl", &probe).code == SPICA_STORE_CORRUPT);
    assert(spica_record_repair_tail(dirfd, "ride.srl", good, total).code == SPICA_STORE_CORRUPT);
    assert(size_at(dirfd, "ride.srl") == total);

    spica_record_init(&writer);
    assert(spica_record_begin(&writer, dirfd, "linked.srl", &config, 1000, 0).code == SPICA_OK);
    assert(spica_record_close(&writer).code == SPICA_OK);
    append_bytes(dirfd, "linked.srl", "SRL", 3);
    assert(spica_record_probe(dirfd, "linked.srl", &probe).code == SPICA_STORE_TORN_TAIL);
    good = probe.verified_bytes;
    total = size_at(dirfd, "linked.srl");
    assert(linkat(dirfd, "linked.srl", dirfd, "hard.srl", 0) == 0);
    assert(spica_record_repair_tail(dirfd, "linked.srl", good, total).code == SPICA_STORE_INVALID);
    assert(size_at(dirfd, "hard.srl") == total);
    assert(symlinkat("linked.srl", dirfd, "symlink.srl") == 0);
    assert(spica_record_repair_tail(dirfd, "symlink.srl", good, total).code != SPICA_STORE_OK);
    assert(spica_record_repair_tail(dirfd, "../escape", good, total).code != SPICA_STORE_OK);
    assert(spica_record_repair_tail(dirfd, "missing.srl", good, total).code == SPICA_STORE_MISSING);

    /* A complete record with damaged magic is corruption, not a torn tail. */
    spica_record_init(&writer);
    assert(spica_record_begin(&writer, dirfd, "bad.srl", &config, 1000, 0).code == SPICA_OK);
    assert(spica_record_close(&writer).code == SPICA_OK);
    append_bytes(dirfd, "bad.srl", "SRL", 3);
    fd = openat(dirfd, "bad.srl", O_RDWR | O_NOFOLLOW);
    assert(fd >= 0 && pwrite(fd, "X", 1, 0) == 1 && close(fd) == 0);
    total = size_at(dirfd, "bad.srl");
    assert(spica_record_probe(dirfd, "bad.srl", &probe).code == SPICA_STORE_CORRUPT);
    assert(spica_record_repair_tail(dirfd, "bad.srl", 10, total).code == SPICA_STORE_CORRUPT);
    assert(size_at(dirfd, "bad.srl") == total);

    assert(unlinkat(dirfd, "bad.srl", 0) == 0);
    assert(unlinkat(dirfd, "symlink.srl", 0) == 0);
    assert(unlinkat(dirfd, "hard.srl", 0) == 0);
    assert(unlinkat(dirfd, "linked.srl", 0) == 0);
    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(close(dirfd) == 0 && rmdir(path) == 0);
    puts("Spica GPX authorized torn-tail repair host tests: OK");
    return 0;
}
