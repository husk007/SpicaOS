#define _POSIX_C_SOURCE 200809L
#include "spica_record_repair.h"
#include "spica_record_probe.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Host-only deterministic race fixture: the semantic scan is a stub that
 * reports a verified torn tail, then the openat linker hook replaces its
 * filename with a FIFO at the precise scan/open boundary. */
static bool replace_on_open;
static bool replaced;
static bool saw_nonblock;

spica_store_status_t spica_record_probe(int dirfd, const char *name,
                                        spica_record_probe_t *out)
{
    spica_store_status_t result = {SPICA_STORE_TORN_TAIL, 0};
    (void)dirfd;
    assert(strcmp(name, "ride.srl") == 0);
    assert(out != NULL);
    memset(out, 0, sizeof(*out));
    out->verified_bytes = 20u;
    out->torn_tail = true;
    return result;
}

spica_store_status_t spica_store_from_errno(int err)
{
    spica_store_status_t result = {SPICA_STORE_IO, err};
    if (err == ENOENT) result.code = SPICA_STORE_MISSING;
    return result;
}

int __real_openat(int dirfd, const char *path, int flags, ...);
int __wrap_openat(int dirfd, const char *path, int flags, ...)
{
    mode_t mode = 0;
    if ((flags & O_CREAT) != 0) {
        va_list ap;
        va_start(ap, flags);
        mode = (mode_t)va_arg(ap, int);
        va_end(ap);
    }
    if (replace_on_open && !replaced && strcmp(path, "ride.srl") == 0 &&
        (flags & O_RDWR) != 0) {
        assert(renameat(dirfd, path, dirfd, "original.srl") == 0);
        assert(mkfifoat(dirfd, path, 0600) == 0);
        replaced = true;
        saw_nonblock = (flags & O_NONBLOCK) != 0;
        /* Fail before a potentially blocking open in the vulnerable code.
         * This makes the regression deterministic instead of hanging CI. */
        if (!saw_nonblock) {
            errno = EWOULDBLOCK;
            return -1;
        }
    }
    return __real_openat(dirfd, path, flags, mode);
}

int main(void)
{
    char folder[] = "/tmp/spica-repair-swap-XXXXXX";
    char *path = mkdtemp(folder);
    struct stat st;
    spica_store_status_t result;
    int dirfd, fd;
    assert(path != NULL);
    dirfd = open(path, O_RDONLY | O_DIRECTORY);
    assert(dirfd >= 0);
    fd = openat(dirfd, "ride.srl", O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(fd >= 0);
    assert(write(fd, "123456789012345678901234", 24u) == 24);
    assert(close(fd) == 0);

    replace_on_open = true;
    result = spica_record_repair_tail(dirfd, "ride.srl", 20u, 24u);
    replace_on_open = false;
    assert(replaced && saw_nonblock);
    assert(result.code == SPICA_STORE_BUSY);
    assert(fstatat(dirfd, "original.srl", &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISREG(st.st_mode) && st.st_size == 24);
    assert(fstatat(dirfd, "ride.srl", &st, AT_SYMLINK_NOFOLLOW) == 0);
    assert(S_ISFIFO(st.st_mode));

    assert(unlinkat(dirfd, "ride.srl", 0) == 0);
    assert(unlinkat(dirfd, "original.srl", 0) == 0);
    assert(close(dirfd) == 0);
    assert(rmdir(path) == 0);
    puts("Spica explicit GPX repair FIFO-swap host guard: OK");
    return 0;
}
