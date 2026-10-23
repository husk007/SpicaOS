#define _POSIX_C_SOURCE 200809L
#include "spica_record_publish.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#define HEAD "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" \
             "<gpx version=\"1.1\" creator=\"SpicaBike\" " \
             "xmlns=\"http://www.topografix.com/GPX/1/1\">\n" \
             "<trk><name>SpicaBike</name><trkseg>\n"
#define P1 "<trkpt lat=\"52.0000000\" lon=\"21.0000000\"><time>2026-10-23T09:00:00.123Z</time></trkpt>\n"
#define FOOT "</trkseg></trk></gpx>\n"

spica_store_status_t spica_store_from_errno(int err)
{
    spica_store_status_t s = {SPICA_STORE_IO, err};
    if (err == EEXIST) s.code = SPICA_STORE_BUSY;
    if (err == ENOENT) s.code = SPICA_STORE_MISSING;
    if (err == EROFS || err == EACCES || err == EPERM) s.code = SPICA_STORE_READ_ONLY;
    if (err == ENOSPC) s.code = SPICA_STORE_NO_SPACE;
    return s;
}

static uint32_t fnv(const unsigned char *p, size_t n)
{
    uint32_t x = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < n; ++i) x = (x ^ p[i]) * UINT32_C(16777619);
    return x;
}

static void append_record(int dirfd, const char *prefix, const char *xml)
{
    unsigned char h[10], p[512];
    size_t n = strlen(xml) + 4u;
    uint32_t hash;
    int fd = openat(dirfd,"ride.srl",O_WRONLY|O_APPEND);
    assert(fd >= 0 && n <= sizeof(p));
    memcpy(p,prefix,4u); memcpy(p+4u,xml,n-4u);
    hash = fnv(p,n);
    memcpy(h,"SRL1",4u);
    h[4]=(unsigned char)n;h[5]=(unsigned char)(n>>8);
    h[6]=(unsigned char)hash;h[7]=(unsigned char)(hash>>8);
    h[8]=(unsigned char)(hash>>16);h[9]=(unsigned char)(hash>>24);
    assert(write(fd,h,sizeof(h))==(ssize_t)sizeof(h));
    assert(write(fd,p,n)==(ssize_t)n);
    assert(close(fd)==0);
}

static void reset_journal(int dirfd)
{
    int fd;
    (void)unlinkat(dirfd,"ride.srl",0);
    fd=openat(dirfd,"ride.srl",O_WRONLY|O_CREAT|O_EXCL,0600);
    assert(fd>=0 && close(fd)==0);
    append_record(dirfd,"G1H:",HEAD);
    append_record(dirfd,"G1P:",P1);
}

static void check_output(int dirfd,const char *name,bool have_footer)
{
    char b[2048];
    ssize_t n;
    int fd=openat(dirfd,name,O_RDONLY|O_NOFOLLOW);
    size_t expected=strlen(HEAD)+strlen(P1)+(have_footer?strlen(FOOT):0u);
    assert(fd>=0);
    n=read(fd,b,sizeof(b));
    assert(n == (ssize_t)expected);
    assert(memcmp(b,HEAD,strlen(HEAD))==0);
    assert(memcmp(b+strlen(HEAD),P1,strlen(P1))==0);
    if (have_footer) assert(memcmp(b+strlen(HEAD)+strlen(P1),FOOT,strlen(FOOT))==0);
    assert(close(fd)==0);
}

static void expect(int dirfd, const char *src,const char *dest,bool recover,
                   spica_store_code_t code)
{
    spica_record_publish_info_t info;
    spica_store_status_t r=spica_record_publish(dirfd,src,dest,recover,&info);
    if (r.code!=code) {
        fprintf(stderr,"Expected %d got %d (errno %d) for %s\n",(int)code,(int)r.code,r.sys_errno,dest);
        abort();
    }
}

int main(void)
{
    char path[]="/tmp/spica-publish-XXXXXX";
    struct stat before, after;
    int dirfd,fd,locked;
    const char *temp_name=".fresh.gpx.pending";
    assert(mkdtemp(path)!=NULL);
    dirfd=open(path,O_RDONLY|O_DIRECTORY);
    assert(dirfd>=0);

    reset_journal(dirfd);
    append_record(dirfd,"G1F:",FOOT);
    assert(fstatat(dirfd,"ride.srl",&before,AT_SYMLINK_NOFOLLOW)==0);
    expect(dirfd,"ride.srl","fresh.gpx",false,SPICA_STORE_OK);
    check_output(dirfd,"fresh.gpx",true);
    assert(fstatat(dirfd,"ride.srl",&after,AT_SYMLINK_NOFOLLOW)==0);
    assert(before.st_size==after.st_size);
    assert(fstatat(dirfd,temp_name,&after,AT_SYMLINK_NOFOLLOW)<0 && errno==ENOENT);
    expect(dirfd,"ride.srl","fresh.gpx",false,SPICA_STORE_BUSY);
    check_output(dirfd,"fresh.gpx",true);
    assert(symlinkat("fresh.gpx",dirfd,"linked.gpx")==0);
    expect(dirfd,"ride.srl","linked.gpx",false,SPICA_STORE_BUSY);
    assert(unlinkat(dirfd,"linked.gpx",0)==0);

    reset_journal(dirfd);
    expect(dirfd,"ride.srl","refused.gpx",false,SPICA_STORE_INVALID);
    expect(dirfd,"ride.srl","recovered.gpx",true,SPICA_STORE_OK);
    check_output(dirfd,"recovered.gpx",true);
    assert(fstatat(dirfd,"ride.srl",&after,AT_SYMLINK_NOFOLLOW)==0);
    assert(before.st_size > after.st_size);

    reset_journal(dirfd);
    fd=openat(dirfd,"ride.srl",O_WRONLY|O_APPEND);
    assert(fd>=0 && write(fd,"SRL1\1",5)==5 && close(fd)==0);
    assert(fstatat(dirfd,"ride.srl",&before,AT_SYMLINK_NOFOLLOW)==0);
    expect(dirfd,"ride.srl","torn-denied.gpx",false,SPICA_STORE_INVALID);
    expect(dirfd,"ride.srl","salvaged.gpx",true,SPICA_STORE_OK);
    check_output(dirfd,"salvaged.gpx",true);
    assert(fstatat(dirfd,"ride.srl",&after,AT_SYMLINK_NOFOLLOW)==0);
    assert(before.st_size==after.st_size);

    reset_journal(dirfd);
    fd=openat(dirfd,"ride.srl",O_WRONLY|O_APPEND);
    assert(fd>=0 && write(fd,"BAD",3)==3 && close(fd)==0);
    expect(dirfd,"ride.srl","invalid-torn.gpx",true,SPICA_STORE_OK); /* incomplete tail */

    reset_journal(dirfd);
    fd=openat(dirfd,"ride.srl",O_RDWR);
    assert(fd>=0);
    assert(pwrite(fd,"X",1,10+4+strlen(HEAD)+10+4+4)==1);
    assert(close(fd)==0);
    expect(dirfd,"ride.srl","corrupt.gpx",true,SPICA_STORE_CORRUPT);

    reset_journal(dirfd);
    assert(linkat(dirfd,"ride.srl",dirfd,"alias.srl",0)==0);
    expect(dirfd,"ride.srl","hardlink.gpx",true,SPICA_STORE_INVALID);
    assert(unlinkat(dirfd,"alias.srl",0)==0);
    assert(symlinkat("ride.srl",dirfd,"alias.srl")==0);
    expect(dirfd,"alias.srl","source-symlink.gpx",true,SPICA_STORE_IO);
    assert(unlinkat(dirfd,"alias.srl",0)==0);

    locked=openat(dirfd,"ride.srl",O_RDWR);
    assert(locked>=0 && flock(locked,LOCK_EX|LOCK_NB)==0);
    expect(dirfd,"ride.srl","locked.gpx",true,SPICA_STORE_BUSY);
    assert(close(locked)==0);

    fd=openat(dirfd,".occupied.gpx.pending",O_WRONLY|O_CREAT|O_EXCL,0600);
    assert(fd>=0 && close(fd)==0);
    expect(dirfd,"ride.srl","occupied.gpx",true,SPICA_STORE_BUSY);
    assert(unlinkat(dirfd,".occupied.gpx.pending",0)==0);

    expect(dirfd,"../ride.srl","bad.gpx",true,SPICA_STORE_INVALID);
    expect(dirfd,"ride.srl","../bad.gpx",true,SPICA_STORE_INVALID);
    expect(dirfd,"ride.srl","wrong.xml",true,SPICA_STORE_INVALID);
    expect(dirfd,"ride.srl","none.gpx",true,SPICA_STORE_OK);
    check_output(dirfd,"none.gpx",true);
    expect(dirfd,"missing.srl","no-such.gpx",true,SPICA_STORE_MISSING);

    assert(close(dirfd)==0);
    puts("GPX no-clobber publisher integration: PASS");
    return 0;
}
