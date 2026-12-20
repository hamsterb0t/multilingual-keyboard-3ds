/* BCWAV parser/decoder + DARC lister — see bcwav.h.
 *
 * CWAV layout as used here (little-endian, 3dbrew "BCWAV"; values marked (?) are not relied on):
 *   file header (0x40)  0x00 "CWAV"  0x04 u16 BOM FEFF  0x06 u16 header size  0x08 u32 version (?)
 *                       0x0C u32 file size  0x10 u16 block count  then block references, 12 bytes each from 0x14:
 *                       u16 type (0x7000 INFO, 0x7001 DATA), u16 pad, u32 offset (from file start), u32 size
 *   INFO block          0x00 "INFO"  0x04 u32 size  0x08 u8 encoding (0 PCM8, 1 PCM16, 2 DSP ADPCM, 3 IMA ADPCM)
 *                       0x09 u8 loop  0x0C u32 sample rate  0x10 u32 loop start  0x14 u32 loop end (= frame count)
 *                       0x18 u32 reserved  0x1C u32 channel count, then per channel a reference
 *                       (u16 type 0x7100, u16 pad, u32 offset) whose offset is relative to INFO+0x1C
 *   channel info        0x00 reference to the samples (type 0x1F00 (?)), offset relative to DATA+8
 *                       0x08 reference to the ADPCM info (type 0x0300 DSP / 0x0301 IMA (?)), offset relative to the
 *                       channel info itself, 0xFFFFFFFF = none
 *   DSP ADPCM info      0x00 s16 coef[16]  0x20 u16 pred/scale  0x22 s16 yn1  0x24 s16 yn2  (then the loop context)
 *   IMA ADPCM info      0x00 s16 predictor  0x02 u8 step index  (then the loop context)
 *   DATA block          0x00 "DATA"  0x04 u32 size  0x08 samples
 * The inner reference type ids marked (?) are not checked, only the offsets (bounds-checked).
 *
 * IMA ADPCM: standard IMA step/index tables, low nibble first, the precise shift-and-add difference. That this is
 * exactly what the 3DS DSP/SDK uses for CWAV is believed (it matches common decoders) but NOT verified against
 * hardware output. DSP ADPCM: the GameCube/Wii/3DS scheme (8-byte frames of 14 samples, header byte = predictor
 * index << 4 | log2 scale, high nibble first, 11-bit fixed-point coefficients). */
#include "bcwav.h"
#include <string.h>

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

/* [off, off+len) inside [0, size) without overflow */
static int in_range(size_t size, uint64_t off, uint64_t len) { return off <= size && len <= size - off; }

static int16_t clamp16(int64_t v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : (int16_t)v; }

/* ---------------- IMA ADPCM ---------------- */
static const int16_t ima_step[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
    5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
    27086, 29794, 32767};
static const int8_t ima_index_adj[8] = {-1, -1, -1, -1, 2, 4, 6, 8};

size_t bcwav_decode_ima(const uint8_t *in, size_t in_size, int16_t pred, uint8_t index, int16_t *out, size_t n) {
    if (!in || !out) return 0;
    int p = pred, idx = index > 88 ? 88 : index;
    size_t k = 0;
    for (; k < n && k / 2 < in_size; k++) {
        unsigned nib = (k & 1) ? in[k / 2] >> 4 : in[k / 2] & 0xF;
        int step = ima_step[idx];
        int diff = step >> 3;
        if (nib & 1) diff += step >> 2;
        if (nib & 2) diff += step >> 1;
        if (nib & 4) diff += step;
        p = (nib & 8) ? p - diff : p + diff;
        if (p > 32767) p = 32767;
        if (p < -32768) p = -32768;
        idx += ima_index_adj[nib & 7];
        if (idx < 0) idx = 0;
        if (idx > 88) idx = 88;
        out[k] = (int16_t)p;
    }
    return k;
}

/* ---------------- DSP ADPCM ---------------- */
size_t bcwav_decode_dsp(const uint8_t *in, size_t in_size, const int16_t coef[16], int16_t yn1, int16_t yn2,
                        int16_t *out, size_t n) {
    if (!in || !coef || !out) return 0;
    int64_t h1 = yn1, h2 = yn2;
    size_t k = 0;
    for (size_t f = 0; k < n && f + 1 < in_size; f += 8) {   /* a frame needs its header byte + at least one data byte */
        unsigned ps = in[f];
        int64_t c1 = coef[((ps >> 4) & 7) * 2], c2 = coef[((ps >> 4) & 7) * 2 + 1];   /* index 8..15 masked: stay in bounds */
        int64_t scale = (int64_t)1 << (ps & 0xF);
        for (int s = 0; s < 14 && k < n; s++) {
            size_t b = f + 1 + s / 2;
            if (b >= in_size) return k;
            int nib = (s & 1) ? in[b] & 0xF : in[b] >> 4;
            if (nib >= 8) nib -= 16;
            int64_t v = (nib * scale * 2048 + 1024 + c1 * h1 + c2 * h2);
            v = v >= 0 ? v >> 11 : -((-v + 2047) >> 11);   /* arithmetic shift right (floor), without relying on >> of negatives */
            int16_t smp = clamp16(v);
            h2 = h1;
            h1 = smp;
            out[k++] = smp;
        }
    }
    return k;
}

/* ---------------- CWAV ---------------- */
static uint64_t bytes_needed(uint8_t enc, uint64_t frames) {
    switch (enc) {
    case BCWAV_PCM8: return frames;
    case BCWAV_PCM16: return frames * 2;
    case BCWAV_IMA_ADPCM: return (frames + 1) / 2;
    case BCWAV_DSP_ADPCM: return (frames + 13) / 14 * 8;
    }
    return UINT64_MAX;
}

int bcwav_parse(const uint8_t *buf, size_t size, BcwavInfo *o) {
    if (!buf || !o) return BCWAV_E_ARG;
    memset(o, 0, sizeof *o);
    if (size < 0x14) return BCWAV_E_SHORT;
    if (memcmp(buf, "CWAV", 4) || rd16(buf + 4) != 0xFEFF) return BCWAV_E_MAGIC;
    uint32_t hsize = rd16(buf + 6), fsize = rd32(buf + 0xC), nblk = rd16(buf + 0x10);
    if (fsize > size) return BCWAV_E_RANGE;   /* trailing bytes after the file (archive padding) are fine */
    size = fsize;
    if (hsize > size || 0x14 + (uint64_t)nblk * 12 > hsize) return BCWAV_E_SHORT;

    uint64_t info_off = 0, info_sz = 0, data_off = 0, data_sz = 0;
    int have_info = 0, have_data = 0;
    for (uint32_t i = 0; i < nblk; i++) {
        const uint8_t *r = buf + 0x14 + i * 12;
        uint16_t type = rd16(r);
        if (type == 0x7000 && !have_info) { info_off = rd32(r + 4); info_sz = rd32(r + 8); have_info = 1; }
        if (type == 0x7001 && !have_data) { data_off = rd32(r + 4); data_sz = rd32(r + 8); have_data = 1; }
    }
    if (!have_info || !have_data) return BCWAV_E_MAGIC;
    if (!in_range(size, info_off, info_sz) || !in_range(size, data_off, data_sz)) return BCWAV_E_RANGE;
    if (info_sz < 0x20 || data_sz < 8) return BCWAV_E_SHORT;
    const uint8_t *info = buf + info_off, *data = buf + data_off;
    if (memcmp(info, "INFO", 4) || memcmp(data, "DATA", 4)) return BCWAV_E_MAGIC;
    /* the block's own size field must agree with (fit in) the reference */
    if (rd32(info + 4) < 0x20 || rd32(info + 4) > info_sz || rd32(data + 4) < 8 || rd32(data + 4) > data_sz) return BCWAV_E_RANGE;
    info_sz = rd32(info + 4);
    data_sz = rd32(data + 4);

    o->encoding = info[8];
    o->looped = info[9];
    o->rate = rd32(info + 0xC);
    o->loop_start = rd32(info + 0x10);
    o->frames = rd32(info + 0x14);
    o->channels = rd32(info + 0x1C);
    if (o->encoding > BCWAV_IMA_ADPCM) return BCWAV_E_ENC;
    if (o->channels < 1 || o->channels > BCWAV_MAX_CHANNELS || o->frames < 1 || o->frames > BCWAV_MAX_FRAMES ||
        o->rate < BCWAV_MIN_RATE || o->rate > BCWAV_MAX_RATE)
        return BCWAV_E_LIMIT;
    if (0x20 + (uint64_t)o->channels * 8 > info_sz) return BCWAV_E_SHORT;

    /* channel 0 only */
    uint64_t ci = 0x1C + (uint64_t)rd32(info + 0x24);
    if (!in_range(info_sz, ci, 0x14)) return BCWAV_E_RANGE;
    const uint8_t *chn = info + ci;
    uint64_t soff = 8 + (uint64_t)rd32(chn + 4);
    if (!in_range(data_sz, soff, 0)) return BCWAV_E_RANGE;
    o->data = data + soff;
    o->data_size = (size_t)(data_sz - soff);
    if (bytes_needed(o->encoding, o->frames) > o->data_size) return BCWAV_E_DATA;

    if (o->encoding == BCWAV_DSP_ADPCM || o->encoding == BCWAV_IMA_ADPCM) {
        uint32_t aoff = rd32(chn + 0xC);
        if (aoff == 0xFFFFFFFFu) return BCWAV_E_RANGE;
        uint64_t ai = ci + aoff;
        const uint64_t need = o->encoding == BCWAV_DSP_ADPCM ? 0x26 : 4;
        if (!in_range(info_sz, ai, need)) return BCWAV_E_RANGE;
        const uint8_t *ad = info + ai;
        if (o->encoding == BCWAV_DSP_ADPCM) {
            for (int i = 0; i < 16; i++) o->dsp_coef[i] = (int16_t)rd16(ad + 2 * i);
            o->dsp_ps = rd16(ad + 0x20);
            o->dsp_yn1 = (int16_t)rd16(ad + 0x22);
            o->dsp_yn2 = (int16_t)rd16(ad + 0x24);
        } else {
            o->ima_pred = (int16_t)rd16(ad);
            o->ima_index = ad[2];
            if (o->ima_index > 88) return BCWAV_E_LIMIT;
        }
    }
    return BCWAV_OK;
}

long bcwav_decode(const BcwavInfo *in, int16_t *out, size_t max) {
    if (!in || !out || !in->data) return BCWAV_E_ARG;
    size_t n = in->frames < max ? in->frames : max;
    if (bytes_needed(in->encoding, in->frames) > in->data_size) return BCWAV_E_DATA;
    switch (in->encoding) {
    case BCWAV_PCM8:
        for (size_t i = 0; i < n; i++) out[i] = (int16_t)((int8_t)in->data[i] * 256);
        return (long)n;
    case BCWAV_PCM16:
        for (size_t i = 0; i < n; i++) out[i] = (int16_t)rd16(in->data + 2 * i);
        return (long)n;
    case BCWAV_IMA_ADPCM:
        return (long)bcwav_decode_ima(in->data, in->data_size, in->ima_pred, in->ima_index, out, n);
    case BCWAV_DSP_ADPCM:
        return (long)bcwav_decode_dsp(in->data, in->data_size, in->dsp_coef, in->dsp_yn1, in->dsp_yn2, out, n);
    }
    return BCWAV_E_ENC;
}

/* ---------------- DARC ---------------- */
int darc_next(const uint8_t *buf, size_t size, uint32_t *idx, char *name, size_t namecap,
              const uint8_t **data, size_t *data_size) {
    if (!buf || !idx || !name || !namecap || !data || !data_size) return BCWAV_E_ARG;
    if (size < 0x1C) return BCWAV_E_SHORT;
    if (memcmp(buf, "darc", 4) || rd16(buf + 4) != 0xFEFF) return BCWAV_E_MAGIC;
    uint64_t toff = rd32(buf + 0x10), tsz = rd32(buf + 0x14);
    if (!in_range(size, toff, tsz) || tsz < 12) return BCWAV_E_RANGE;
    const uint8_t *t = buf + toff;
    uint64_t n = rd32(t + 8);                  /* root entry: "size" = number of entries */
    if (n < 1 || n * 12 > tsz) return BCWAV_E_RANGE;
    const uint8_t *names = t + n * 12;
    uint64_t names_sz = tsz - n * 12;
    if (*idx == 0) *idx = 1;                   /* entry 0 = root */
    for (; *idx < n; (*idx)++) {
        const uint8_t *e = t + (uint64_t)*idx * 12;
        uint32_t nm = rd32(e);
        if (nm & 0x01000000) continue;         /* directory */
        uint64_t no = nm & 0xFFFFFF, doff = rd32(e + 4), dsz = rd32(e + 8);
        if (!in_range(size, doff, dsz)) return BCWAV_E_RANGE;
        size_t k = 0;
        for (;; k++) {
            if (!in_range(names_sz, no + 2 * (uint64_t)k, 2)) return BCWAV_E_RANGE;   /* unterminated name */
            uint16_t c = rd16(names + no + 2 * k);
            if (!c) break;
            if (k + 1 < namecap) name[k] = c < 0x80 ? (char)c : '?';
        }
        name[k + 1 < namecap ? k : namecap - 1] = 0;
        *data = buf + doff;
        *data_size = (size_t)dsz;
        (*idx)++;
        return 1;
    }
    return 0;
}
