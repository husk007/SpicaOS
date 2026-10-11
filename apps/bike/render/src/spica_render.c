#include "spica_render.h"
#include <limits.h>
#include <string.h>

static bool ready(const spica_canvas_t *c)
{
    return c != NULL && c->pixels != NULL && c->width > 0 && c->height > 0 &&
           c->width <= SPICA_RENDER_MAX_WIDTH &&
           c->height <= SPICA_RENDER_MAX_HEIGHT &&
           c->stride_pixels >= c->width &&
           c->stride_pixels <= UINT32_MAX / sizeof(uint16_t) &&
           c->stride_pixels <= SIZE_MAX / c->height &&
           c->capacity_pixels >= (size_t)c->stride_pixels * c->height;
}

bool spica_canvas_bind(spica_canvas_t *c, uint16_t *pixels,
                       size_t capacity_pixels, uint16_t width,
                       uint16_t height, uint32_t stride_pixels)
{
    spica_canvas_t next;
    if (c == NULL) return false;
    memset(c, 0, sizeof(*c));
    next.pixels = pixels;
    next.capacity_pixels = capacity_pixels;
    next.width = width;
    next.height = height;
    next.stride_pixels = stride_pixels;
    if (!ready(&next)) return false;
    *c = next;
    return true;
}

spica_frame_t spica_canvas_frame(const spica_canvas_t *c)
{
    spica_frame_t frame;
    memset(&frame, 0, sizeof(frame));
    if (ready(c)) {
        frame.pixels = c->pixels;
        frame.width = c->width;
        frame.height = c->height;
        frame.stride_bytes = c->stride_pixels * sizeof(uint16_t);
        frame.format = SPICA_PIXEL_RGB565;
    }
    return frame;
}

void spica_canvas_pixel(spica_canvas_t *c, int32_t x, int32_t y,
                        uint16_t rgb565)
{
    if (!ready(c) || x < 0 || y < 0 || x >= c->width || y >= c->height)
        return;
    c->pixels[(size_t)y * c->stride_pixels + (size_t)x] = rgb565;
}

void spica_canvas_rect(spica_canvas_t *c, int32_t x, int32_t y,
                       int32_t w, int32_t h, uint16_t rgb565)
{
    int64_t left, top, right, bottom, xx, yy;
    if (!ready(c) || w <= 0 || h <= 0) return;
    left = x < 0 ? 0 : x;
    top = y < 0 ? 0 : y;
    right = (int64_t)x + w;
    bottom = (int64_t)y + h;
    if (right > c->width) right = c->width;
    if (bottom > c->height) bottom = c->height;
    if (left >= right || top >= bottom) return;
    for (yy = top; yy < bottom; ++yy) {
        size_t row = (size_t)yy * c->stride_pixels;
        for (xx = left; xx < right; ++xx)
            c->pixels[row + (size_t)xx] = rgb565;
    }
}

void spica_canvas_clear(spica_canvas_t *c, uint16_t rgb565)
{
    if (ready(c)) spica_canvas_rect(c, 0, 0, c->width, c->height, rgb565);
}

bool spica_canvas_bitmap(spica_canvas_t *c, int32_t x, int32_t y,
                         const uint8_t *bitmap, size_t bitmap_len,
                         uint16_t width, uint16_t height,
                         size_t stride_bytes, uint16_t fg, uint16_t bg,
                         bool opaque)
{
    int64_t left, right, top, bottom, xx, yy;
    if (!ready(c) || bitmap == NULL || width == 0 || height == 0 ||
        stride_bytes < ((size_t)width + 7u) / 8u ||
        stride_bytes > SIZE_MAX / height ||
        bitmap_len < stride_bytes * height) return false;
    left = x < 0 ? 0 : x;
    top = y < 0 ? 0 : y;
    right = (int64_t)x + width;
    bottom = (int64_t)y + height;
    if (right > c->width) right = c->width;
    if (bottom > c->height) bottom = c->height;
    for (yy = top; yy < bottom; ++yy) {
        size_t row = (size_t)(yy - y) * stride_bytes;
        for (xx = left; xx < right; ++xx) {
            size_t px = (size_t)(xx - x);
            bool set = (bitmap[row + px / 8u] & (0x80u >> (px % 8u))) != 0;
            if (set || opaque)
                c->pixels[(size_t)yy * c->stride_pixels + (size_t)xx] = set ? fg : bg;
        }
    }
    return true;
}

/* Five low-order bits per row, top to bottom; no font dependency at runtime. */
static const uint8_t font[][7] = {
    {14,17,19,21,25,17,14}, /* 0 */
    {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2},
    {31,16,30,1,1,17,14}, {6,8,16,30,17,17,14},
    {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,2,12}, /* 9 */
    {14,17,17,31,17,17,17}, /* A */
    {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16}, {14,17,16,23,17,17,15},
    {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,18,18,12}, {17,18,20,24,20,18,17},
    {16,16,16,16,16,16,31}, {17,27,21,21,17,17,17},
    {17,25,21,19,17,17,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13},
    {30,17,17,30,20,18,17}, {15,16,16,14,1,1,30},
    {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,21,10},
    {17,17,10,4,10,17,17}, {17,17,10,4,4,4,4},
    {31,1,2,4,8,16,31}, /* Z */
    {0,0,0,0,0,0,0}, /* space */
    {0,0,0,0,0,12,12}, /* . */
    {0,4,4,0,4,4,0}, /* : */
    {0,0,0,31,0,0,0}, /* - */
    {1,1,2,4,8,16,16}, /* / */
    {25,26,2,4,8,11,19}, /* % */
    {14,17,1,2,4,0,4} /* ? */
};

static const uint8_t *glyph(char ch)
{
    if (ch >= '0' && ch <= '9') return font[(unsigned)(ch - '0')];
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    if (ch >= 'A' && ch <= 'Z') return font[10u + (unsigned)(ch - 'A')];
    switch (ch) {
    case ' ': return font[36];
    case '.': return font[37];
    case ':': return font[38];
    case '-': return font[39];
    case '/': return font[40];
    case '%': return font[41];
    default: return font[42];
    }
}

size_t spica_canvas_text(spica_canvas_t *c, int32_t x, int32_t y,
                         const char *text, size_t max_chars,
                         uint8_t scale, uint16_t fg)
{
    size_t n;
    int64_t cursor_x = x, cursor_y = y;
    if (!ready(c) || text == NULL || scale < 1 || scale > 4) return 0;
    if (max_chars > 128) max_chars = 128;
    for (n = 0; n < max_chars && text[n] != '\0'; ++n) {
        unsigned row, col;
        const uint8_t *bits;
        if (text[n] == '\n') {
            cursor_x = x;
            cursor_y += 9 * scale;
            continue;
        }
        bits = glyph(text[n]);
        for (row = 0; row < 7; ++row) {
            for (col = 0; col < 5; ++col) {
                int64_t xx = cursor_x + (int64_t)col * scale;
                int64_t yy = cursor_y + (int64_t)row * scale;
                if ((bits[row] & (uint8_t)(1u << (4u - col))) != 0 &&
                    xx >= INT32_MIN && xx <= INT32_MAX &&
                    yy >= INT32_MIN && yy <= INT32_MAX)
                    spica_canvas_rect(c, (int32_t)xx, (int32_t)yy,
                                      scale, scale, fg);
            }
        }
        cursor_x += 6 * scale;
    }
    return n;
}
