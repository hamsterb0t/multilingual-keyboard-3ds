/* BCWAV (CTR "CWAV") parser + decoder and a bounds-checked DARC entry lister.
 *
 * Pure C (stdint only, no libctru) so it can be unit-tested on the host (tests/host_snd).
 * Independent implementation written from the public descriptions of the formats (3dbrew "BCWAV", "DARC");
 * no Nintendo code or data is included. Every offset read from the input is checked against the buffer
 * size before use: malformed input is rejected, never read out of bounds. */
#pragma once
#include <stddef.h>
#include <stdint.h>

enum { BCWAV_PCM8 = 0, BCWAV_PCM16 = 1, BCWAV_DSP_ADPCM = 2, BCWAV_IMA_ADPCM = 3 };

/* error codes (negative) */
enum {
    BCWAV_OK = 0,
    BCWAV_E_ARG = -1,        /* NULL pointer */
    BCWAV_E_SHORT = -2,      /* buffer too small for a header / block / channel record */
    BCWAV_E_MAGIC = -3,      /* not "CWAV" / "INFO" / "DATA", or big-endian BOM */
    BCWAV_E_RANGE = -4,      /* an offset or size points outside the file / block */
    BCWAV_E_ENC = -5,        /* unknown encoding */
    BCWAV_E_LIMIT = -6,      /* sample count / rate / channel count outside the accepted limits */
    BCWAV_E_DATA = -7,       /* sample data shorter than the frame count needs */
};

/* accepted limits: plenty for UI sound effects, small enough that a corrupt header can't ask for a huge buffer */
#define BCWAV_MAX_CHANNELS 8
#define BCWAV_MAX_FRAMES (1u << 22)      /* ~ 2 minutes at 32 kHz */
#define BCWAV_MIN_RATE 1000u
#define BCWAV_MAX_RATE 192000u

typedef struct {
    uint8_t encoding;        /* BCWAV_* */
    uint8_t looped;
    uint32_t rate;           /* Hz */
    uint32_t loop_start, frames; /* frames = loop end = number of sample frames */
    uint32_t channels;
    /* channel 0 (the only one decoded) */
    const uint8_t *data;     /* first byte of its samples */
    size_t data_size;        /* bytes available from data to the end of the DATA block */
    int16_t dsp_coef[16];    /* DSP ADPCM: 8 coefficient pairs */
    uint16_t dsp_ps;         /* DSP ADPCM: initial predictor/scale (informational) */
    int16_t dsp_yn1, dsp_yn2;/* DSP ADPCM: initial history */
    int16_t ima_pred;        /* IMA ADPCM: initial predictor */
    uint8_t ima_index;       /* IMA ADPCM: initial step index (0..88) */
} BcwavInfo;

/* Parse a whole CWAV file held in buf[0..size). On success fills *out (pointers into buf) and returns BCWAV_OK. */
int bcwav_parse(const uint8_t *buf, size_t size, BcwavInfo *out);

/* Decode channel 0 to signed 16-bit PCM. Writes min(info->frames, max) samples to out and returns that count,
 * or a negative BCWAV_E_* code. */
long bcwav_decode(const BcwavInfo *info, int16_t *out, size_t max);

/* Individual decoders (exposed for tests). Each reads at most `in_size` bytes and writes at most `n` samples;
 * the return value is the number of samples written. */
size_t bcwav_decode_ima(const uint8_t *in, size_t in_size, int16_t pred, uint8_t index, int16_t *out, size_t n);
size_t bcwav_decode_dsp(const uint8_t *in, size_t in_size, const int16_t coef[16], int16_t yn1, int16_t yn2,
                        int16_t *out, size_t n);

/* ---- DARC (NintendoWare archive, as in the stock swkbd RomFS after LZ11) ----
 * Iterate entries: call with *idx = 0 first. Returns 1 and fills name/data/size for the next file entry
 * (directories are skipped), 0 when there are no more entries, a negative BCWAV_E_* code if the archive is
 * malformed. Names are converted from UTF-16 to ASCII (non-ASCII units become '?'), truncated to namecap-1. */
int darc_next(const uint8_t *buf, size_t size, uint32_t *idx, char *name, size_t namecap,
              const uint8_t **data, size_t *data_size);
