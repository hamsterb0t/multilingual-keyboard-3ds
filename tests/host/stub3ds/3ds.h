/* Host-test stand-in for libctru's <3ds.h>: only the types applet/source/lyt.c uses. Declarations written for the
 * host tests (no libctru code); see stub3ds.c for the no-op definitions. Not used by the console build. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
#include <stdlib.h>
static inline void *linearAlloc(size_t n) { (void)n; return NULL; }   /* no second heap on a PC: lyt.c then uses malloc */
static inline void linearFree(void *p) { (void)p; }
static inline u32 linearGetSize(void *p) { (void)p; return 0; }
