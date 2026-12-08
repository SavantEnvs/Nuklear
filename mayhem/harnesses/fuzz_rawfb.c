/* The rawfb software renderer (demo/rawfb/nuklear_rawfb.h): event-driven widget frames
 * (gui_frame.h) rasterized by nk_rawfb_render into a memory framebuffer, with nk_rawfb_resize_fb. */
#define GUI_NO_ARCS
#include "gui_frame.h"
#define NK_RAWFB_IMPLEMENTATION
#include "../../demo/rawfb/nuklear_rawfb.h"

#define FB_W 512
#define FB_H 512
static uint32_t fb[FB_W * FB_H];
static unsigned char tex[1024 * 1024];

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct rawfb_context *r;
    struct rawfb_pl pl;
    struct gui_state st;
    struct fz f;
    int frames = 0;
    uint8_t c0;
    unsigned w, h;
    if (size < 4) return -1;
    f.d = data; f.n = size; f.p = 0;
    c0 = fz_u8(&f);
    memset(&pl, 0, sizeof(pl));
    pl.bytesPerPixel = 4;
    /* XRGB8888 / XBGR8888 layouts; the channel at bit 24 drops at least one bit so the demo's
     * (int)channel << 24 stays in range (it is signed-int UB at 255 << 24 in the demo code). */
    if (c0 & 1) { pl.rshift = 0; pl.gshift = 8; pl.bshift = 16; }
    else        { pl.rshift = 16; pl.gshift = 8; pl.bshift = 0; }
    pl.ashift = 24; pl.aloss = 1 + ((c0 >> 1) & 3);
    w = 64 + (unsigned)fz_u16(&f) % (FB_W - 63);
    h = 64 + (unsigned)fz_u16(&f) % (FB_H - 63);
    r = nk_rawfb_init(fb, tex, w, h, w * 4, pl);
    if (!r) abort();
    gui_state_init(&st, &f);
    while (fz_left(&f) && frames++ < 32) {
        uint8_t op = fz_u8(&f);
        if (op == 0xff) {
            w = 64 + (unsigned)fz_u16(&f) % (FB_W - 63);
            h = 64 + (unsigned)fz_u16(&f) % (FB_H - 63);
            nk_rawfb_resize_fb(r, fb, w, h, w * 4, pl);
        }
        fz_feed_events(&r->ctx, &f);
        gui_frame(&r->ctx, &st);
        nk_rawfb_render(r, nk_rgb(30, 30, 30), op & 1);
    }
    nk_font_atlas_clear(&r->atlas);
    nk_rawfb_shutdown(r);
    return 0;
}
