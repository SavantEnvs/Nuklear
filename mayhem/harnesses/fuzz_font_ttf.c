/* TrueType font baking: nk_font_atlas_add_from_memory + nk_font_atlas_bake (embedded stb_truetype +
 * stb_rect_pack). Input: 4 config bytes, then the TTF file. */
#include "nk_fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct nk_font_atlas atlas;
    struct nk_font_config cfg;
    struct nk_font *font;
    const void *img;
    int w = 0, h = 0;
    float height;
    nk_rune rng[3];
    uint8_t c0, c1, c2, c3;
    if (size < 4) return -1;
    c0 = data[0]; c1 = data[1]; c2 = data[2]; c3 = data[3];
    data += 4; size -= 4;
    /* Precondition from the format: stb_truetype reads the 12-byte sfnt offset table unconditionally
     * (stbtt_GetFontOffsetForIndex/stbtt_InitFont take no length), so anything shorter is not a font. */
    if (size < 12) return -1;
    height = 6.0f + (float)(c0 % 40);        /* bounded atlas size */
    cfg = nk_font_config(height);
    cfg.oversample_h = (unsigned char)(1 + c1 % 3);
    cfg.oversample_v = (unsigned char)(1 + (c1 >> 2) % 2);
    cfg.pixel_snap = (c1 >> 4) & 1;
    if (c2 & 1) cfg.range = nk_font_cyrillic_glyph_ranges();
    else if (c2 & 2) {                         /* a small input-chosen range: cheap execs (the
                                                 * Chinese table bakes thousands of glyphs per input) */
        rng[0] = (nk_rune)(0x20 + c3 * 4u); rng[1] = rng[0] + (nk_rune)(c2 >> 3); rng[2] = 0;
        cfg.range = rng;
    }
    nk_font_atlas_init_default(&atlas);
    nk_font_atlas_begin(&atlas);
    font = nk_font_atlas_add_from_memory(&atlas, (void *)data, size, height, (c2 & 4) ? NULL : &cfg);
    if (font) {
        img = nk_font_atlas_bake(&atlas, &w, &h, (c3 & 1) ? NK_FONT_ATLAS_RGBA32 : NK_FONT_ATLAS_ALPHA8);
        if (img) {
            struct nk_draw_null_texture nul;
            struct nk_user_font_glyph g;
            const char txt[] = "Hello, Nuklear! \xd0\x96\xe4\xb8\xad";
            float width;
            nk_font_atlas_end(&atlas, nk_handle_id(1), &nul);
            width = font->handle.width(font->handle.userdata, font->handle.height, txt, (int)sizeof(txt) - 1);
            font->handle.query(font->handle.userdata, font->handle.height, &g, 'A', 'V');
            (void)width;
        }
    }
    nk_font_atlas_clear(&atlas);
    return 0;
}
