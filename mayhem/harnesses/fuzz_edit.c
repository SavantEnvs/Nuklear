/* Edit widgets driven by input events: nk_edit_string (single/multi-line) and nk_edit_buffer over an
 * nk_text_edit, with clipboard callbacks. Reaches nk_do_edit, the text editor key/click/drag handling,
 * undo/redo and the edit scrollbar. Input: 2 config bytes, initial text length + text, then frames. */
#include "nk_events.h"

static char clip_buf[256];
static int clip_len;
static void fz_copy(nk_handle h, const char *text, int len)
{
    (void)h;
    /* nk_do_edit calls copy(userdata, NULL, 0) when the selection is empty. */
    if (!text || len <= 0) { clip_len = 0; return; }
    if (len > (int)sizeof(clip_buf)) len = (int)sizeof(clip_buf);
    memcpy(clip_buf, text, (size_t)len);
    clip_len = len;
}
static void fz_paste(nk_handle h, struct nk_text_edit *edit)
{
    (void)h;
    nk_textedit_paste(edit, clip_buf, clip_len);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    static const nk_flags edit_kinds[] = { NK_EDIT_SIMPLE, NK_EDIT_FIELD, NK_EDIT_BOX, NK_EDIT_EDITOR,
                                           NK_EDIT_FIELD | NK_EDIT_SIG_ENTER, NK_EDIT_BOX | NK_EDIT_READ_ONLY,
                                           NK_EDIT_EDITOR | NK_EDIT_NO_HORIZONTAL_SCROLL, NK_EDIT_BOX | NK_EDIT_AUTO_SELECT };
    static const nk_plugin_filter filters[] = { NULL, nk_filter_default, nk_filter_ascii, nk_filter_float,
                                                nk_filter_decimal, nk_filter_hex, nk_filter_oct, nk_filter_binary };
    struct nk_context ctx;
    struct nk_text_edit te;
    struct fz f;
    char field[64];
    int field_len = 0, field_max, frames, i;
    uint8_t c0, c1, init_len;
    if (size < 3) return -1;
    fz_font_init();
    f.d = data; f.n = size; f.p = 0;
    c0 = fz_u8(&f); c1 = fz_u8(&f);
    init_len = fz_u8(&f) % 48;
    field_max = 1 + (c1 % (int)sizeof(field));
    memset(field, 0, sizeof(field));
    for (i = 0; i < init_len && fz_left(&f); ++i) field[field_len++] = (char)fz_u8(&f);
    if (field_len > field_max) field_len = field_max;

    clip_len = 0;
    nk_init_default(&ctx, &fz_font->handle);
    ctx.clip.copy = fz_copy;
    ctx.clip.paste = fz_paste;
    ctx.clip.userdata = nk_handle_ptr(NULL);
    nk_textedit_init_default(&te);
    if (field_len) nk_textedit_text(&te, field, field_len);
    if (c1 & 0x80) te.single_line = 0;

    frames = 0;
    while (fz_left(&f) && frames++ < 64) {
        fz_feed_events(&ctx, &f);
        if (nk_begin(&ctx, "edit", nk_rect(0, 0, FZ_W, FZ_H), NK_WINDOW_BORDER | ((c0 & 0x40) ? NK_WINDOW_SCROLL_AUTO_HIDE : 0))) {
            nk_layout_row_dynamic(&ctx, 30, 1);
            if (frames == 1 && (c0 & 0x80)) nk_edit_focus(&ctx, edit_kinds[c0 & 7]);
            nk_edit_string(&ctx, edit_kinds[c0 & 7], field, &field_len, field_max, filters[(c0 >> 3) & 7]);
            nk_layout_row_dynamic(&ctx, 200, 1);
            nk_edit_buffer(&ctx, edit_kinds[(c1 >> 4) & 7] | NK_EDIT_MULTILINE, &te, filters[(c0 >> 3) & 7]);
            nk_layout_row_dynamic(&ctx, 60, 1);
            nk_edit_string(&ctx, NK_EDIT_BOX, field, &field_len, field_max, NULL);
        }
        nk_end(&ctx);
        nk_clear(&ctx);
    }
    nk_textedit_free(&te);
    nk_free(&ctx);
    return 0;
}
