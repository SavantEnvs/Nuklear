/* Known-answer functional checks of the Nuklear library (the repo ships no test suite).
 * Prints one "PASS <name>" / "FAIL <name>" line per check; mayhem/test.sh counts them. */
#define NK_IMPLEMENTATION
#include "harnesses/nk_events.h"
#define NK_RAWFB_IMPLEMENTATION
#include "../demo/rawfb/nuklear_rawfb.h"

static int fails;
#define CHECK(name, cond) do { int ok_ = !!(cond); printf("%s %s\n", ok_ ? "PASS" : "FAIL", name); fails += !ok_; } while (0)

static unsigned char *read_file(const char *path, long *len)
{
    FILE *fp = fopen(path, "rb"); unsigned char *b; 
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END); *len = ftell(fp); fseek(fp, 0, SEEK_SET);
    b = malloc((size_t)*len); if (fread(b, 1, (size_t)*len, fp) != (size_t)*len) { free(b); b = NULL; }
    fclose(fp); return b;
}

int main(int argc, char **argv)
{
    const char *fontdir = argc > 1 ? argv[1] : "extra_font";
    char *end, path[512], out[8];
    nk_rune u; int l, score;
    struct nk_color c;
    (void)l;

    /* string / number helpers */
    CHECK("strtoi", nk_strtoi("123abc", &end) == 123 && *end == 'a');
    CHECK("strtoi_neg", nk_strtoi("-42", &end) == -42);
    CHECK("strtod", fabs(nk_strtod("1.5e2", &end) - 150.0) < 1e-9);
    CHECK("strtof", fabsf(nk_strtof("-0.25", &end) + 0.25f) < 1e-6f);
    CHECK("stricmp", nk_stricmp("NuKlear", "nuklear") == 0 && nk_stricmp("a", "b") != 0);
    CHECK("strfilter", nk_strfilter("hello world", "wor") == 1 && nk_strfilter("hello", "xyz") == 0);
    CHECK("fuzzy_match", nk_strmatch_fuzzy_string("Nuklear", "Nkl", &score) == 1 &&
                         nk_strmatch_fuzzy_string("Nuklear", "zz", &score) == 0);
    CHECK("utf_decode", nk_utf_decode("\xe2\x82\xac", &u, 3) == 3 && u == 0x20AC);
    CHECK("utf_encode", nk_utf_encode(0x1F600, out, 8) == 4 && memcmp(out, "\xf0\x9f\x98\x80", 4) == 0);
    CHECK("utf_len", nk_utf_len("a\xc3\xa9\xe2\x82\xac", 6) == 3);
    c = nk_rgb_hex("#FF8000");
    CHECK("rgb_hex", c.r == 255 && c.g == 128 && c.b == 0 && c.a == 255);
    c = nk_rgba_hex("10203040");
    CHECK("rgba_hex", c.r == 0x10 && c.g == 0x20 && c.b == 0x30 && c.a == 0x40);
    CHECK("murmur", nk_murmur_hash("abc", 3, 0) == nk_murmur_hash("abc", 3, 0) &&
                    nk_murmur_hash("abc", 3, 0) != nk_murmur_hash("abd", 3, 0) && nk_murmur_hash("", 0, 0) == 0);

    /* nk_str */
    {
        struct nk_str s; nk_str_init_default(&s);
        nk_str_append_str_char(&s, "hello");
        nk_str_insert_at_rune(&s, 0, "\xc3\xa9", 2);
        nk_str_delete_runes(&s, 1, 1);
        CHECK("nk_str_edit", nk_str_len(&s) == 5 && nk_str_len_char(&s) == 6 && memcmp(nk_str_get_const(&s), "\xc3\xa9" "ello", 6) == 0);
        CHECK("nk_str_rune_at", nk_str_rune_at(&s, 0) == 0xE9);
        nk_str_free(&s);
    }
    /* text editor undo/redo */
    {
        struct nk_text_edit te; nk_textedit_init_default(&te); te.mode = NK_TEXT_EDIT_MODE_INSERT;
        nk_textedit_text(&te, "abc", 3);
        CHECK("textedit_text", nk_str_len_char(&te.string) == 3 && memcmp(nk_str_get_const(&te.string), "abc", 3) == 0);
        nk_textedit_undo(&te);
        printf("info undo len=%d\n", nk_str_len_char(&te.string)); CHECK("textedit_undo", nk_str_len_char(&te.string) == 2);
        nk_textedit_redo(&te);
        CHECK("textedit_redo", nk_str_len_char(&te.string) == 3);
        nk_textedit_select_all(&te);
        nk_textedit_cut(&te);
        nk_textedit_paste(&te, "xy", 2);
        CHECK("textedit_cut_paste", nk_str_len_char(&te.string) == 2 && memcmp(nk_str_get_const(&te.string), "xy", 2) == 0);
        nk_textedit_free(&te);
    }
    /* TTF baking */
    {
        long len = 0; unsigned char *ttf; struct nk_font_atlas a; struct nk_font *f; int w = 0, h = 0;
        snprintf(path, sizeof path, "%s/ProggyClean.ttf", fontdir);
        ttf = read_file(path, &len);
        CHECK("font_file", ttf != NULL);
        nk_font_atlas_init_default(&a); nk_font_atlas_begin(&a);
        f = ttf ? nk_font_atlas_add_from_memory(&a, ttf, (nk_size)len, 13.0f, NULL) : NULL;
        CHECK("font_bake", f && nk_font_atlas_bake(&a, &w, &h, NK_FONT_ATLAS_ALPHA8) && w > 0 && h > 0);
        if (f) {
            struct nk_draw_null_texture n; float wd;
            nk_font_atlas_end(&a, nk_handle_id(1), &n);
            wd = f->handle.width(f->handle.userdata, f->handle.height, "abcd", 4);
            printf("info proggy13 width(abcd)=%.2f atlas=%dx%d\n", wd, w, h);
            CHECK("font_width", wd > 20.0f && wd < 40.0f);
        }
        nk_font_atlas_clear(&a); free(ttf);
    }
    /* edit widget typed through input events */
    {
        struct nk_context ctx; char buf[32] = {0}; int len = 0, i; const char *typed = "Hi42";
        fz_font_init();
        nk_init_default(&ctx, &fz_font->handle);
        for (i = 0; i < 6; ++i) {
            nk_input_begin(&ctx);
            if (i == 1) { nk_input_motion(&ctx, 50, 45); nk_input_button(&ctx, NK_BUTTON_LEFT, 50, 45, 1); }
            if (i == 2) nk_input_button(&ctx, NK_BUTTON_LEFT, 50, 45, 0);
            if (i >= 3 && i < 5) { nk_input_char(&ctx, typed[(i - 3) * 2]); nk_input_char(&ctx, typed[(i - 3) * 2 + 1]); }
            nk_input_end(&ctx);
            if (nk_begin(&ctx, "w", nk_rect(0, 0, 300, 200), 0)) {
                nk_layout_row_dynamic(&ctx, 30, 1);
                nk_edit_focus(&ctx, NK_EDIT_FIELD);
                nk_edit_string(&ctx, NK_EDIT_FIELD, buf, &len, 32, nk_filter_default);
            }
            nk_end(&ctx); nk_clear(&ctx);
        }
        CHECK("edit_typing", len == 4 && memcmp(buf, typed, 4) == 0);
        nk_free(&ctx);
    }
    /* rawfb renders a filled rectangle */
    {
        static uint32_t fbuf[128 * 128]; static unsigned char tx[1024 * 1024];
        struct rawfb_pl pl = {4, 16, 8, 0, 24, 0, 0, 0, 1};
        struct rawfb_context *r = nk_rawfb_init(fbuf, tx, 128, 128, 512, pl);
        int red = 0, i;
        CHECK("rawfb_init", r != NULL);
        if (r) {
            nk_input_begin(&r->ctx); nk_input_end(&r->ctx);
            if (nk_begin(&r->ctx, "c", nk_rect(0, 0, 128, 128), NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) {
                nk_fill_rect(nk_window_get_canvas(&r->ctx), nk_rect(10, 10, 20, 10), 0, nk_rgb(255, 0, 0));
            }
            nk_end(&r->ctx);
            nk_rawfb_render(r, nk_rgb(0, 0, 0), 1);
            for (i = 0; i < 128 * 128; ++i) red += (fbuf[i] & 0xffffff) == 0xff0000;
            printf("info rawfb red pixels=%d\n", red);
            CHECK("rawfb_fill_rect", red >= 180 && red <= 220);
            nk_font_atlas_clear(&r->atlas);
            nk_rawfb_shutdown(r);
        }
    }
    nk_font_atlas_clear(&fz_atlas);
    printf("DONE fails=%d\n", fails);
    return fails ? 1 : 0;
}
