#!/usr/bin/env bash
# mayhem/build.sh — build the Nuklear fuzz harnesses and the known-answer self-test.
# Nuklear is a single-header library (nuklear.h); the implementation TU mayhem/harnesses/nk_impl.c is
# compiled once with the sanitizer + debug flags and linked into every harness, so the library code
# itself is instrumented. Outputs go to /mayhem/mayhem/out (gitignored via mayhem/.gitignore).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
cd "$SRC"
OUT="$SRC/mayhem/out"
OBJ="$OUT/obj"
mkdir -p "$OBJ"
H="$SRC/mayhem/harnesses"
# -fno-sanitize=shift-base: Nuklear's byte-assembly idiom `(i[x] << 24)` on a promoted int (nk__in4 in the
# font decompressor, stb_truetype's ttULONG, rawfb's pixel packing) halts UBSan on about half of all VALID
# fonts (any Adler-32 / word with the top bit set), so the font targets could not get past their own seeds.
# Only that one check is relaxed; ASan, shift-exponent and the rest of UBSan stay on and halting.
CFLAGS_F="$SANITIZER_FLAGS -fno-sanitize=shift-base $DEBUG_FLAGS -O1"

# 1) the library, instrumented (fuzzer coverage + sanitizers)
$CC $CFLAGS_F -fsanitize=fuzzer-no-link -c "$H/nk_impl.c" -o "$OBJ/nk_impl.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OBJ/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OBJ/standalone_main.o"

# 2) each harness twice: libFuzzer binary + standalone reproducer
for t in fuzz_font_ttf fuzz_font_compressed fuzz_edit fuzz_gui fuzz_rawfb fuzz_textedit_api fuzz_strutil; do
  $CC $CFLAGS_F -fsanitize=fuzzer-no-link -c "$H/$t.c" -o "$OBJ/$t.o"
  $CC $CFLAGS_F $LIB_FUZZING_ENGINE "$OBJ/$t.o" "$OBJ/nk_impl.o" "$OBJ/lsan_off.o" -lm -o "$OUT/$t"
  $CC $CFLAGS_F "$OBJ/$t.o" "$OBJ/nk_impl.o" "$OBJ/lsan_off.o" "$OBJ/standalone_main.o" -lm -o "$OUT/$t-standalone"
done

# 3) the self-test, normal flags (no sanitizers) — mayhem/test.sh only runs it
$CC -O2 $COVERAGE_FLAGS "$SRC/mayhem/selftest.c" -lm -o "$OUT/nk_selftest"
