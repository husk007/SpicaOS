#define _POSIX_C_SOURCE 200809L
#include "spica_record_publish.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* GNU/Linux linker wrapper changes the journal AFTER the second semantic
 * probe, but BEFORE the publisher links its pending GPX into place. The
 * competing writer deliberately does not cooperate with the advisory lock.
 * A successful publish at this point would export a stale subset. */
#define HEAD "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" \
             "<gpx version=\"1.1\" creator=\"SpicaBike\" " \
             "xmlns=\"http://www.topografix.com/GPX/1/1\">\n" \
             "<trk><name>SpicaBike</name><trkseg>\n"
#define P1 "<trkpt lat=\"52.0000000\" lon=\"21.0000000\"><time>2026-10-23T09:00:00.123Z</time></trkpt>\n"
#define P2 "<trkpt lat=\"52.0000100\" lon=\"21.0000000\"><time>2026-10-23T09:00:01.123Z</time></trkpt>\n"
#define P3 "<trkpt lat=\"52.0000200\" lon=\"21.0000000\"><time>2026-10-23T09:00:02.123Z</time></trkpt>\n"
#define P4 "<trkpt lat=\"52.0000300\" lon=\"21.0000000\"><time>2026-10-23T09:00:03.123Z</time></trkpt>\n"

static unsigned probe_calls;
static bool inject_after_second_probe;
static bool inject_pending_swap;
static bool inject_pending_inplace_edit;

/* Deterministic competing-writer faults at the two post-link directory syncs.
 * The wrapper runs the real fsync, then changes the output before the
 * publisher can inspect the destination. No target device is involved. */
typedef enum {
    POSTLINK_NONE = 0,
    POSTLINK_APPEND_FIRST,
    POSTLINK_REPLACE_FIRST,
    POSTLINK_REMOVE_SECOND,
    POSTLINK_PENDING_SYMLINK_FIRST,
    POSTLINK_PENDING_REGULAR_FIRST,
    POSTLINK_HARDLINK_FIRST,
    POSTLINK_HARDLINK_SECOND,
    POSTLINK_SOURCE_APPEND_FIRST,
    POSTLINK_SOURCE_APPEND_SECOND,
    POSTLINK_SOURCE_REPLACE_FIRST,
    POSTLINK_SOURCE_REPLACE_SECOND
} postlink_fault_t;
static postlink_fault_t postlink_fault;
static const char *postlink_name;
static unsigned directory_syncs;
static bool postlink_injected;

static uint32_t checksum(const unsigned char *bytes, size_t n)
{
    uint32_t h = UINT32_C(2166136261);
    size_t i;
    for (i = 0u; i < n; ++i) h = (h ^ bytes[i]) * UINT32_C(16777619);
    return h;
}

static void append_record(int dirfd, const char *prefix, const char *xml)
{
    unsigned char header[10] = {'S', 'R', 'L', '1', 0, 0, 0, 0, 0, 0};
    unsigned char payload[SPICA_STORE_MAX_RECORD];
    size_t xml_len = strlen(xml);
    size_t n = xml_len + 4u;
    uint32_t h;
    int fd;
    assert(n <= sizeof(payload));
    memcpy(payload, prefix, 4u);
    memcpy(payload + 4u, xml, xml_len);
    h = checksum(payload, n);
    header[4] = (unsigned char)n;
    header[5] = (unsigned char)(n >> 8);
    header[6] = (unsigned char)h;
    header[7] = (unsigned char)(h >> 8);
    header[8] = (unsigned char)(h >> 16);
    header[9] = (unsigned char)(h >> 24);
    fd = openat(dirfd, "ride.srl", O_WRONLY | O_APPEND | O_NOFOLLOW | O_CLOEXEC);
    assert(fd >= 0);
    assert(write(fd, header, sizeof(header)) == (ssize_t)sizeof(header));
    assert(write(fd, payload, n) == (ssize_t)n);
    assert(close(fd) == 0);
}

/* Swap the journal pathname for a byte-identical, same-size new inode.
 * The old inode remains alive under another name while the publisher holds
 * its flock, so this specifically exercises post-link pathname identity
 * rather than catching an append, torn record or changed byte count. */
static void replace_source_inode(int dirfd)
{
    unsigned char chunk[1024];
    struct stat original, replacement;
    ssize_t got;
    int from, to;

    assert(renameat(dirfd, "ride.srl", dirfd, "ride-original.srl") == 0);
    from = openat(dirfd, "ride-original.srl",
                  O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    to = openat(dirfd, "ride.srl",
                O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    assert(from >= 0 && to >= 0);
    while ((got = read(from, chunk, sizeof(chunk))) > 0) {
        ssize_t offset = 0;
        while (offset < got) {
            ssize_t put = write(to, chunk + offset,
                                (size_t)(got - offset));
            assert(put > 0);
            offset += put;
        }
    }
    assert(got == 0);
    assert(close(to) == 0);
    assert(close(from) == 0);
    assert(fstatat(dirfd, "ride-original.srl", &original,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(fstatat(dirfd, "ride.srl", &replacement,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(original.st_dev == replacement.st_dev &&
           original.st_ino != replacement.st_ino &&
           original.st_size == replacement.st_size);
}

spica_store_status_t __real_spica_record_probe(int dirfd, const char *name,
                                               spica_record_probe_t *out);

spica_store_status_t __wrap_spica_record_probe(int dirfd, const char *name,
                                               spica_record_probe_t *out)
{
    spica_store_status_t r = __real_spica_record_probe(dirfd, name, out);
    ++probe_calls;
    if (inject_after_second_probe && probe_calls == 2u) {
        assert(r.code == SPICA_STORE_OK);
        append_record(dirfd, "G1P:", P2);
        inject_after_second_probe = false;
    }
    if (inject_pending_inplace_edit && probe_calls == 2u) {
        int fd;
        /* Keep inode and name, change only its bytes after fsync.
         * A dev/inode/link-count-only guard would wrongly publish it. */
        assert(r.code == SPICA_STORE_OK);
        fd = openat(dirfd, ".inplace.gpx.pending",
                    O_WRONLY | O_APPEND | O_NOFOLLOW | O_CLOEXEC);
        assert(fd >= 0);
        assert(write(fd, "MUTATED", 7u) == 7);
        assert(close(fd) == 0);
        inject_pending_inplace_edit = false;
    }
    if (inject_pending_swap && probe_calls == 2u) {
        /* This executes after fsync of the temp output but before linkat. */
        assert(r.code == SPICA_STORE_OK);
        assert(unlinkat(dirfd, ".tamper.gpx.pending", 0) == 0);
        assert(symlinkat("ride.srl", dirfd, ".tamper.gpx.pending") == 0);
        inject_pending_swap = false;
    }
    return r;
}

int __real_fsync(int fd);
int __wrap_fsync(int fd)
{
    int rc = __real_fsync(fd);
    struct stat st;
    if (rc != 0 || postlink_fault == POSTLINK_NONE ||
        fstat(fd, &st) < 0 || !S_ISDIR(st.st_mode))
        return rc;
    ++directory_syncs;
    if (((postlink_fault == POSTLINK_REMOVE_SECOND ||
          postlink_fault == POSTLINK_HARDLINK_SECOND ||
          postlink_fault == POSTLINK_SOURCE_APPEND_SECOND ||
          postlink_fault == POSTLINK_SOURCE_REPLACE_SECOND) &&
         directory_syncs == 2u) ||
        (postlink_fault != POSTLINK_REMOVE_SECOND &&
         postlink_fault != POSTLINK_HARDLINK_SECOND &&
         postlink_fault != POSTLINK_SOURCE_APPEND_SECOND &&
         postlink_fault != POSTLINK_SOURCE_REPLACE_SECOND &&
         directory_syncs == 1u)) {
        if (postlink_fault == POSTLINK_SOURCE_APPEND_FIRST) {
            append_record(fd, "G1P:", P3);
        } else if (postlink_fault == POSTLINK_SOURCE_APPEND_SECOND) {
            append_record(fd, "G1P:", P4);
        } else if (postlink_fault == POSTLINK_SOURCE_REPLACE_FIRST ||
                   postlink_fault == POSTLINK_SOURCE_REPLACE_SECOND) {
            replace_source_inode(fd);
        } else if (postlink_fault == POSTLINK_APPEND_FIRST) {
            int out = openat(fd, postlink_name, O_WRONLY | O_APPEND |
                            O_NOFOLLOW | O_CLOEXEC);
            assert(out >= 0);
            assert(write(out, "INJECT", 6u) == 6);
            assert(close(out) == 0);
        } else if (postlink_fault == POSTLINK_HARDLINK_FIRST ||
                   postlink_fault == POSTLINK_HARDLINK_SECOND) {
            assert(linkat(fd, postlink_name, fd, "external.gpx.copy", 0) == 0);
        } else {
            assert(unlinkat(fd, postlink_name, 0) == 0);
            if (postlink_fault == POSTLINK_REPLACE_FIRST ||
                postlink_fault == POSTLINK_PENDING_SYMLINK_FIRST)
                assert(symlinkat("ride.srl", fd, postlink_name) == 0);
            if (postlink_fault == POSTLINK_PENDING_REGULAR_FIRST) {
                int foreign = openat(fd, postlink_name,
                                     O_WRONLY | O_CREAT | O_EXCL |
                                     O_NOFOLLOW | O_CLOEXEC, 0600);
                assert(foreign >= 0);
                assert(write(foreign, "FOREIGN", 7u) == 7);
                assert(close(foreign) == 0);
            }
        }
        postlink_injected = true;
    }
    return rc;
}

static void arm_postlink(postlink_fault_t fault, const char *name)
{
    assert(postlink_fault == POSTLINK_NONE && fault != POSTLINK_NONE);
    postlink_fault = fault;
    postlink_name = name;
    directory_syncs = 0u;
    postlink_injected = false;
}

static void disarm_postlink(void)
{
    postlink_fault = POSTLINK_NONE;
    postlink_name = NULL;
}

static void absent(int dirfd, const char *name)
{
    struct stat st;
    assert(fstatat(dirfd, name, &st, AT_SYMLINK_NOFOLLOW) == -1);
    assert(errno == ENOENT);
}

int main(void)
{
    char path[] = "/tmp/spica-probe-swap-XXXXXX";
    char xml[2048];
    spica_record_publish_info_t published;
    spica_record_probe_t inspected;
    spica_store_status_t r;
    int dirfd, fd;
    ssize_t n;
    struct stat pending_stat;

    assert(mkdtemp(path) != NULL);
    dirfd = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    assert(dirfd >= 0);
    fd = openat(dirfd, "ride.srl", O_WRONLY | O_CREAT | O_EXCL |
                O_NOFOLLOW | O_CLOEXEC, 0600);
    assert(fd >= 0 && close(fd) == 0);
    append_record(dirfd, "G1H:", HEAD);
    append_record(dirfd, "G1P:", P1);

    probe_calls = 0u;
    inject_after_second_probe = true;
    r = spica_record_publish(dirfd, "ride.srl", "stale.gpx", true, &published);
    assert(probe_calls == 2u && !inject_after_second_probe);
    assert(r.code == SPICA_STORE_BUSY);
    assert(published.source.points == 0u);
    absent(dirfd, "stale.gpx");
    absent(dirfd, ".stale.gpx.pending");

    /* The injected source record is complete and valid; only the snapshot
     * went stale. A fresh explicit attempt with a different destination
     * must export all points, not silently reuse the earlier prefix. */
    r = spica_record_probe(dirfd, "ride.srl", &inspected);
    assert(r.code == SPICA_STORE_OK && inspected.points == 2u &&
           !inspected.finished && !inspected.torn_tail);
    probe_calls = 0u;
    r = spica_record_publish(dirfd, "ride.srl", "fresh.gpx", true, &published);
    assert(r.code == SPICA_STORE_OK && published.recovered &&
           published.source.points == 2u);
    fd = openat(dirfd, "fresh.gpx", O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    assert(fd >= 0);
    n = read(fd, xml, sizeof(xml) - 1u);
    assert(n > 0 && (size_t)n < sizeof(xml) - 1u);
    xml[(size_t)n] = '\0';
    assert(strstr(xml, P1) != NULL && strstr(xml, P2) != NULL);
    assert(close(fd) == 0);

    /* Output must never inherit a swapped symlink, and failed cleanup
     * must leave that foreign name in place for explicit inspection. */
    probe_calls = 0u;
    inject_pending_swap = true;
    r = spica_record_publish(dirfd, "ride.srl", "tamper.gpx", true, &published);
    assert(probe_calls == 2u && !inject_pending_swap);
    assert(r.code == SPICA_STORE_BUSY);
    absent(dirfd, "tamper.gpx");
    assert(fstatat(dirfd, ".tamper.gpx.pending", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISLNK(pending_stat.st_mode));
    assert(unlinkat(dirfd, ".tamper.gpx.pending", 0) == 0);

    /* A writer modifying the ORIGINAL pending inode after fsync must also
     * be rejected. Unlike a symlink replacement this keeps dev/ino/nlink
     * unchanged, so we must compare a saved content snapshot as well. */
    probe_calls = 0u;
    inject_pending_inplace_edit = true;
    r = spica_record_publish(dirfd, "ride.srl", "inplace.gpx", true, &published);
    assert(probe_calls == 2u && !inject_pending_inplace_edit);
    assert(r.code == SPICA_STORE_BUSY);
    assert(published.source.points == 0u);
    absent(dirfd, "inplace.gpx");
    absent(dirfd, ".inplace.gpx.pending");

    r = spica_record_publish(dirfd, "ride.srl", "after-tamper.gpx",
                             true, &published);
    assert(r.code == SPICA_STORE_OK && published.source.points == 2u);
    assert(unlinkat(dirfd, "after-tamper.gpx", 0) == 0);

    /* The first directory fsync can finish after an external writer
     * appended to the already published inode. Staging must survive. */
    arm_postlink(POSTLINK_APPEND_FIRST, "postedit.gpx");
    r = spica_record_publish(dirfd, "ride.srl", "postedit.gpx",
                             true, &published);
    assert(postlink_injected && directory_syncs == 1u);
    assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(published.source.points == 0u);
    assert(fstatat(dirfd, ".postedit.gpx.pending", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(pending_stat.st_mode) && pending_stat.st_nlink == 2);
    disarm_postlink();
    assert(unlinkat(dirfd, "postedit.gpx", 0) == 0);
    assert(unlinkat(dirfd, ".postedit.gpx.pending", 0) == 0);

    /* A foreign symlink replacing the destination after first sync must
     * be retained, alongside our original pending inode for inspection. */
    arm_postlink(POSTLINK_REPLACE_FIRST, "postswap.gpx");
    r = spica_record_publish(dirfd, "ride.srl", "postswap.gpx",
                             true, &published);
    assert(postlink_injected && directory_syncs == 1u);
    assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(published.source.points == 0u);
    assert(fstatat(dirfd, "postswap.gpx", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISLNK(pending_stat.st_mode));
    assert(fstatat(dirfd, ".postswap.gpx.pending", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(pending_stat.st_mode));
    disarm_postlink();
    assert(unlinkat(dirfd, "postswap.gpx", 0) == 0);
    assert(unlinkat(dirfd, ".postswap.gpx.pending", 0) == 0);

    /* A competing process may replace the PENDING pathname after the first
     * directory fsync, while the published GPX remains unchanged. The
     * publisher must not unlink somebody else's symlink or regular file,
     * and must not call this successful publication. The old code did both. */
    {
        static const char *const outputs[] = {
            "pending-symlink.gpx", "pending-regular.gpx"
        };
        static const char *const pending[] = {
            ".pending-symlink.gpx.pending", ".pending-regular.gpx.pending"
        };
        unsigned mode;
        for (mode = 0u; mode < 2u; ++mode) {
            arm_postlink(mode == 0u ? POSTLINK_PENDING_SYMLINK_FIRST
                                    : POSTLINK_PENDING_REGULAR_FIRST,
                         pending[mode]);
            r = spica_record_publish(dirfd, "ride.srl", outputs[mode],
                                     true, &published);
            assert(postlink_injected && directory_syncs == 1u);
            assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
            assert(published.source.points == 0u);
            assert(fstatat(dirfd, outputs[mode], &pending_stat,
                           AT_SYMLINK_NOFOLLOW) == 0);
            assert(S_ISREG(pending_stat.st_mode));
            assert(fstatat(dirfd, pending[mode], &pending_stat,
                           AT_SYMLINK_NOFOLLOW) == 0);
            if (mode == 0u) {
                assert(S_ISLNK(pending_stat.st_mode));
            } else {
                assert(S_ISREG(pending_stat.st_mode));
                fd = openat(dirfd, pending[mode], O_RDONLY | O_NOFOLLOW);
                assert(fd >= 0);
                n = read(fd, xml, sizeof(xml));
                assert(n == 7 && memcmp(xml, "FOREIGN", 7u) == 0);
                assert(close(fd) == 0);
            }
            disarm_postlink();
            assert(unlinkat(dirfd, outputs[mode], 0) == 0);
            assert(unlinkat(dirfd, pending[mode], 0) == 0);
        }
    }

    /* The second directory fsync may also see an external unlink after
     * our staging name was removed. Never report a successful output. */
    arm_postlink(POSTLINK_REMOVE_SECOND, "postgone.gpx");
    r = spica_record_publish(dirfd, "ride.srl", "postgone.gpx",
                             true, &published);
    assert(postlink_injected && directory_syncs == 2u);
    assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(published.source.points == 0u);
    disarm_postlink();
    absent(dirfd, "postgone.gpx");
    absent(dirfd, ".postgone.gpx.pending");


    /* Extra hardlinks must not be mistaken for a clean no-clobber
     * publication. A third link before pending cleanup leaves the staged
     * inode available for inspection. */
    arm_postlink(POSTLINK_HARDLINK_FIRST, "linked-first.gpx");
    r = spica_record_publish(dirfd, "ride.srl", "linked-first.gpx",
                             true, &published);
    assert(postlink_injected && directory_syncs == 1u);
    assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(published.source.points == 0u);
    assert(fstatat(dirfd, "linked-first.gpx", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(pending_stat.st_mode) && pending_stat.st_nlink == 3);
    assert(fstatat(dirfd, ".linked-first.gpx.pending", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(pending_stat.st_nlink == 3);
    disarm_postlink();
    assert(unlinkat(dirfd, "linked-first.gpx", 0) == 0);
    assert(unlinkat(dirfd, ".linked-first.gpx.pending", 0) == 0);
    assert(unlinkat(dirfd, "external.gpx.copy", 0) == 0);

    /* Adding another name after our staging unlink must also invalidate
     * success. The pending name is already gone, but output and extra link
     * still exist for explicit inspection. */
    arm_postlink(POSTLINK_HARDLINK_SECOND, "linked-second.gpx");
    r = spica_record_publish(dirfd, "ride.srl", "linked-second.gpx",
                             true, &published);
    assert(postlink_injected && directory_syncs == 2u);
    assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(published.source.points == 0u);
    absent(dirfd, ".linked-second.gpx.pending");
    assert(fstatat(dirfd, "linked-second.gpx", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(pending_stat.st_mode) && pending_stat.st_nlink == 2);
    disarm_postlink();
    assert(unlinkat(dirfd, "linked-second.gpx", 0) == 0);
    assert(unlinkat(dirfd, "external.gpx.copy", 0) == 0);

    /* A non-cooperating writer may append to the source after GPX link.
     * On the first directory sync, retain pending evidence instead of
     * certifying a GPX derived from a stale journal snapshot. */
    arm_postlink(POSTLINK_SOURCE_APPEND_FIRST, "ride.srl");
    r = spica_record_publish(dirfd, "ride.srl", "source-first.gpx",
                             true, &published);
    assert(postlink_injected && directory_syncs == 1u);
    assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(published.source.points == 0u);
    assert(fstatat(dirfd, ".source-first.gpx.pending", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(pending_stat.st_mode) && pending_stat.st_nlink == 2);
    disarm_postlink();
    assert(unlinkat(dirfd, "source-first.gpx", 0) == 0);
    assert(unlinkat(dirfd, ".source-first.gpx.pending", 0) == 0);
    assert(spica_record_probe(dirfd, "ride.srl", &inspected).code ==
           SPICA_STORE_OK && inspected.points == 3u);

    /* After the second directory sync the pending name is already gone,
     * but a newly appended journal record must still invalidate success. */
    arm_postlink(POSTLINK_SOURCE_APPEND_SECOND, "ride.srl");
    r = spica_record_publish(dirfd, "ride.srl", "source-second.gpx",
                             true, &published);
    assert(postlink_injected && directory_syncs == 2u);
    assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(published.source.points == 0u);
    absent(dirfd, ".source-second.gpx.pending");
    assert(fstatat(dirfd, "source-second.gpx", &pending_stat,
                   AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(pending_stat.st_mode) && pending_stat.st_nlink == 1);
    disarm_postlink();
    assert(unlinkat(dirfd, "source-second.gpx", 0) == 0);
    assert(spica_record_probe(dirfd, "ride.srl", &inspected).code ==
           SPICA_STORE_OK && inspected.points == 4u);

    /* Source replacement after publication must be treated as uncertain
     * even if the replacement has identical bytes and size. The old locked
     * inode survives as ride-original.srl: only the named path changes.
     * Check both sync boundaries and restore the original between cases. */
    {
        static const char *const output[] = {
            "source-replace-first.gpx", "source-replace-second.gpx"
        };
        static const char *const pending[] = {
            ".source-replace-first.gpx.pending",
            ".source-replace-second.gpx.pending"
        };
        unsigned mode;
        for (mode = 0u; mode < 2u; ++mode) {
            arm_postlink(mode == 0u ? POSTLINK_SOURCE_REPLACE_FIRST
                                    : POSTLINK_SOURCE_REPLACE_SECOND,
                         "ride.srl");
            r = spica_record_publish(dirfd, "ride.srl", output[mode],
                                     true, &published);
            assert(postlink_injected && directory_syncs == mode + 1u);
            assert(r.code == SPICA_STORE_DURABILITY_UNKNOWN);
            assert(published.source.points == 0u && !published.recovered);
            assert(fstatat(dirfd, output[mode], &pending_stat,
                           AT_SYMLINK_NOFOLLOW) == 0);
            assert(S_ISREG(pending_stat.st_mode));
            if (mode == 0u) {
                assert(pending_stat.st_nlink == 2);
                assert(fstatat(dirfd, pending[mode], &pending_stat,
                               AT_SYMLINK_NOFOLLOW) == 0);
                assert(S_ISREG(pending_stat.st_mode) &&
                       pending_stat.st_nlink == 2);
            } else {
                assert(pending_stat.st_nlink == 1);
                absent(dirfd, pending[mode]);
            }
            disarm_postlink();
            assert(unlinkat(dirfd, output[mode], 0) == 0);
            if (mode == 0u)
                assert(unlinkat(dirfd, pending[mode], 0) == 0);
            assert(unlinkat(dirfd, "ride.srl", 0) == 0);
            assert(renameat(dirfd, "ride-original.srl",
                            dirfd, "ride.srl") == 0);
            assert(spica_record_probe(dirfd, "ride.srl", &inspected).code ==
                   SPICA_STORE_OK && inspected.points == 4u);
        }
    }

    assert(unlinkat(dirfd, "fresh.gpx", 0) == 0);
    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(path) == 0);
    puts("GPX post-probe and post-link race rejection: PASS");
    return 0;
}
