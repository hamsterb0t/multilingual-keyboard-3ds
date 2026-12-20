/* Key sound effects, played with csnd from the stock keyboard's own RomFS (swkbd_bcwav_LZ.bin) read at run time.
 *
 * csnd:SND is the service the stock keyboard uses and the only sound service its exheader (which ours is made from)
 * grants: dsp::DSP / ndsp would be refused, would need a dumped dspfirm.cdc, and belongs to the app that called us.
 * Everything is optional: if the archive is missing, csndInit fails or memory runs out, every call below silently does
 * nothing. Build with -DUKBD_NO_SOUND to leave the feature out entirely. */
#pragma once
#include <stdbool.h>

#include "sndmap.h"

#ifndef UKBD_NO_SOUND
/* after romfsInit + the config file; log = optional debug sink (printf-like) */
void snd_init(void (*log)(const char *fmt, ...));
/* before the linear heap is released; wait = let sounds still playing finish (<= SND_EXIT_WAIT_MS) */
void snd_exit(bool wait);
void snd_play(SndAction a);
void snd_config(const char *key, const char *value);  /* config.ini: sound=0|1, sound_<action>=<name>[,<name>...] */
#else
static inline void snd_init(void (*log)(const char *fmt, ...)) { (void)log; }
static inline void snd_exit(bool wait) { (void)wait; }
static inline void snd_play(SndAction a) { (void)a; }
static inline void snd_config(const char *key, const char *value) { (void)key; (void)value; }
#endif
