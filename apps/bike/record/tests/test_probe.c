#define _POSIX_C_SOURCE 200809L
#include "spica_record_probe.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Linker-wrapped read injects a deterministic mutation *after* the last
 * initial journal payload read but before the probe returns its result. */
static int snapshot_dirfd = -1;
static int snapshot_mutation = 0;
static unsigned snapshot_reads = 0;
static unsigned forced_eof_after = 0;
static int forced_eof_errno = 0;
ssize_t __real_read(int fd, void *buffer, size_t count);
ssize_t __wrap_read(int fd, void *buffer, size_t count)
{
    ssize_t n;
    if (forced_eof_after && --forced_eof_after == 0u) {
        /* A short read returns 0 without assigning errno. Keep a stale
         * unrelated errno to detect accidental reuse by the probe. */
        errno = forced_eof_errno;
        return 0;
    }
    n = __real_read(fd, buffer, count);
    if (snapshot_mutation && n > 0 && ++snapshot_reads == 2u) {
        int mode = snapshot_mutation;
        snapshot_mutation = 0;
        if (mode == 1) {
            int out = openat(snapshot_dirfd, "ride.srl", O_WRONLY | O_APPEND);
            assert(out >= 0);
            assert(write(out, "X", 1) == 1);
            assert(close(out) == 0);
        } else {
            assert(mode == 2);
            assert(renameat(snapshot_dirfd, "replacement.srl",
                            snapshot_dirfd, "ride.srl") == 0);
        }
    }
    return n;
}

#define HEAD "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" \
             "<gpx version=\"1.1\" creator=\"SpicaBike\" " \
             "xmlns=\"http://www.topografix.com/GPX/1/1\">\n" \
             "<trk><name>SpicaBike</name><trkseg>\n"
#define FOOT "</trkseg></trk></gpx>\n"
#define P1 "<trkpt lat=\"52.0000000\" lon=\"21.0000000\"><ele>103.7</ele>" \
           "<time>2026-10-23T09:00:00.123Z</time></trkpt>\n"
#define P2 "</trkseg>\n<trkseg>\n<trkpt lat=\"52.0000100\" lon=\"21.0000000\">" \
           "<time>2026-10-23T09:00:02.123Z</time></trkpt>\n"

static uint32_t checksum(const unsigned char *b, size_t n)
{
    uint32_t h = UINT32_C(2166136261);
    size_t i;
    for(i=0;i<n;++i) h=(h^b[i])*UINT32_C(16777619);
    return h;
}

static void write_record(int fd, const char *data, size_t n)
{
    unsigned char h[10]={'S','R','L','1',0,0,0,0,0,0};
    uint32_t c=checksum((const unsigned char*)data,n);
    assert(n>0 && n<=512);
    h[4]=(unsigned char)n; h[5]=(unsigned char)(n>>8);
    h[6]=(unsigned char)c;h[7]=(unsigned char)(c>>8);
    h[8]=(unsigned char)(c>>16);h[9]=(unsigned char)(c>>24);
    assert(write(fd,h,sizeof(h))==(ssize_t)sizeof(h));
    assert(write(fd,data,n)==(ssize_t)n);
}

static void frame(int fd, const char *prefix, const char *payload)
{
    char data[512];
    int n=snprintf(data,sizeof(data),"%s%s",prefix,payload);
    assert(n>0 && (size_t)n<sizeof(data));
    write_record(fd,data,(size_t)n);
}

static void reset(int dirfd)
{
    int fd=openat(dirfd,"ride.srl",O_WRONLY|O_CREAT|O_TRUNC,0600);
    assert(fd>=0);
    frame(fd,"G1H:",HEAD);
    assert(close(fd)==0);
}

static void append(int dirfd,const char *prefix,const char *data)
{
    int fd=openat(dirfd,"ride.srl",O_WRONLY|O_APPEND);
    assert(fd>=0);
    frame(fd,prefix,data);
    assert(close(fd)==0);
}

static void assert_empty(const spica_record_probe_t *p)
{
    assert(p->verified_bytes == 0u && p->points == 0u &&
           p->segments == 0u && p->last_utc_ms == 0 &&
           p->last_latitude_deg == 0.0 && p->last_longitude_deg == 0.0 &&
           !p->have_point && !p->finished && !p->torn_tail);
}

static void assert_code(int dirfd,spica_store_code_t expected)
{
    spica_record_probe_t info;
    spica_store_status_t s;
    memset(&info,0x5a,sizeof(info));
    s=spica_record_probe(dirfd,"ride.srl",&info);
    assert(s.code==expected);
    if (expected==SPICA_STORE_CORRUPT) assert(info.points==0);
}

/* Read-only GPX replay accepts only coordinate spelling emitted by the
 * seven-decimal writer. It rounds sub-precision negative values to 0,
 * never to a signed -0.0000000. Preserve small nonzero negatives and
 * legal geographic endpoints. */
static void test_coordinate_grammar(int dirfd)
{
    struct sample {
        const char *latitude;
        const char *longitude;
        bool accepted;
    };
    static const struct sample cases[] = {
        {"0.0000000", "0.0000000", true},
        {"-0.0000001", "0.0000000", true},
        {"0.0000000", "-0.0000001", true},
        {"-90.0000000", "-180.0000000", true},
        {"90.0000000", "180.0000000", true},
        {"-0.0000000", "21.0000000", false},
        {"52.0000000", "-0.0000000", false},
        {"-0.0000000", "-0.0000000", false}
    };
    char point[256];
    size_t i;
    spica_record_probe_t info;

    for (i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        int n = snprintf(point, sizeof(point),
                         "<trkpt lat=\\"%s\\" lon=\\"%s\\">"
                         "<time>2026-10-23T09:00:00.123Z</time></trkpt>\\n",
                         cases[i].latitude, cases[i].longitude);
        assert(n > 0 && (size_t)n < sizeof(point));
        reset(dirfd);
        append(dirfd, "G1P:", point);
        if (cases[i].accepted) {
            assert(spica_record_probe(dirfd, "ride.srl", &info).code ==
                   SPICA_STORE_OK);
            assert(info.have_point && info.points == 1u &&
                   info.segments == 1u);
        } else {
            assert_code(dirfd, SPICA_STORE_CORRUPT);
        }
    }
}

/* A checksummed journal point is not safe merely because its XML tags
 * parse: only GPX writer canonical elevation spelling/range is accepted.
 * Include rounded one-decimal endpoints and zero to avoid false rejects. */
static void test_elevation_grammar(int dirfd)
{
    const char *valid[] = {
        "0.0", "103.7", "-0.1", "99999.9", "100000.0", "-10000.0"
    };
    const char *invalid[] = {
        "000.0", "0103.7", "-0.0", "999999.9", "-999999.9",
        "100000.1", "-10000.1"
    };
    char point[256];
    size_t i;
    spica_record_probe_t info;

    for (i = 0u; i < sizeof(valid) / sizeof(valid[0]); ++i) {
        int n = snprintf(point, sizeof(point),
                         "<trkpt lat=\"52.0000000\" lon=\"21.0000000\">"
                         "<ele>%s</ele>"
                         "<time>2026-10-23T09:00:00.123Z</time></trkpt>\n",
                         valid[i]);
        assert(n > 0 && (size_t)n < sizeof(point));
        reset(dirfd);
        append(dirfd, "G1P:", point);
        assert(spica_record_probe(dirfd, "ride.srl", &info).code ==
               SPICA_STORE_OK);
        assert(info.have_point && info.points == 1u && info.segments == 1u);
    }
    for (i = 0u; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        int n = snprintf(point, sizeof(point),
                         "<trkpt lat=\"52.0000000\" lon=\"21.0000000\">"
                         "<ele>%s</ele>"
                         "<time>2026-10-23T09:00:00.123Z</time></trkpt>\n",
                         invalid[i]);
        assert(n > 0 && (size_t)n < sizeof(point));
        reset(dirfd);
        append(dirfd, "G1P:", point);
        assert_code(dirfd, SPICA_STORE_CORRUPT);
    }
}

int main(void)
{
    char path[]="/tmp/spica-probe-XXXXXX";
    char *dir=mkdtemp(path);
    int dirfd,fd;
    off_t end;
    spica_record_probe_t info;
    spica_store_status_t probe_status;
    assert(dir);
    dirfd=open(dir,O_RDONLY|O_DIRECTORY);
    assert(dirfd>=0);
    test_coordinate_grammar(dirfd);
    test_elevation_grammar(dirfd);
    reset(dirfd);
    /* EOF before the first header and EOF inside its payload both mean
     * I/O failure, not unrelated NO_SPACE/MISSING from stale errno. */
    forced_eof_after = 1u;
    forced_eof_errno = ENOSPC;
    memset(&info, 0x5a, sizeof(info));
    probe_status = spica_record_probe(dirfd, "ride.srl", &info);
    assert(probe_status.code == SPICA_STORE_IO && probe_status.sys_errno == EIO);
    assert(forced_eof_after == 0u);
    assert_empty(&info);
    forced_eof_after = 2u;
    forced_eof_errno = ENOENT;
    memset(&info, 0x5a, sizeof(info));
    probe_status = spica_record_probe(dirfd, "ride.srl", &info);
    assert(probe_status.code == SPICA_STORE_IO && probe_status.sys_errno == EIO);
    assert(forced_eof_after == 0u);
    assert_empty(&info);
    assert_code(dirfd,SPICA_STORE_OK);
    append(dirfd,"G1P:",P1);
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_OK);
    assert(!info.finished && info.points==1 && info.segments==1 && info.have_point);
    assert(info.last_latitude_deg>51.9 && info.last_utc_ms>0);
    append(dirfd,"G1P:",P2);
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_OK);
    assert(info.points==2 && info.segments==2);
    end=(off_t)info.verified_bytes;
    fd=openat(dirfd,"ride.srl",O_WRONLY|O_APPEND);
    assert(fd>=0 && write(fd,"SRL",3)==3 && close(fd)==0);
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_TORN_TAIL);
    assert(info.torn_tail && info.points==2 && (off_t)info.verified_bytes==end);
    fd=openat(dirfd,"ride.srl",O_WRONLY);
    assert(fd>=0 && ftruncate(fd,end)==0 && close(fd)==0);
    append(dirfd,"G1F:",FOOT);
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_OK);
    assert(info.finished && info.points==2 && info.segments==2);
    fd=openat(dirfd,"ride.srl",O_WRONLY|O_APPEND);
    assert(fd>=0 && write(fd,"x",1)==1 && close(fd)==0);
    assert_code(dirfd,SPICA_STORE_CORRUPT); /* Cannot salvage tail after footer. */

    reset(dirfd);append(dirfd,"G1P:",P1);
    fd=openat(dirfd,"ride.srl",O_RDWR);
    assert(fd>=0 && pwrite(fd,"X",1,0)==1 && close(fd)==0);
    assert_code(dirfd,SPICA_STORE_CORRUPT);

    /* Complete payload checksum error must never be treated as torn tail. */
    reset(dirfd);append(dirfd,"G1P:",P1);
    fd=openat(dirfd,"ride.srl",O_RDWR);
    assert(fd>=0 && pwrite(fd,"Y",1,(off_t)(10+4+strlen(HEAD)+10+4+8))==1 && close(fd)==0);
    assert_code(dirfd,SPICA_STORE_CORRUPT);

    /* A partially written payload preserves only its verified prefix. */
    reset(dirfd);append(dirfd,"G1P:",P1);
    fd=openat(dirfd,"ride.srl",O_RDWR);
    assert(fd>=0);
    end=lseek(fd,0,SEEK_END);
    assert(end>12 && ftruncate(fd,end-5)==0 && close(fd)==0);
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_TORN_TAIL);
    assert(info.points==0 && info.verified_bytes>0);

    reset(dirfd);append(dirfd,"G1P:",P1);append(dirfd,"G1P:",P1);
    assert_code(dirfd,SPICA_STORE_CORRUPT); /* Non-increasing UTC. */
    reset(dirfd);
    append(dirfd,"G1P:","<trkpt lat=\"92.0000000\" lon=\"21.0000000\"><time>2026-10-23T09:00:00.123Z</time></trkpt>\n");
    assert_code(dirfd,SPICA_STORE_CORRUPT);
    reset(dirfd);
    append(dirfd,"G1P:","<trkpt lat=\"52.0000000\" lon=\"21.0000000\"><time>2026-02-30T09:00:00.123Z</time></trkpt>\n");
    assert_code(dirfd,SPICA_STORE_CORRUPT);
    reset(dirfd);append(dirfd,"G1H:",HEAD);
    assert_code(dirfd,SPICA_STORE_CORRUPT);
    reset(dirfd);append(dirfd,"G1F:",FOOT);append(dirfd,"G1P:",P1);
    assert_code(dirfd,SPICA_STORE_CORRUPT);
    /* Failed argument validation previously left stale accepted metadata.
     * A caller must never reuse a prior repair/recovery prefix on error. */
    memset(&info, 0x5a, sizeof(info));
    assert(spica_record_probe(dirfd,"../escape",&info).code==SPICA_STORE_INVALID);
    assert_empty(&info);
    memset(&info, 0x5a, sizeof(info));
    assert(spica_record_probe(-1,"ride.srl",&info).code==SPICA_STORE_INVALID);
    assert_empty(&info);
    memset(&info, 0x5a, sizeof(info));
    assert(spica_record_probe(dirfd,NULL,&info).code==SPICA_STORE_INVALID);
    assert_empty(&info);
    assert(spica_record_probe(dirfd,"ride.srl",NULL).code==SPICA_STORE_INVALID);
    memset(&info, 0x5a, sizeof(info));
    assert(spica_record_probe(dirfd,"none.srl",&info).code==SPICA_STORE_MISSING);
    assert_empty(&info);
    assert(symlinkat("ride.srl",dirfd,"alias.srl")==0);
    assert(spica_record_probe(dirfd,"alias.srl",&info).code!=SPICA_STORE_OK);
    assert(unlinkat(dirfd,"alias.srl",0)==0);
    /* A nonregular filename must not hang the read-only journal scan:
     * opening a FIFO O_RDONLY without O_NONBLOCK waits for a writer.
     * The alarm makes the regression fail promptly on that old behavior. */
    assert(mkfifoat(dirfd,"pipe.srl",0600)==0);
    alarm(3u);
    assert(spica_record_probe(dirfd,"pipe.srl",&info).code==SPICA_STORE_CORRUPT);
    alarm(0u);
    assert(unlinkat(dirfd,"pipe.srl",0)==0);

    /* An append after a checksum-valid read must not produce a stale OK. */
    reset(dirfd);
    snapshot_dirfd = dirfd;
    snapshot_reads = 0u;
    snapshot_mutation = 1;
    memset(&info, 0x5a, sizeof(info));
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_BUSY);
    assert(snapshot_mutation==0 && info.verified_bytes==0 && info.points==0);
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_TORN_TAIL);

    /* Even identical replacement bytes cannot authorize the old inode. */
    reset(dirfd);
    fd=openat(dirfd,"replacement.srl",O_WRONLY|O_CREAT|O_EXCL,0600);
    assert(fd>=0);
    frame(fd,"G1H:",HEAD);
    assert(close(fd)==0);
    snapshot_reads = 0u;
    snapshot_mutation = 2;
    memset(&info, 0x5a, sizeof(info));
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_BUSY);
    assert(snapshot_mutation==0 && info.verified_bytes==0 && info.points==0);
    assert(spica_record_probe(dirfd,"ride.srl",&info).code==SPICA_STORE_OK);

    assert(unlinkat(dirfd,"ride.srl",0)==0);
    assert(close(dirfd)==0 && rmdir(path)==0);
    puts("Read-only GPX journal probe: PASS");
    return 0;
}
