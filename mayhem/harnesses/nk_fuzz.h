/* Shared Nuklear configuration for the mayhem/ fuzz harnesses (one config for every TU). */
#ifndef NK_FUZZ_H
#define NK_FUZZ_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <limits.h>
#include <time.h>
#include <assert.h>
#define NK_ASSERT(expr) assert(expr) /* nuklear.h's own default, needed by rawfb outside NK_IMPLEMENTATION */
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_SOFTWARE_FONT
#include "../../nuklear.h"

/* Byte reader over the fuzz input; reads past the end return 0. */
struct fz { const uint8_t *d; size_t n, p; };
static inline uint8_t fz_u8(struct fz *f) { return f->p < f->n ? f->d[f->p++] : 0; }
static inline uint16_t fz_u16(struct fz *f) { uint16_t a = fz_u8(f); return (uint16_t)(a | (fz_u8(f) << 8)); }
static inline uint32_t fz_u32(struct fz *f) { uint32_t a = fz_u16(f); return a | ((uint32_t)fz_u16(f) << 16); }
static inline int fz_left(const struct fz *f) { return f->p < f->n; }
#endif
