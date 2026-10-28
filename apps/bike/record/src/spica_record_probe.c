#define _POSIX_C_SOURCE 200809L
#include "spica_record_probe.h"

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define SRL_HEADER 10u
#define GPX_HEADER "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" \
                   "<gpx version=\"1.1\" creator=\"SpicaBike\" " \
                   "xmlns=\"http://www.topografix.com/GPX/1/1\">\n" \
                   "<trk><name>SpicaBike</name><trkseg>\n"
#define GPX_FOOTER "</trkseg></trk></gpx>\n"
#define SEGMENT "</trkseg>\n<trkseg>\n"

static spica_store_status_t status(spica_store_code_t code, int err)
{
    spica_store_status_t s = {code, err};
    return s;
}

static bool name_ok(const char *s)
{
    size_t i;
    if (!s || !s[0]) return false;
    for (i = 0; i <= SPICA_STORE_MAX_NAME; ++i) {
        char c = s[i];
        if (!c) return !(i == 1u && s[0] == '.') &&
                       !(i == 2u && s[0] == '.' && s[1] == '.');
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return false;
    }
    return false;
}

static uint32_t fnv1a(const unsigned char *p, size_t size)
{
    uint32_t h = UINT32_C(2166136261);
    size_t i;
    for (i = 0; i < size; ++i) h = (h ^ p[i]) * UINT32_C(16777619);
    return h;
}

static uint32_t u32le(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool tag(const char **p, const char *end, const char *needle)
{
    size_t n = strlen(needle);
    if ((size_t)(end - *p) < n || memcmp(*p, needle, n) != 0) return false;
    *p += n;
    return true;
}

static bool digits(const char **p, const char *end, size_t n, int *value)
{
    size_t i;
    int v = 0;
    if ((size_t)(end - *p) < n) return false;
    for (i = 0; i < n; ++i) {
        char c = (*p)[i];
        if (c < '0' || c > '9') return false;
        v = v * 10 + c - '0';
    }
    *p += n;
    *value = v;
    return true;
}

/* Exact 7-fractional-digit canonical coordinate grammar, without strtod. */
static bool coordinate(const char **p, const char *end, double *value,
                       int max_abs)
{
    bool negative = false;
    int integer = 0, fraction;
    size_t n = 0;
    if (*p < end && **p == '-') { negative = true; ++*p; }
    while (*p < end && **p >= '0' && **p <= '9' && n < 3u) {
        integer = integer * 10 + **p - '0';
        ++*p;
        ++n;
    }
    if (n == 0u || (n > 1u && *(*p - n) == '0') ||
        !tag(p, end, ".") || !digits(p, end, 7u, &fraction)) return false;
    /* The GPX writer rounds to seven decimals before deciding the sign;
     * it cannot emit -0.0000000 even for tiny negative raw positions. */
    if (negative && integer == 0 && fraction == 0) return false;
    *value = (negative ? -1.0 : 1.0) *
             ((double)integer + (double)fraction / 10000000.0);
    return integer <= max_abs && (integer < max_abs || fraction == 0);
}

/* Only accept decimal elevations the GPX writer can serialize. In
 * particular, do not treat a checksum-valid but out-of-range/alternate
 * spelling as a safe journal point during restart or publication.
 * Values are rounded to tenths by the writer, so the exact endpoints
 * -10000.0 and 100000.0 can arise from in-range measurements. */
static bool elevation(const char **p, const char *end)
{
    bool negative = false;
    const char *first_digit;
    unsigned magnitude = 0u;
    size_t count = 0u;
    int tenths;
    if (*p < end && **p == '-') {
        negative = true;
        ++*p;
    }
    first_digit = *p;
    while (*p < end && **p >= '0' && **p <= '9' && count < 6u) {
        magnitude = magnitude * 10u + (unsigned)(**p - '0');
        ++*p;
        ++count;
    }
    if (count == 0u || (count > 1u && first_digit[0] == '0') ||
        !tag(p, end, ".") || !digits(p, end, 1u, &tenths) ||
        !tag(p, end, "</ele>")) return false;
    if (negative && magnitude == 0u && tenths == 0) return false;
    return negative ? (magnitude < 10000u ||
                       (magnitude == 10000u && tenths == 0)) :
                      (magnitude < 100000u ||
                       (magnitude == 100000u && tenths == 0));
}

static bool leap(int y)
{
    return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
}

static bool utc(const char **p, const char *end, int64_t *result)
{
    int y, m, d, hh, mm, ss, ms, days_in_month;
    int64_t era, yoe, doy, doe;
    static const int month_days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    if (!digits(p,end,4u,&y) || !tag(p,end,"-") || !digits(p,end,2u,&m) ||
        !tag(p,end,"-") || !digits(p,end,2u,&d) || !tag(p,end,"T") ||
        !digits(p,end,2u,&hh) || !tag(p,end,":") ||
        !digits(p,end,2u,&mm) || !tag(p,end,":") ||
        !digits(p,end,2u,&ss) || !tag(p,end,".") ||
        !digits(p,end,3u,&ms) || !tag(p,end,"Z")) return false;
    if (y < 2000 || y >= 2100 || m < 1 || m > 12 ||
        hh > 23 || mm > 59 || ss > 59) return false;
    days_in_month = month_days[m] + (m == 2 && leap(y));
    if (d < 1 || d > days_in_month) return false;
    y -= m <= 2;
    era = y / 400;
    yoe = y - era * 400;
    doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    *result = ((era * 146097 + doe - 719468) * INT64_C(86400000)) +
              (int64_t)hh * 3600000 + mm * 60000 + ss * 1000 + ms;
    return true;
}

/* The read-only probe must describe one stable file, not a mixture of
 * records observed during concurrent replacement or append. Metadata is
 * conservative change evidence, not a hostile-directory race-free seal. */
static bool same_snapshot(const struct stat *initial, const struct stat *later)
{
    return S_ISREG(initial->st_mode) && S_ISREG(later->st_mode) &&
           initial->st_mode == later->st_mode &&
           initial->st_nlink == later->st_nlink &&
           initial->st_dev == later->st_dev &&
           initial->st_ino == later->st_ino &&
           initial->st_size == later->st_size &&
           initial->st_mtim.tv_sec == later->st_mtim.tv_sec &&
           initial->st_mtim.tv_nsec == later->st_mtim.tv_nsec &&
           initial->st_ctim.tv_sec == later->st_ctim.tv_sec &&
           initial->st_ctim.tv_nsec == later->st_ctim.tv_nsec;
}

static bool point(const unsigned char *raw, size_t size, spica_record_probe_t *s)
{
    const char *p = (const char *)raw, *end = p + size;
    bool segment = false;
    double lat, lon;
    int64_t time;
    if (tag(&p, end, SEGMENT)) segment = true;
    if (!tag(&p,end,"<trkpt lat=\"") || !coordinate(&p,end,&lat,90) ||
        !tag(&p,end,"\" lon=\"") || !coordinate(&p,end,&lon,180) ||
        !tag(&p,end,"\">") ) return false;
    if ((size_t)(end-p) >= 5u && memcmp(p,"<ele>",5u)==0) {
        p += 5;
        if (!elevation(&p,end)) return false;
    }
    if (!tag(&p,end,"<time>") || !utc(&p,end,&time) ||
        !tag(&p,end,"</time></trkpt>\n") || p != end ||
        (s->have_point && time <= s->last_utc_ms) ||
        (segment && !s->have_point) || s->points == UINT32_MAX ||
        (segment && s->segments == UINT32_MAX)) return false;
    ++s->points;
    if (!s->have_point || segment) ++s->segments;
    s->have_point = true;
    s->last_utc_ms = time;
    s->last_latitude_deg = lat;
    s->last_longitude_deg = lon;
    return true;
}

static bool payload(const unsigned char *p, size_t n, spica_record_probe_t *s,
                    bool first)
{
    if (n < 4u || s->finished) return false;
    if (first) return n == 4u + sizeof(GPX_HEADER)-1u &&
                      memcmp(p,"G1H:",4u)==0 &&
                      memcmp(p+4,GPX_HEADER,sizeof(GPX_HEADER)-1u)==0;
    if (memcmp(p,"G1P:",4u)==0)
        return point(p+4,n-4u,s);
    if (memcmp(p,"G1F:",4u)==0 &&
        n == 4u + sizeof(GPX_FOOTER)-1u &&
        memcmp(p+4,GPX_FOOTER,sizeof(GPX_FOOTER)-1u)==0) {
        s->finished = true;
        return true;
    }
    return false;
}

/* Exact reads bounded by previously observed stat size. */
static bool read_exact(int fd, unsigned char *out, size_t n)
{
    while (n) {
        ssize_t got = read(fd, out, n);
        if (got < 0 && errno == EINTR) continue;
        if (got == 0) {
            /* EOF before the stat-verified length is I/O failure. read(2)
             * does not set errno on EOF: never reuse a stale ENOENT/ENOSPC. */
            errno = EIO;
            return false;
        }
        if (got < 0) return false;
        out += (size_t)got;
        n -= (size_t)got;
    }
    return true;
}

spica_store_status_t spica_record_probe(int dirfd, const char *name,
                                        spica_record_probe_t *out)
{
    spica_record_probe_t found = {0};
    struct stat st, directory;
    unsigned char h[SRL_HEADER], p[SPICA_STORE_MAX_RECORD];
    off_t position = 0;
    size_t count = 0;
    spica_store_status_t r = status(SPICA_STORE_OK, 0);
    int fd;
    /* Even a rejected scan must not leave a previous verified prefix in
     * caller-owned output. NULL output has no memory to clear. */
    if (!out) return status(SPICA_STORE_INVALID, 0);
    memset(out, 0, sizeof(*out));
    if (!name_ok(name) || dirfd < 0 ||
        fstat(dirfd, &directory) < 0 || !S_ISDIR(directory.st_mode))
        return status(SPICA_STORE_INVALID, 0);
    /* Inspect file type only after a nonblocking open: an attacker or stale
     * journal name may designate a FIFO with no writer. Plain O_RDONLY would
     * block indefinitely before fstat() can reject that nonregular file.
     * O_NONBLOCK has no effect on ordinary regular-file reads. */
    fd = openat(dirfd, name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return spica_store_from_errno(errno);
    if (fstat(fd, &st) < 0) { r = spica_store_from_errno(errno); goto done; }
    if (!S_ISREG(st.st_mode) || st.st_size <= 0) {
        r = status(SPICA_STORE_CORRUPT, 0); goto done;
    }
    while (position < st.st_size) {
        unsigned n;
        if (st.st_size - position < (off_t)SRL_HEADER) {
            r = status(SPICA_STORE_TORN_TAIL, 0); break;
        }
        if (!read_exact(fd,h,sizeof(h))) {
            r = spica_store_from_errno(errno ? errno : EIO); goto done;
        }
        if (memcmp(h,"SRL1",4u) != 0) {
            r = status(SPICA_STORE_CORRUPT,0); goto done;
        }
        n = (unsigned)h[4] | ((unsigned)h[5] << 8);
        if (n == 0u || n > SPICA_STORE_MAX_RECORD) {
            r = status(SPICA_STORE_CORRUPT,0); goto done;
        }
        if ((off_t)n > st.st_size - position - (off_t)SRL_HEADER) {
            r = status(SPICA_STORE_TORN_TAIL,0); break;
        }
        if (!read_exact(fd,p,n)) {
            r = spica_store_from_errno(errno ? errno : EIO); goto done;
        }
        if (fnv1a(p,n) != u32le(h+6) || !payload(p,n,&found,count==0u)) {
            r = status(SPICA_STORE_CORRUPT,0); goto done;
        }
        position += (off_t)SRL_HEADER + (off_t)n;
        found.verified_bytes = (uint64_t)position;
        ++count;
    }
    if (count == 0u || (found.finished && r.code == SPICA_STORE_TORN_TAIL))
        r = status(SPICA_STORE_CORRUPT,0);
    if (r.code == SPICA_STORE_OK || r.code == SPICA_STORE_TORN_TAIL) {
        struct stat descriptor_after, name_after;
        /* Even a fully checksum-valid scan is unsafe if its descriptor or
         * caller-selected name changed while the records were read. */
        if (fstat(fd, &descriptor_after) < 0) {
            r = spica_store_from_errno(errno);
            goto done;
        }
        if (fstatat(dirfd, name, &name_after, AT_SYMLINK_NOFOLLOW) < 0) {
            r = errno == ENOENT ? status(SPICA_STORE_BUSY, EBUSY)
                                : spica_store_from_errno(errno);
            goto done;
        }
        if (!same_snapshot(&st, &descriptor_after) ||
            !same_snapshot(&st, &name_after)) {
            r = status(SPICA_STORE_BUSY, EBUSY);
            goto done;
        }
        found.torn_tail = r.code == SPICA_STORE_TORN_TAIL;
        *out = found;
    }
done:
    /* Neither a complete scan nor a verified torn prefix is usable when
     * closing the read-only journal descriptor reports an I/O failure. */
    if (close(fd) < 0 &&
        (r.code == SPICA_STORE_OK || r.code == SPICA_STORE_TORN_TAIL))
        r = spica_store_from_errno(errno);
    if (r.code != SPICA_STORE_OK && r.code != SPICA_STORE_TORN_TAIL)
        memset(out, 0, sizeof(*out));
    return r;
}
