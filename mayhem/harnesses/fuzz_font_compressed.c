/* Compressed font loaders: nk_font_atlas_add_compressed (stb LZ decompressor) and
 * nk_font_atlas_add_compressed_base85 (base85 decoder), then bake. Byte 0 picks the loader. */
#include "nk_fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct nk_font_atlas atlas;
    struct nk_font *font = NULL;
    char *copy;
    int w, h;
    uint8_t mode;
    if (size < 2) return -1;
    mode = data[0];
    data++; size--;
    /* Precondition from the format: nk_font_atlas_add_compressed reads the 16-byte stb_compress header
     * (magic, length) before looking at the size it was given. The base85 path decodes 5 chars per
     * header word, so it needs 20. */
    if (size < ((mode & 1) ? 20u : 16u)) return -1;
    nk_font_atlas_init_default(&atlas);
    nk_font_atlas_begin(&atlas);
    copy = (char *)malloc(size + 1);
    memcpy(copy, data, size);
    copy[size] = 0;  /* base85 API takes a NUL-terminated string */
    if (mode & 1)
        font = nk_font_atlas_add_compressed_base85(&atlas, copy, 13.0f, NULL);
    else
        font = nk_font_atlas_add_compressed(&atlas, copy, size, 13.0f, NULL);
    if (font && nk_font_atlas_bake(&atlas, &w, &h, NK_FONT_ATLAS_ALPHA8)) {
        struct nk_draw_null_texture nul;
        nk_font_atlas_end(&atlas, nk_handle_id(1), &nul);
        (void)font->handle.width(font->handle.userdata, font->handle.height, "abc", 3);
    }
    nk_font_atlas_clear(&atlas);
    free(copy);
    return 0;
}
