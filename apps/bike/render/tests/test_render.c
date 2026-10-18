#include "spica_render.h"
#include <assert.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static uint16_t screen[320u * 480u];

static void check_clip(void)
{
    uint16_t pixels[26];
    const uint8_t bits[2] = {0x80, 0x40};
    spica_canvas_t c;
    spica_frame_t frame;
    size_t i;
    for (i = 0; i < 26; ++i) pixels[i] = 0xbeef;
    assert(!spica_canvas_bind(&c, pixels, 20, 5, 3, 7));
    assert(!spica_canvas_bind(&c, pixels, 26, 321, 1, 321));
    assert(!spica_canvas_bind(&c, pixels, 26, 5, 3, 4));
    assert(spica_canvas_bind(&c, pixels, 26, 5, 3, 7));
    frame = spica_canvas_frame(&c);
    assert(frame.pixels == pixels && frame.stride_bytes == 14);
    spica_canvas_clear(&c, 0);
    for (i = 0; i < 26; ++i)
        assert(pixels[i] == ((i < 21 && i % 7 < 5) ? 0 : 0xbeef));
    spica_canvas_rect(&c, -2, -2, 4, 4, 0x1234);
    assert(pixels[0] == 0x1234 && pixels[8] == 0x1234);
    spica_canvas_rect(&c, 4, 2, INT32_MAX, INT32_MAX, 0xabcd);
    assert(pixels[18] == 0xabcd && pixels[20] == 0xbeef);
    spica_canvas_pixel(&c, INT32_MAX, 2, 7);
    assert(pixels[18] == 0xabcd);
    assert(!spica_canvas_bitmap(&c, 1, 0, bits, 1, 2, 2, 1, 4, 5, true));
    assert(spica_canvas_bitmap(&c, 1, 0, bits, 2, 2, 2, 1, 4, 5, true));
    assert(pixels[1] == 4 && pixels[2] == 5 && pixels[9] == 4);
    assert(spica_canvas_text(&c, 0, 0, "A", 1, 0, 0xffff) == 0);
    assert(spica_canvas_text(&c, 0, 0, "A", 1, 1, 0xffff) == 1);
}

static uint64_t draw(void)
{
    spica_canvas_t c;
    uint64_t h = UINT64_C(14695981039346656037);
    size_t i;
    assert(spica_canvas_bind(&c, screen, 320u * 480u, 320, 480, 320));
    spica_canvas_clear(&c, 0);
    spica_canvas_rect(&c, 0, 0, 320, 42, 0xffff);
    spica_canvas_text(&c, 14, 11, "SPICABIKE", 16, 2, 0);
    spica_canvas_text(&c, 18, 70, "SPEED", 12, 3, 0xffff);
    spica_canvas_text(&c, 20, 131, "28.4", 8, 4, 0xffff);
    spica_canvas_text(&c, 230, 210, "KM/H", 6, 1, 0xffff);
    spica_canvas_rect(&c, 12, 244, 296, 2, 0x07e0);
    spica_canvas_text(&c, 18, 279, "DIST 12.3 KM", 20, 2, 0xffff);
    spica_canvas_text(&c, 18, 342, "MOVING 01:23", 20, 2, 0xffff);
    spica_canvas_rect(&c, 12, 403, 296, 1, 0xffff);
    spica_canvas_text(&c, 18, 424, "GPS FIX", 12, 2, 0x07e0);
    for (i = 0; i < 320u * 480u; ++i) {
        h = (h ^ (uint8_t)screen[i]) * UINT64_C(1099511628211);
        h = (h ^ (uint8_t)(screen[i] >> 8)) * UINT64_C(1099511628211);
    }
    return h;
}

int main(int argc, char **argv)
{
    uint64_t expected;
    FILE *f;
    size_t i;
    check_clip();
    assert(draw() == UINT64_C(0x367b096d1cecaefd));
    f = fopen("tests/fixtures/dashboard.fnv64", "r");
    assert(f != NULL && fscanf(f, "%" SCNx64, &expected) == 1);
    assert(fclose(f) == 0 && expected == draw());
    if (argc == 2 && strcmp(argv[1], "--ppm") == 0) {
        printf("P6\n320 480\n255\n");
        for (i = 0; i < 320u * 480u; ++i) {
            unsigned v = screen[i];
            unsigned char rgb[3] = {
                (unsigned char)(((v >> 11) & 31u) * 255u / 31u),
                (unsigned char)(((v >> 5) & 63u) * 255u / 63u),
                (unsigned char)((v & 31u) * 255u / 31u)
            };
            assert(fwrite(rgb, 1, 3, stdout) == 3);
        }
    } else {
        assert(argc == 1);
        puts("Spica RGB565 rendering host tests: OK");
    }
    return 0;
}
