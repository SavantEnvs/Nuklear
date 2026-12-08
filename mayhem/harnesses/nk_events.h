/* Decodes fuzz bytes into one frame of Nuklear input events (nk_input_begin .. nk_input_end). */
#ifndef NK_EVENTS_H
#define NK_EVENTS_H
#include "nk_fuzz.h"

#define FZ_W 512
#define FZ_H 512

static void fz_feed_events(struct nk_context *ctx, struct fz *f)
{
    int i, n = fz_u8(f) % 12;
    nk_input_begin(ctx);
    for (i = 0; i < n && fz_left(f); ++i) {
        uint8_t op = fz_u8(f);
        switch (op % 8) {
        case 0: { int x = fz_u16(f) % FZ_W, y = fz_u16(f) % FZ_H; nk_input_motion(ctx, x, y); break; }
        case 1: { int b = fz_u8(f); int x = fz_u16(f) % FZ_W, y = fz_u16(f) % FZ_H;
                  nk_input_button(ctx, (enum nk_buttons)((b & 0x7f) % NK_BUTTON_MAX), x, y, (b >> 7) & 1); break; }
        case 2: { int k = fz_u8(f); nk_input_key(ctx, (enum nk_keys)((k & 0x7f) % NK_KEY_MAX), (k >> 7) & 1); break; }
        case 3: nk_input_char(ctx, (char)fz_u8(f)); break;
        case 4: nk_input_unicode(ctx, (nk_rune)fz_u32(f)); break;
        case 5: { struct nk_vec2 s; s.x = (float)(int8_t)fz_u8(f) / 8.0f; s.y = (float)(int8_t)fz_u8(f) / 8.0f;
                  nk_input_scroll(ctx, s); break; }
        case 6: { nk_glyph g; g[0] = (char)fz_u8(f); g[1] = (char)fz_u8(f); g[2] = (char)fz_u8(f); g[3] = (char)fz_u8(f);
                  nk_input_glyph(ctx, g); break; }
        default: { /* key press + release in one frame (a "tap") */
                  enum nk_keys k = (enum nk_keys)(fz_u8(f) % NK_KEY_MAX);
                  nk_input_key(ctx, k, 1); nk_input_key(ctx, k, 0); break; }
        }
    }
    nk_input_end(ctx);
}

/* Default font baked once (read-only afterwards) and shared by every input's fresh context. */
static struct nk_font_atlas fz_atlas;
static struct nk_draw_null_texture fz_null;
static struct nk_font *fz_font;
static void fz_font_init(void)
{
    int w, h;
    if (fz_font) return;
    nk_font_atlas_init_default(&fz_atlas);
    nk_font_atlas_begin(&fz_atlas);
    fz_font = nk_font_atlas_add_default(&fz_atlas, 13.0f, NULL);
    if (!nk_font_atlas_bake(&fz_atlas, &w, &h, NK_FONT_ATLAS_ALPHA8)) abort();
    nk_font_atlas_end(&fz_atlas, nk_handle_id(1), &fz_null);
}
#endif
