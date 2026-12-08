/* String helpers: nk_strtoi/strtof/strtod, nk_strfilter, nk_strmatch_fuzzy_*, nk_stricmp(n),
 * nk_utf_decode/encode/len/at, nk_rgb(a)_hex, nk_murmur_hash. Input = text 0x00 pattern. */
#include "nk_fuzz.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    char *buf, *text, *pat, *end;
    const char *sep;
    int score, tlen, i, glyph_len;
    nk_rune u;
    buf = (char *)malloc(size + 2);
    memcpy(buf, data, size);
    buf[size] = 0; buf[size + 1] = 0;
    text = buf;
    sep = (const char *)memchr(buf, 0, size);
    pat = sep ? (char *)sep + 1 : buf + size + 1;
    tlen = (int)strlen(text);

    (void)nk_strtoi(text, &end);
    (void)nk_strtof(text, &end);
    (void)nk_strtod(text, &end);
    (void)nk_strfilter(text, pat);
    (void)nk_strmatch_fuzzy_string(text, pat, &score);
    (void)nk_strmatch_fuzzy_text(text, tlen, pat, &score);
    (void)nk_stricmp(text, pat);
    (void)nk_stricmpn(text, pat, (int)(size & 31));
    (void)nk_strlen(pat);
    (void)nk_murmur_hash(data, (int)size, 0x9747b28c);
    if (tlen >= 6) { (void)nk_rgb_hex(text); }
    if (tlen >= 8) { (void)nk_rgba_hex(text); }

    /* UTF-8 over the raw (not NUL-bounded) bytes */
    (void)nk_utf_len((const char *)data, (int)size);
    for (i = 0; i < 8; ++i) (void)nk_utf_at((const char *)data, (int)size, i * 3, &u, &glyph_len);
    {
        int p = 0;
        while (p < (int)size) {
            char out[NK_UTF_SIZE];
            int l = nk_utf_decode((const char *)data + p, &u, (int)size - p);
            if (l <= 0) break;
            (void)nk_utf_encode(u, out, NK_UTF_SIZE);
            p += l;
        }
    }
    free(buf);
    return 0;
}
