# WP-0B-04 — RGB565 software renderer

Portable C99 drawing into a caller-owned, bounded RGB565 buffer (up to 320x480), without allocation or UI toolkit. The bind API checks capacity and pixel stride; the frame API supplies the existing display-service frame contract (byte stride).

The renderer supports clipped pixels, rectangles, MSB-first 1-bit bitmaps and scaled 5x7 text. A fallback glyph is used for unsupported characters. All hardware-specific framebuffer details are deliberately absent.

Host verification: `make -C apps/bike/render test` uses strict C99, checks invalid dimensions, clipped drawing, guard pixels, bitmap input, text and a deterministic 320x480 dashboard hash (fixture: `tests/fixtures/dashboard.fnv64`). `make -C apps/bike/render snapshot` emits a disposable PPM image for inspection.

The host snapshot is not GT-I5700 screen evidence. Real pixel layout, physical input/display bindings and performance remain MANUAL WP-0B-07 / WP-0B-08. Dashboard product UI is a separate WP-1-03.
