#ifndef SPICA_RENDER_H
#define SPICA_RENDER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "spica_services.h"

#define SPICA_RENDER_MAX_WIDTH 320u
#define SPICA_RENDER_MAX_HEIGHT 480u

/* Caller owns the RGB565 pixel storage. Pixel values are native-endian uint16_t. */
typedef struct {
    uint16_t *pixels;
    size_t capacity_pixels;
    uint32_t stride_pixels;
    uint16_t width;
    uint16_t height;
} spica_canvas_t;

/* Rejects undersized buffers, invalid strides and dimensions above 320x480. */
bool spica_canvas_bind(spica_canvas_t *canvas, uint16_t *pixels,
                       size_t capacity_pixels, uint16_t width,
                       uint16_t height, uint32_t stride_pixels);
spica_frame_t spica_canvas_frame(const spica_canvas_t *canvas);
void spica_canvas_clear(spica_canvas_t *canvas, uint16_t rgb565);
void spica_canvas_pixel(spica_canvas_t *canvas, int32_t x, int32_t y,
                        uint16_t rgb565);
/* Half-open rectangle [x,x+w) x [y,y+h), safely clipped. */
void spica_canvas_rect(spica_canvas_t *canvas, int32_t x, int32_t y,
                       int32_t w, int32_t h, uint16_t rgb565);
/* Most-significant bit is the leftmost pixel; padding bits ignored. */
bool spica_canvas_bitmap(spica_canvas_t *canvas, int32_t x, int32_t y,
                         const uint8_t *bitmap, size_t bitmap_len,
                         uint16_t width, uint16_t height,
                         size_t stride_bytes, uint16_t fg, uint16_t bg,
                         bool opaque);
/* Uppercase 5x7 font, digits, space and common punctuation; scale 1..4. */
size_t spica_canvas_text(spica_canvas_t *canvas, int32_t x, int32_t y,
                         const char *text, size_t max_chars,
                         uint8_t scale, uint16_t fg);

#endif
