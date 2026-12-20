/* Bounds-checked readers for the archive / message formats the keyboard reads from the console's own RomFS
 * (LZ11, DARC, MSBT). Pure C with no libctru dependency, so tests/host can build and fuzz them on a PC.
 * Independent implementation from the file formats only; no Nintendo code or data. */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static inline uint16_t lf_rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static inline uint32_t lf_rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

/* [off, off + len) lies inside a buffer of `size` bytes (overflow-safe) */
static inline bool lf_in(uint32_t size, uint32_t off, uint32_t len) { return off <= size && len <= size - off; }

/* LZ11 ("0x11" header, 24-bit or extended 32-bit size). Returns a malloc'd buffer of *outsz bytes, or NULL when the
 * stream is not LZ11, is truncated, refers back before the start of the output, or decompresses to more than maxsz. */
uint8_t *lf_lz11(const uint8_t *src, uint32_t srcsz, uint32_t maxsz, uint32_t *outsz);
uint8_t *lf_lz11_to(const uint8_t *src, uint32_t srcsz, uint32_t maxsz, uint32_t *outsz, void *(*get)(size_t), void (*put)(void *));

/* File `name` (ASCII, compared against the UTF-16 entry names) in a DARC archive held in buf[0, size).
 * Returns a pointer into buf and its length, or NULL when missing or when any table / name / data offset is out of range. */
const uint8_t *lf_darc_get(const uint8_t *buf, uint32_t size, const char *name, uint32_t *outsz);

/* UTF-16 text of `label` in an MSBT held in buf[0, size): pointer into buf, *len = units before the NUL or the first
 * control tag (0x0E). NULL when missing or out of range, or when the file is not little-endian UTF-16 (BOM FF FE at
 * 0x08, encoding 1 at 0x0C). */
const uint16_t *lf_msbt_get(const uint8_t *buf, uint32_t size, const char *label, uint32_t *len);
