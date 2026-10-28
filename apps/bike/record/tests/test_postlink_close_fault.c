#define _POSIX_C_SOURCE 200809L
#include "spica_record_publish.h"
#include "spica_record_summary.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* GNU/Linux linker injection: close a real descriptor, then report EIO.
 * Only arm the fault AFTER the destination link already exists. */
static unsigned fail_close_number;
static unsigned closes_since_link;
static bool linked;
static bool injected;
static bool fault_before_link;
static bool fault_after_link;
static bool link_fault_injected;

int __real_linkat(int olddirfd, const char *oldpath,
                  int newdirfd, const char *newpath, int flags);
int __wrap_linkat(int olddirfd, const char *oldpath,
                  int newdirfd, const char *newpath, int flags)
{
    int rc;
    if (fault_before_link) {
        link_fault_injected = true;
        errno = EIO;
        return -1;
    }
    rc = __real_linkat(olddirfd, oldpath, newdirfd, newpath, flags);
    if (rc == 0 && fault_after_link) {
        link_fault_injected = true;
        errno = EIO;
        return -1;
    }
    if (rc == 0 && fail_close_number != 0u) linked = true;
    return rc;
}

int __real_close(int fd);
int __wrap_close(int fd)
{
    int rc = __real_close(fd);
    if (linked && fail_close_number != 0u &&
        ++closes_since_link == fail_close_number) {
        assert(rc == 0);
        injected = true;
        errno = EIO;
        return -1;
    }
    return rc;
}

static void arm(unsigned close_number)
{
    assert(close_number == 1u || close_number == 2u);
    fail_close_number = close_number;
    closes_since_link = 0u;
    linked = false;
    injected = false;
}

static void disarm(void)
{
    fail_close_number = 0u;
    linked = false;
}

static void arm_link_fault(bool after_success)
{
    assert(!fault_before_link && !fault_after_link);
    fault_before_link = !after_success;
    fault_after_link = after_success;
    link_fault_injected = false;
}

static void disarm_link_fault(void)
{
    fault_before_link = false;
    fault_after_link = false;
}

#define HEAD "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" \
             "<gpx version=\"1.1\" creator=\"SpicaBike\" " \
             "xmlns=\"http://www.topografix.com/GPX/1/1\">\n" \
             "<trk><name>SpicaBike</name><trkseg>\n"
#define POINT "<trkpt lat=\"52.0000000\" lon=\"21.0000000\">" \
              "<time>2026-10-23T09:00:00.123Z</time></trkpt>\n"
#define FOOT "</trkseg></trk></gpx>\n"

static uint32_t fnv1a(const unsigned char *data, size_t count)
{
    uint32_t hash = UINT32_C(2166136261);
    size_t i;
    for (i = 0u; i < count; ++i)
        hash = (hash ^ data[i]) * UINT32_C(16777619);
    return hash;
}

static void append_record(int fd, const char *kind, const char *xml)
{
    unsigned char header[10], data[512];
    size_t n = 4u + strlen(xml);
    uint32_t checksum;
    assert(n <= sizeof(data));
    memcpy(data, kind, 4u);
    memcpy(data + 4u, xml, n - 4u);
    checksum = fnv1a(data, n);
    memcpy(header, "SRL1", 4u);
    header[4] = (unsigned char)n;
    header[5] = (unsigned char)(n >> 8);
    header[6] = (unsigned char)checksum;
    header[7] = (unsigned char)(checksum >> 8);
    header[8] = (unsigned char)(checksum >> 16);
    header[9] = (unsigned char)(checksum >> 24);
    assert(write(fd, header, sizeof(header)) == (ssize_t)sizeof(header));
    assert(write(fd, data, n) == (ssize_t)n);
}

static void make_journal(int dirfd)
{
    int fd = openat(dirfd, "ride.srl", O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    append_record(fd, "G1H:", HEAD);
    append_record(fd, "G1P:", POINT);
    append_record(fd, "G1F:", FOOT);
    assert(fsync(fd) == 0);
    assert(close(fd) == 0);
}

static void check_published(int dirfd, const char *filename,
                            const char *pending)
{
    struct stat st;
    assert(fstatat(dirfd, filename, &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(st.st_mode) && st.st_size > 0);
    assert(fstatat(dirfd, pending, &st, AT_SYMLINK_NOFOLLOW) < 0);
    assert(errno == ENOENT);
}

static void check_ambiguous_name(int dirfd, const char *output,
                                 const char *pending)
{
    struct stat dst, staged;
    assert(fstatat(dirfd, output, &dst, AT_SYMLINK_NOFOLLOW) == 0);
    assert(fstatat(dirfd, pending, &staged, AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(dst.st_mode) && S_ISREG(staged.st_mode));
    assert(dst.st_dev == staged.st_dev && dst.st_ino == staged.st_ino);
}

static void check_no_name(int dirfd, const char *output, const char *pending)
{
    struct stat st;
    assert(fstatat(dirfd, output, &st, AT_SYMLINK_NOFOLLOW) < 0);
    assert(errno == ENOENT);
    assert(fstatat(dirfd, pending, &st, AT_SYMLINK_NOFOLLOW) < 0);
    assert(errno == ENOENT);
}

int main(void)
{
    char directory[] = "/tmp/spica-postlink-close-XXXXXX";
    spica_record_publish_info_t publication;
    spica_ride_metrics_t metrics = {0};
    spica_store_status_t result;
    int dirfd;
    unsigned i;
    static const char *const gpx_names[] = {"after-temp.gpx", "after-source.gpx"};
    static const char *const gpx_pending[] = {
        ".after-temp.gpx.pending", ".after-source.gpx.pending"
    };
    static const char *const sidecars[] = {
        "after-temp.summary", "after-source.summary"
    };
    static const char *const sidecar_pending[] = {
        ".after-temp.summary.pending", ".after-source.summary.pending"
    };

    assert(mkdtemp(directory) != NULL);
    dirfd = open(directory, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    make_journal(dirfd);

    /* A published file must not be presented as an ordinary pre-link IO
     * failure merely because either descriptor's close returned EIO. */
    for (i = 0u; i < 2u; ++i) {
        arm(i + 1u);
        result = spica_record_publish(dirfd, "ride.srl", gpx_names[i],
                                      false, &publication);
        assert(linked && injected);
        disarm();
        assert(result.code == SPICA_STORE_DURABILITY_UNKNOWN);
        assert(result.sys_errno == EIO);
        /* A late descriptor-close failure must not return stale success
         * metadata even when the output filename is already visible. */
        assert(publication.source.points == 0u && !publication.recovered);
        check_published(dirfd, gpx_names[i], gpx_pending[i]);
        assert(spica_record_publish(dirfd, "ride.srl", gpx_names[i],
                                    false, &publication).code == SPICA_STORE_BUSY);
    }

    assert(spica_record_publish(dirfd, "ride.srl", "base.gpx", false,
                                &publication).code == SPICA_STORE_OK);
    assert(publication.source.points == 1u && !publication.recovered);
    metrics.state = SPICA_RIDE_STOPPED;
    metrics.distance_m = 1234.5;
    metrics.elapsed_ms = 100000u;
    metrics.moving_ms = 70000u;
    metrics.average_speed_mps = 4.0f;
    metrics.max_speed_mps = 8.0f;

    for (i = 0u; i < 2u; ++i) {
        arm(i + 1u);
        result = spica_record_summary_save(dirfd, "base.gpx", sidecars[i],
                                           &publication, &metrics);
        assert(linked && injected);
        disarm();
        assert(result.code == SPICA_STORE_DURABILITY_UNKNOWN);
        assert(result.sys_errno == EIO);
        check_published(dirfd, sidecars[i], sidecar_pending[i]);
        assert(spica_record_summary_save(dirfd, "base.gpx", sidecars[i],
                                         &publication, &metrics).code ==
               SPICA_STORE_BUSY);
    }

    /* A failed linkat may have created the sidecar. Preserve its
     * pending inode, surface uncertainty, and prevent a blind retry. */
    arm_link_fault(true);
    result = spica_record_summary_save(dirfd, "base.gpx", "ambiguous.summary",
                                       &publication, &metrics);
    assert(link_fault_injected);
    disarm_link_fault();
    assert(result.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(result.sys_errno == EIO);
    check_ambiguous_name(dirfd, "ambiguous.summary",
                         ".ambiguous.summary.pending");
    assert(spica_record_summary_save(dirfd, "base.gpx", "ambiguous.summary",
                                     &publication, &metrics).code ==
           SPICA_STORE_BUSY);

    /* A link fault before creation is ordinary IO: both output and
     * exclusively-owned pending name must be absent after cleanup. */
    arm_link_fault(false);
    result = spica_record_summary_save(dirfd, "base.gpx", "link-denied.summary",
                                       &publication, &metrics);
    assert(link_fault_injected);
    disarm_link_fault();
    assert(result.code == SPICA_STORE_IO && result.sys_errno == EIO);
    check_no_name(dirfd, "link-denied.summary",
                  ".link-denied.summary.pending");

    /* Repeat both scenarios for GPX. GPX publication resets the returned
     * metadata on failure, so sidecar tests deliberately come first. */
    arm_link_fault(true);
    result = spica_record_publish(dirfd, "ride.srl", "ambiguous.gpx",
                                  false, &publication);
    assert(link_fault_injected);
    disarm_link_fault();
    assert(result.code == SPICA_STORE_DURABILITY_UNKNOWN);
    assert(result.sys_errno == EIO);
    assert(publication.source.points == 0u && !publication.recovered);
    check_ambiguous_name(dirfd, "ambiguous.gpx", ".ambiguous.gpx.pending");
    assert(spica_record_publish(dirfd, "ride.srl", "ambiguous.gpx",
                                false, &publication).code == SPICA_STORE_BUSY);

    arm_link_fault(false);
    result = spica_record_publish(dirfd, "ride.srl", "link-denied.gpx",
                                  false, &publication);
    assert(link_fault_injected);
    disarm_link_fault();
    assert(result.code == SPICA_STORE_IO && result.sys_errno == EIO);
    assert(publication.source.points == 0u && !publication.recovered);
    check_no_name(dirfd, "link-denied.gpx", ".link-denied.gpx.pending");

    assert(close(dirfd) == 0);
    puts("GPX/summary post-link close and ambiguous-link faults: PASS");
    return 0;
}
