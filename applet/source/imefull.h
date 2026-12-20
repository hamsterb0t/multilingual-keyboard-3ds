/* imefull.h - follow the engine's IME_FULL contract ("take the commit
 * buffer and call again").
 *
 * ime_key / ime_flush / ime_set_mode return IME_FULL when what they would
 * commit does not fit in the 32-unit commit buffer.  Two cases:
 *   - the buffer already held text: the call was rolled back as a whole;
 *   - the buffer was empty (a full JA/ZH reading plus the key or the pending
 *     romaji): what fits was committed and the rest, and the key, are still
 *     pending.
 * Either way the caller must take the commit buffer and repeat the same call,
 * or the key (or the end of the reading) is lost / stays in the preedit.
 * take() must empty the commit buffer (ime_take_commit with IME_COMMIT_MAX). */
#ifndef UKBD_IMEFULL_H
#define UKBD_IMEFULL_H
#include "ime.h"

#define IMEFULL_TRIES 4   /* one retry is always enough with the current buffer sizes */

static inline ime_result imefull_key(ime_ctx *c, uint32_t key, void (*take)(void)) {
    ime_result r = ime_key(c, key);
    for (int i = 0; r == IME_FULL && i < IMEFULL_TRIES; i++) { take(); r = ime_key(c, key); }
    return r;
}

/* Commits the whole preedit; what the last ime_flush committed is left in the
 * buffer for the caller's own take(). */
static inline ime_result imefull_flush(ime_ctx *c, void (*take)(void)) {
    ime_result r = ime_flush(c);
    for (int i = 0; r == IME_FULL && i < IMEFULL_TRIES; i++) { take(); r = ime_flush(c); }
    return r;
}

/* IME_FULL from ime_set_mode means the mode did NOT change. */
static inline ime_result imefull_set_mode(ime_ctx *c, ime_mode m, void (*take)(void)) {
    ime_result r = ime_set_mode(c, m);
    for (int i = 0; r == IME_FULL && i < IMEFULL_TRIES; i++) { take(); r = ime_set_mode(c, m); }
    return r;
}
#endif
