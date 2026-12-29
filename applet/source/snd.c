/* Key sound effects — see snd.h, and sndmap.h for which sound goes with which action.
 *
 * The stock keyboard keeps its sound effects as BCWAV files in a DARC archive (swkbd_bcwav_LZ.bin, LZ11) in its own
 * RomFS, which our CXI keeps intact; they are read from there at run time, never shipped. Every sound that an action uses
 * is decoded once to mono PCM16 (channel 0) into linear memory (bcwav.c) and played as a one-shot csnd channel.
 * Every failure (no archive, no csnd, bad file, low memory) leaves the keyboard silent. */
#ifndef UKBD_NO_SOUND
#include "snd.h"
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "bcwav.h"
#include "lyt.h"

static void (*snd_log)(const char *fmt, ...);
#define LOG(...) do { if (snd_log) snd_log(__VA_ARGS__); } while (0)

#ifndef SND_ARCHIVE
#define SND_ARCHIVE "romfs:/swkbd_bcwav_LZ.bin"
#endif
#ifndef SND_MAX_BYTES
#define SND_MAX_BYTES (192 * 1024)       /* all decoded samples together */
#endif
#ifndef SND_LINEAR_RESERVE
#define SND_LINEAR_RESERVE (512 * 1024)  /* never take linear memory below this (keytop textures, font atlas) */
#endif
#ifndef SND_EXIT_WAIT_MS
#define SND_EXIT_WAIT_MS 250             /* at close: let the OK/cancel sound finish (stock close animation is ~16 frames) */
#endif
#define SND_VOICES 4                     /* csnd channels, round robin, so quick presses overlap */
#define SND_MAX_LOADED 16

static char snd_map[SND_COUNT][64];      /* config.ini names; snd_custom says which are set */
static bool snd_custom[SND_COUNT];
static bool snd_enabled = true;

typedef struct { char stem[32]; s16 *pcm; u32 n, rate; } Sound;
static Sound sounds[SND_MAX_LOADED];
static int nsounds;
static s8 act_sound[SND_COUNT];          /* index into sounds, -1 = silent */
static bool csnd_ok;
static u8 voice_chn[SND_VOICES];         /* csnd channel of each voice */
static u64 voice_end[SND_VOICES];        /* osGetTime() when its sound is over */
static int nvoices, next_voice;

void snd_config(const char *key, const char *value) {
    if (!key || !value) return;
    if (!strcmp(key, "sound")) { snd_enabled = strcmp(value, "0") && strcasecmp(value, "off"); return; }
    if (strncmp(key, "sound_", 6)) return;
    for (int a = 0; a < SND_COUNT; a++)
        if (!strcasecmp(key + 6, SND_DEF[a].action)) { snprintf(snd_map[a], sizeof snd_map[a], "%s", value); snd_custom[a] = true; }
}

/* "dir/key_input.bcwav" -> "key_input" */
static void stem_of(const char *name, char *out, size_t cap) {
    const char *b = strrchr(name, '/');
    b = b ? b + 1 : name;
    size_t k = 0;
    while (b[k] && b[k] != '.' && k + 1 < cap) { out[k] = b[k]; k++; }
    out[k] = 0;
}

static bool archive_has(const LArc *a, const char *stem) {
    uint32_t idx = 0;
    char name[64], st[32];
    const uint8_t *d;
    size_t ds;
    while (darc_next(a->buf, a->size, &idx, name, sizeof name, &d, &ds) == 1) {
        stem_of(name, st, sizeof st);
        if (!strcasecmp(st, stem)) return true;
    }
    return false;
}

static int load_sound(const LArc *a, const char *stem, u32 *budget) {
    for (int i = 0; i < nsounds; i++)
        if (!strcasecmp(sounds[i].stem, stem)) return i;
    if (nsounds >= SND_MAX_LOADED) return -1;
    uint32_t idx = 0;
    char name[64], st[32];
    const uint8_t *d;
    size_t ds;
    while (darc_next(a->buf, a->size, &idx, name, sizeof name, &d, &ds) == 1) {
        stem_of(name, st, sizeof st);
        if (strcasecmp(st, stem)) continue;
        BcwavInfo wi;
        int rc = bcwav_parse(d, ds, &wi);
        if (rc) { LOG("snd: %s: bad bcwav (%d)", name, rc); return -1; }
        u32 bytes = wi.frames * 2;
        if (bytes > *budget) { LOG("snd: %s: over budget (%lu)", name, (unsigned long)bytes); return -1; }
        if (linearSpaceFree() < bytes + SND_LINEAR_RESERVE) { LOG("snd: %s: low linear memory", name); return -1; }
        s16 *pcm = linearAlloc(bytes);
        if (!pcm) return -1;
        long n = bcwav_decode(&wi, pcm, wi.frames);
        if (n <= 0) { linearFree(pcm); LOG("snd: %s: decode failed (%ld)", name, n); return -1; }
        GSPGPU_FlushDataCache(pcm, bytes);
        Sound *s = &sounds[nsounds];
        snprintf(s->stem, sizeof s->stem, "%s", st);
        s->pcm = pcm;
        s->n = (u32)n;
        s->rate = wi.rate;
        *budget -= bytes;
        LOG("snd: loaded %s enc=%d ch=%lu rate=%lu frames=%ld", name, wi.encoding, (unsigned long)wi.channels,
            (unsigned long)wi.rate, n);
        return nsounds++;
    }
    return -1;
}

void snd_init(void (*log)(const char *fmt, ...)) {
    snd_log = log;
    for (int a = 0; a < SND_COUNT; a++) act_sound[a] = -1;
    if (!snd_enabled) { LOG("snd: off (config)"); return; }
    LArc arc = {0};
    if (!larc_open(&arc, SND_ARCHIVE)) { LOG("snd: no %s", SND_ARCHIVE); larc_close(&arc); return; }
    {   /* list the entries (names decide the action map) */
        uint32_t idx = 0;
        char name[64];
        const uint8_t *d;
        size_t ds;
        int rc, n = 0;
        while ((rc = darc_next(arc.buf, arc.size, &idx, name, sizeof name, &d, &ds)) == 1) {
            BcwavInfo wi;
            int pr = bcwav_parse(d, ds, &wi);
            LOG("snd: entry %s size=%lu %s enc=%d rate=%lu frames=%lu", name, (unsigned long)ds, pr ? "invalid" : "ok",
                pr ? -1 : wi.encoding, pr ? 0ul : (unsigned long)wi.rate, pr ? 0ul : (unsigned long)wi.frames);
            n++;
        }
        if (rc < 0 || !n) { LOG("snd: archive unreadable (%d, %d entries)", rc, n); larc_close(&arc); return; }
    }
    Result nr = csndInit();   /* before decoding: nothing to decode for if there is no channel to play it on */
    if (R_FAILED(nr)) {
        LOG("snd: csndInit failed %08lx (silent)", (unsigned long)nr);
        larc_close(&arc);
        return;
    }
    csnd_ok = true;
    nvoices = 0;
    for (int ch = 0; ch < 32 && nvoices < SND_VOICES; ch++)
        if (csndChannels & BIT(ch)) { voice_end[nvoices] = 0; voice_chn[nvoices++] = (u8)ch; }
    u32 budget = SND_MAX_BYTES;
    for (int a = 0; a < SND_COUNT; a++) {
        char list[64], *save = NULL;
        snprintf(list, sizeof list, "%.63s", snd_custom[a] ? snd_map[a] : SND_DEF[a].names);
        for (char *t = strtok_r(list, ", ", &save); t; t = strtok_r(NULL, ", ", &save))   /* a name that fails to load falls through to the next */
            if (archive_has(&arc, t) && (act_sound[a] = (s8)load_sound(&arc, t, &budget)) >= 0) break;
        LOG("snd: %s -> %s", SND_DEF[a].action, act_sound[a] >= 0 ? sounds[act_sound[a]].stem : "-");
    }
    larc_close(&arc);
    if (!nsounds || !nvoices) { snd_exit(false); return; }
    LOG("snd: ready, %d sounds, %d csnd channels (mask %08lx), linear free %lu", nsounds, nvoices, (unsigned long)csndChannels,
        (unsigned long)linearSpaceFree());
}

void snd_play(SndAction a) {
    if (!csnd_ok || (unsigned)a >= SND_COUNT || act_sound[a] < 0) return;
    const Sound *s = &sounds[act_sound[a]];
    int v = next_voice;
    next_voice = (next_voice + 1) % nvoices;
    u32 rate = (u32)(s->rate * SND_DEF[a].pitch), timer = CSND_TIMER(rate);
    if (timer < 0x42) timer = 0x42;
    if (timer > 0xFFFF) timer = 0xFFFF;
    u32 pa = osConvertVirtToPhys(s->pcm), vol = (u32)(SND_DEF[a].vol * 0.70711f * 0x8000);   /* centre = -3 dB per side, as the stock keyboard sends it */
    /* what csndPlaySound does, without its endless wait for the csnd module's answer */
    CSND_SetChnRegs(SOUND_ENABLE | SOUND_ONE_SHOT | SOUND_LINEAR_INTERP | SOUND_FORMAT_16BIT | SOUND_CHANNEL(voice_chn[v]) | timer << 16,
                    pa, 0, s->n * 2, vol | vol << 16, vol | vol << 16);
    csndExecCmds(false);
    voice_end[v] = osGetTime() + (u64)s->n * 1000 / rate + 1;
    LOG("snd: play %s (%s) ch=%d", SND_DEF[a].action, s->stem, voice_chn[v]);
}

void snd_exit(bool wait) {
    if (csnd_ok) {
        u64 now = osGetTime(), end = now;
        for (int v = 0; wait && v < nvoices; v++)
            if (voice_end[v] > end) end = voice_end[v];
        if (end > now + SND_EXIT_WAIT_MS) end = now + SND_EXIT_WAIT_MS;
        while (osGetTime() < end) svcSleepThread(5000000LL);
        for (int v = 0; v < nvoices; v++) CSND_SetPlayState(voice_chn[v], 0);   /* the samples are about to be freed */
        csndExecCmds(false);
        svcSleepThread(5000000LL);
        csndExit();
        csnd_ok = false;
    }
    for (int i = 0; i < nsounds; i++) linearFree(sounds[i].pcm);
    nsounds = nvoices = next_voice = 0;
    for (int a = 0; a < SND_COUNT; a++) act_sound[a] = -1;
}
#endif
