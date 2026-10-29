#define _POSIX_C_SOURCE 200809L
#include "spica_storage.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static void assert_ok(spica_store_status_t r) { assert(r.code == SPICA_STORE_OK); }

static void read_state(int dirfd, const char *name, const char *expect)
{
    char buf[100];
    int fd = openat(dirfd, name, O_RDONLY | O_NOFOLLOW);
    ssize_t got;
    assert(fd >= 0);
    got = read(fd, buf, sizeof(buf));
    assert(got >= 0 && (size_t)got == strlen(expect));
    assert(memcmp(buf, expect, (size_t)got) == 0);
    assert(close(fd) == 0);
}

static void test_errno_mapping(void)
{
    assert(spica_store_from_errno(ENOSPC).code == SPICA_STORE_NO_SPACE);
    assert(spica_store_from_errno(EDQUOT).code == SPICA_STORE_NO_SPACE);
    assert(spica_store_from_errno(EROFS).code == SPICA_STORE_READ_ONLY);
    assert(spica_store_from_errno(EACCES).code == SPICA_STORE_READ_ONLY);
    assert(spica_store_from_errno(ENODEV).code == SPICA_STORE_UNAVAILABLE);
    assert(spica_store_from_errno(ENOMEDIUM).code == SPICA_STORE_UNAVAILABLE);
    assert(spica_store_from_errno(ENOENT).code == SPICA_STORE_MISSING);
    assert(spica_store_from_errno(EEXIST).code == SPICA_STORE_BUSY);
    assert(spica_store_from_errno(EIO).code == SPICA_STORE_IO);
    assert(spica_store_from_errno(ENOSPC).sys_errno == ENOSPC);
}

/* Rejected generic recovery must not return a stale verified offset, even
 * when argument validation fails before any journal is opened. */
static void test_recover_failure_clears_outputs(int dirfd)
{
    uint64_t end;
    spica_store_status_t r;

    end = 101u;
    r = spica_store_log_recover(-1, "missing.srl", &end);
    assert(r.code == SPICA_STORE_INVALID && end == 0u);

    end = 102u;
    r = spica_store_log_recover(dirfd, "../unsafe", &end);
    assert(r.code == SPICA_STORE_INVALID && end == 0u);

    end = 103u;
    r = spica_store_log_recover(dirfd, NULL, &end);
    assert(r.code == SPICA_STORE_INVALID && end == 0u);

    end = 104u;
    r = spica_store_log_recover(dirfd, "missing.srl", &end);
    assert(r.code == SPICA_STORE_MISSING && end == 0u);

    assert(spica_store_log_recover(dirfd, "missing.srl", NULL).code ==
           SPICA_STORE_INVALID);
}

/* A failed scan must not leave a previously populated prefix/count that a
 * caller could mistake for fresh evidence. Successful scans still report the
 * real verified extent (covered by test_log). */
static void test_scan_failure_clears_outputs(int dirfd)
{
    uint64_t end = 91u;
    size_t count = 19u;
    spica_store_status_t r;

    r = spica_store_log_scan(dirfd, "missing.srl", &end, &count);
    assert(r.code == SPICA_STORE_MISSING && end == 0u && count == 0u);

    end = 92u; count = 20u;
    r = spica_store_log_scan(dirfd, "../unsafe", &end, &count);
    assert(r.code == SPICA_STORE_INVALID && end == 0u && count == 0u);

    end = 93u; count = 21u;
    r = spica_store_log_scan(-1, "missing.srl", &end, &count);
    assert(r.code == SPICA_STORE_INVALID && end == 0u && count == 0u);

    assert(symlinkat("missing.srl", dirfd, "alias.srl") == 0);
    end = 94u; count = 22u;
    r = spica_store_log_scan(dirfd, "alias.srl", &end, &count);
    assert(r.code != SPICA_STORE_OK && end == 0u && count == 0u);
    assert(unlinkat(dirfd, "alias.srl", 0) == 0);

    assert(mkfifoat(dirfd, "scan.fifo", 0600) == 0);
    end = 95u; count = 23u;
    r = spica_store_log_scan(dirfd, "scan.fifo", &end, &count);
    assert(r.code == SPICA_STORE_INVALID && end == 0u && count == 0u);
    assert(unlinkat(dirfd, "scan.fifo", 0) == 0);
}

static void test_atomic(int dirfd)
{
    const char *old = "v1 settings";
    const char *next = "v2 settings\n";
    uint8_t oversized[SPICA_STORE_MAX_STATE + 1u] = {0};
    int fd;
    assert_ok(spica_store_atomic_replace(dirfd, "settings.cfg", old, strlen(old)));
    read_state(dirfd, "settings.cfg", old);
    assert(spica_store_atomic_replace(dirfd, "../oops", next, strlen(next)).code == SPICA_STORE_INVALID);
    assert(spica_store_atomic_replace(dirfd, "..", next, strlen(next)).code == SPICA_STORE_INVALID);
    assert(spica_store_atomic_replace(dirfd, "settings.cfg", oversized, sizeof(oversized)).code == SPICA_STORE_INVALID);
    assert(spica_store_atomic_replace(dirfd, "settings.cfg", NULL, 1).code == SPICA_STORE_INVALID);
    fd = openat(dirfd, ".settings.cfg.pending", O_CREAT | O_EXCL | O_WRONLY, 0600);
    assert(fd >= 0 && write(fd, "partial", 7) == 7 && close(fd) == 0);
    assert(spica_store_atomic_replace(dirfd, "settings.cfg", next, strlen(next)).code == SPICA_STORE_BUSY);
    read_state(dirfd, "settings.cfg", old);
    assert_ok(spica_store_discard_pending(dirfd, "settings.cfg"));
    assert(spica_store_discard_pending(dirfd, "settings.cfg").code == SPICA_STORE_MISSING);
    assert_ok(spica_store_atomic_replace(dirfd, "settings.cfg", next, strlen(next)));
    read_state(dirfd, "settings.cfg", next);
    assert(faccessat(dirfd, ".settings.cfg.pending", F_OK, 0) == -1 && errno == ENOENT);
    assert(symlinkat("settings.cfg", dirfd, "unsafe") == 0);
    assert(spica_store_atomic_replace(dirfd, "unsafe", next, strlen(next)).code == SPICA_STORE_INVALID);
    assert_ok(spica_store_atomic_replace(dirfd, "empty", NULL, 0));
    assert(unlinkat(dirfd, "unsafe", 0) == 0);
    assert(unlinkat(dirfd, "settings.cfg", 0) == 0);
    assert(unlinkat(dirfd, "empty", 0) == 0);
}

static void test_log(int dirfd)
{
    spica_store_log_t log = {.fd = -1, .dirfd = -1, .failed = false};
    uint64_t end = 999;
    size_t count = 999;
    int fd;
    assert(spica_store_log_scan(dirfd, "ride.log", &end, &count).code == SPICA_STORE_MISSING);
    assert_ok(spica_store_log_open(&log, dirfd, "ride.log"));
    assert(spica_store_log_open(&log, dirfd, "ride.log").code == SPICA_STORE_INVALID);
    assert(spica_store_log_append(&log, "", 0).code == SPICA_STORE_INVALID);
    assert(spica_store_log_append(&log, "012345", SPICA_STORE_MAX_RECORD + 1u).code == SPICA_STORE_INVALID);
    assert_ok(spica_store_log_append(&log, "one", 3));
    assert_ok(spica_store_log_append(&log, "two", 3));
    assert_ok(spica_store_log_checkpoint(&log));
    assert_ok(spica_store_log_close(&log));
    assert_ok(spica_store_log_scan(dirfd, "ride.log", &end, &count));
    assert(end == 26 && count == 2);
    fd = openat(dirfd, "ride.log", O_RDWR);
    assert(fd >= 0);
    assert(ftruncate(fd, 25) == 0 && close(fd) == 0);
    assert(spica_store_log_scan(dirfd, "ride.log", &end, &count).code == SPICA_STORE_TORN_TAIL);
    assert(end == 13 && count == 1);
    assert(spica_store_log_open(&log, dirfd, "ride.log").code == SPICA_STORE_TORN_TAIL);
    assert(log.fd == -1);
    assert_ok(spica_store_log_recover(dirfd, "ride.log", &end));
    assert(end == 13);
    assert_ok(spica_store_log_open(&log, dirfd, "ride.log"));
    assert_ok(spica_store_log_append(&log, "three", 5));
    assert_ok(spica_store_log_checkpoint(&log));
    assert_ok(spica_store_log_close(&log));
    assert_ok(spica_store_log_scan(dirfd, "ride.log", &end, &count));
    assert(end == 28 && count == 2);
    fd = openat(dirfd, "ride.log", O_RDWR);
    assert(fd >= 0);
    assert(pwrite(fd, "X", 1, 10) == 1 && close(fd) == 0);
    assert(spica_store_log_scan(dirfd, "ride.log", &end, &count).code == SPICA_STORE_CORRUPT);
    assert(spica_store_log_recover(dirfd, "ride.log", &end).code == SPICA_STORE_CORRUPT);
    assert(spica_store_log_open(&log, dirfd, "ride.log").code == SPICA_STORE_CORRUPT);
    assert(unlinkat(dirfd, "ride.log", 0) == 0);
    assert_ok(spica_store_log_open(&log, dirfd, "ride.log"));
    assert_ok(spica_store_log_append(&log, "keep", 4));
    assert_ok(spica_store_log_checkpoint(&log));
    assert_ok(spica_store_log_close(&log));
    fd = openat(dirfd, "ride.log", O_WRONLY | O_APPEND);
    assert(fd >= 0 && write(fd, "SRL", 3) == 3 && close(fd) == 0);
    assert(spica_store_log_scan(dirfd, "ride.log", &end, &count).code == SPICA_STORE_TORN_TAIL);
    assert(end == 14 && count == 1);
    assert_ok(spica_store_log_recover(dirfd, "ride.log", &end));
    assert(end == 14);
    assert(unlinkat(dirfd, "ride.log", 0) == 0);
}

static void test_new_log_exclusive(int dirfd)
{
    spica_store_log_t writer = {.fd = -1, .dirfd = -1, .failed = false};
    spica_store_log_t competitor = {.fd = -1, .dirfd = -1, .failed = false};
    struct stat a, b;
    int fd;
    assert(spica_store_log_create_new(&writer, dirfd, "../escape").code ==
           SPICA_STORE_INVALID);
    assert_ok(spica_store_log_create_new(&writer, dirfd, "new.log"));
    assert(spica_store_log_create_new(&competitor, dirfd, "new.log").code ==
           SPICA_STORE_BUSY);
    assert(competitor.fd == -1);
    fd = openat(dirfd, "new.log", O_RDWR | O_NOFOLLOW);
    assert(fd >= 0);
    assert(fstat(fd, &a) == 0 && fstat(writer.fd, &b) == 0);
    assert(a.st_dev == b.st_dev && a.st_ino == b.st_ino);
    errno = 0;
    assert(flock(fd, LOCK_EX | LOCK_NB) == -1);
    assert(errno == EWOULDBLOCK || errno == EAGAIN);
    assert_ok(spica_store_log_append(&writer, "one", 3u));
    assert_ok(spica_store_log_checkpoint(&writer));
    assert_ok(spica_store_log_close(&writer));
    assert(flock(fd, LOCK_EX | LOCK_NB) == 0);
    assert(flock(fd, LOCK_UN) == 0 && close(fd) == 0);
    assert(spica_store_log_create_new(&competitor, dirfd, "new.log").code ==
           SPICA_STORE_BUSY);
    assert(unlinkat(dirfd, "new.log", 0) == 0);
    assert(symlinkat("missing", dirfd, "new.log") == 0);
    assert(spica_store_log_create_new(&competitor, dirfd, "new.log").code !=
           SPICA_STORE_OK);
    assert(competitor.fd == -1);
    assert(unlinkat(dirfd, "new.log", 0) == 0);
}

/* The generic and existing-only writer openers must serialize on the same
 * SRL1 inode BEFORE scanning it. An active writer can have an incomplete
 * record at EOF; a competitor must see BUSY rather than inspecting a moving
 * or torn journal, and no competing descriptor may remain installed. */
static void test_open_writer_lock(int dirfd)
{
    spica_store_log_t first = {.fd = -1, .dirfd = -1, .failed = false};
    spica_store_log_t second = {.fd = -1, .dirfd = -1, .failed = false};
    spica_store_status_t attempt;
    uint64_t end = 0u;
    size_t count = 0u;

    assert_ok(spica_store_log_open(&first, dirfd, "locked.log"));
    assert_ok(spica_store_log_append(&first, "one", 3u));
    attempt = spica_store_log_open_existing(&second, dirfd, "locked.log");
    assert(attempt.code == SPICA_STORE_BUSY);
    assert(attempt.sys_errno == EWOULDBLOCK || attempt.sys_errno == EAGAIN);
    assert(second.fd == -1 && second.dirfd == -1);
    assert(spica_store_log_open(&second, dirfd, "locked.log").code ==
           SPICA_STORE_BUSY);
    assert(second.fd == -1 && second.dirfd == -1);
    assert_ok(spica_store_log_checkpoint(&first));
    assert_ok(spica_store_log_close(&first));
    assert_ok(spica_store_log_open_existing(&second, dirfd, "locked.log"));
    assert_ok(spica_store_log_append(&second, "two", 3u));
    assert_ok(spica_store_log_checkpoint(&second));
    assert_ok(spica_store_log_close(&second));
    assert_ok(spica_store_log_scan(dirfd, "locked.log", &end, &count));
    assert(end == 26u && count == 2u);
    assert(unlinkat(dirfd, "locked.log", 0) == 0);

    assert_ok(spica_store_log_open(&first, dirfd, "locked-torn.log"));
    assert_ok(spica_store_log_append(&first, "one", 3u));
    assert(write(first.fd, "SRL", 3u) == 3);
    assert(spica_store_log_open_existing(&second, dirfd, "locked-torn.log").code ==
           SPICA_STORE_BUSY);
    assert(second.fd == -1 && second.dirfd == -1);
    assert_ok(spica_store_log_close(&first));
    assert(spica_store_log_scan(dirfd, "locked-torn.log", &end, &count).code ==
           SPICA_STORE_TORN_TAIL);
    assert(unlinkat(dirfd, "locked-torn.log", 0) == 0);
}

/* A journal name can resolve to an unwritten FIFO. A read-only open with
 * no O_NONBLOCK blocks before the type check. Bound this regression so
 * unattended make check cannot hang forever on the old implementation. */
static void test_nonregular_log_paths(int dirfd)
{
    spica_store_log_t log = {.fd = -1, .dirfd = -1, .failed = false};
    uint64_t good_end = 0u;
    size_t count = 0u;
    struct stat st;

    assert(mkfifoat(dirfd, "ride.fifo", 0600) == 0);
    alarm(3u);
    assert(spica_store_log_scan(dirfd, "ride.fifo", &good_end, &count).code ==
           SPICA_STORE_INVALID);
    assert(spica_store_log_open_existing(&log, dirfd, "ride.fifo").code ==
           SPICA_STORE_INVALID);
    assert(spica_store_log_open(&log, dirfd, "ride.fifo").code ==
           SPICA_STORE_INVALID);
    assert(spica_store_log_recover(dirfd, "ride.fifo", &good_end).code ==
           SPICA_STORE_INVALID);
    alarm(0u);
    assert(log.fd == -1);
    assert(fstatat(dirfd, "ride.fifo", &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISFIFO(st.st_mode));
    assert(unlinkat(dirfd, "ride.fifo", 0) == 0);
}

/* Explicit generic recovery must not truncate an active, locked writer,
 * a hard-linked alias, or an all-unverified torn file. Each refusal keeps
 * exactly the original on-disk bytes and leaves the user's log untouched. */
static void test_recover_writer_guard(int dirfd)
{
    spica_store_log_t writer = {.fd = -1, .dirfd = -1, .failed = false};
    struct stat before, after;
    uint64_t end = 999u;
    size_t count = 0u;
    int fd;

    assert_ok(spica_store_log_create_new(&writer, dirfd, "guard.log"));
    assert_ok(spica_store_log_append(&writer, "one", 3u));
    assert_ok(spica_store_log_checkpoint(&writer));
    assert(write(writer.fd, "SRL", 3u) == 3);
    assert(fstat(writer.fd, &before) == 0);
    assert(spica_store_log_recover(dirfd, "guard.log", &end).code ==
           SPICA_STORE_BUSY);
    assert(end == 0u);
    assert(fstat(writer.fd, &after) == 0 && before.st_size == after.st_size);
    assert_ok(spica_store_log_close(&writer));

    assert(linkat(dirfd, "guard.log", dirfd, "alias.log", 0) == 0);
    assert(spica_store_log_recover(dirfd, "guard.log", &end).code ==
           SPICA_STORE_BUSY);
    assert(fstatat(dirfd, "alias.log", &after, AT_SYMLINK_NOFOLLOW) == 0);
    assert(after.st_size == before.st_size);
    assert(unlinkat(dirfd, "alias.log", 0) == 0);
    assert_ok(spica_store_log_recover(dirfd, "guard.log", &end));
    assert(end == 13u);
    assert_ok(spica_store_log_scan(dirfd, "guard.log", &end, &count));
    assert(end == 13u && count == 1u);
    assert(unlinkat(dirfd, "guard.log", 0) == 0);

    fd = openat(dirfd, "unverified.log", O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0 && write(fd, "SRL", 3u) == 3 && close(fd) == 0);
    assert(spica_store_log_recover(dirfd, "unverified.log", &end).code ==
           SPICA_STORE_CORRUPT);
    assert(fstatat(dirfd, "unverified.log", &after, AT_SYMLINK_NOFOLLOW) == 0);
    assert(after.st_size == 3);
    assert(unlinkat(dirfd, "unverified.log", 0) == 0);
}

int main(void)
{
    char template_dir[] = "/tmp/spica-storage-XXXXXX";
    char *dir = mkdtemp(template_dir);
    int dirfd;
    assert(dir != NULL);
    dirfd = open(dir, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    test_errno_mapping();
    test_scan_failure_clears_outputs(dirfd);
    test_recover_failure_clears_outputs(dirfd);
    test_atomic(dirfd);
    test_log(dirfd);
    test_new_log_exclusive(dirfd);
    test_open_writer_lock(dirfd);
    test_nonregular_log_paths(dirfd);
    test_recover_writer_guard(dirfd);
    assert(close(dirfd) == 0);
    assert(rmdir(dir) == 0);
    puts("Spica storage host tests: OK");
    return 0;
}
