/* Op-code interpreter over the public nk_textedit_* (undo/redo state machine, paste/cut/delete) and
 * nk_str_* (UTF-8 aware insert/delete/at_rune) APIs, on growable and fixed-size buffers. */
#include "nk_fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct nk_text_edit te;
    struct nk_str str;
    static char fixed_te[256], fixed_str[128];
    struct fz f;
    uint8_t mode;
    int ops = 0;
    if (size < 1) return -1;
    f.d = data; f.n = size; f.p = 0;
    mode = fz_u8(&f);
    if (mode & 1) nk_textedit_init_fixed(&te, fixed_te, 16 + (mode >> 2) % 200);
    else nk_textedit_init_default(&te);
    te.single_line = (mode >> 1) & 1;
    te.mode = NK_TEXT_EDIT_MODE_INSERT;
    if (mode & 0x80) nk_str_init_fixed(&str, fixed_str, 8 + (mode >> 3) % 100);
    else nk_str_init_default(&str);

    while (fz_left(&f) && ops++ < 256) {
        uint8_t op = fz_u8(&f);
        int a = fz_u8(&f), b = fz_u8(&f);
        int n = 1 + b % 24;   /* the nk_str insert/append APIs assert len != 0 */
        const char *chunk = (const char *)f.d + f.p;
        if ((size_t)n > f.n - f.p) n = (int)(f.n - f.p);
        if (n == 0) break;
        switch (op % 23) {
        case 0: nk_textedit_text(&te, chunk, n); f.p += n; break;
        case 1: nk_textedit_paste(&te, chunk, n); f.p += n; break;
        case 2: { /* contract: where + len <= rune count (nk_str_delete_runes asserts it) */
                  int w = a % (nk_str_len(&te.string) + 1), l = b % 16;
                  if (l > nk_str_len(&te.string) - w) l = nk_str_len(&te.string) - w;
                  nk_textedit_delete(&te, w, l); break; }
        case 3: nk_textedit_delete_selection(&te); break;
        case 4: nk_textedit_select_all(&te); break;
        case 5: nk_textedit_cut(&te); break;
        case 6: nk_textedit_undo(&te); break;
        case 7: nk_textedit_redo(&te); break;
        case 8: te.cursor = a % (nk_str_len(&te.string) + 1); te.select_start = te.cursor;
                te.select_end = b % (nk_str_len(&te.string) + 1); break;
        case 9: nk_str_append_text_char(&str, chunk, n); f.p += n; break;
        case 10: nk_str_append_text_utf8(&str, chunk, n); f.p += n; break;
        case 11: nk_str_insert_at_char(&str, a % (nk_str_len_char(&str) + 1), chunk, n); f.p += n; break;
        case 12: nk_str_insert_at_rune(&str, a % (nk_str_len(&str) + 1), chunk, n); f.p += n; break;
        case 13: nk_str_insert_text_utf8(&str, a % (nk_str_len(&str) + 1), chunk, n); f.p += n; break;
        case 14: { nk_rune runes[6]; int i, k = n / 4; for (i = 0; i < k && i < 6; ++i) runes[i] = fz_u32(&f);
                   nk_str_insert_text_runes(&str, a % (nk_str_len(&str) + 1), runes, i); break; }
        case 15: nk_str_remove_chars(&str, b % 16); break;
        case 16: nk_str_remove_runes(&str, b % 16); break;
        case 17: nk_str_delete_chars(&str, a % (nk_str_len_char(&str) + 1), b % 16); break;
        case 18: { /* contract: pos + len <= rune count (asserted) */
                   int pos = a % (nk_str_len(&str) + 1), l = b % 16;
                   if (l > nk_str_len(&str) - pos) l = nk_str_len(&str) - pos;
                   nk_str_delete_runes(&str, pos, l); break; }
        case 19: { nk_rune u; int l; (void)nk_str_at_rune(&str, a, &u, &l); (void)nk_str_rune_at(&str, b); break; }
        case 20: { nk_rune u; int l; (void)nk_str_at_const(&str, a, &u, &l); (void)nk_str_at_char(&str, b); break; }
        case 21: te.mode = (unsigned char)(a % 3); break;
        default: { /* move text between the two buffers */
                   int l = nk_str_len_char(&str);
                   if (l > 0) nk_textedit_text(&te, nk_str_get_const(&str), l > 64 ? 64 : l);
                   break; }
        }
    }
    nk_textedit_free(&te);
    nk_str_free(&str);
    return 0;
}
