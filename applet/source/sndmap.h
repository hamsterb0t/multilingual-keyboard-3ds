/* Which stock sound belongs to which keyboard action (plain C: also checked by tests/host/test_stock.c).
 *
 * Names, volumes and pitches are the ones the stock keyboard uses. They were read from its own sound table
 * (SE_CTR_SWKBD_KEY, _KEY_RELEASE, _BACKSPACE, _ENTER, _CONVERSION, _CURSOR, _ERROR, _TOGGLE_ON / _OFF, _BUTTON, _CANCEL,
 * SE_CTR_COMMON_TOUCH) and from the sound numbers its key / button constructors are given; see docs/PLAN.md record 23.
 * A name is the file name up to the first '.', compared without case; the first of a comma list that loads is used.
 * config.ini `sound_<action>=name[,name...]` replaces the names only (empty = silent). */
#pragma once

typedef enum {
    SND_KEY,         /* a character key, Space, ゛゜小, ⇨: at touch-down */
    SND_KEY_RELEASE, /* ... and when that key is let go */
    SND_BACKSPACE,
    SND_ENTER,       /* ↵ */
    SND_CONVERT,     /* Space while it converts */
    SND_CANDIDATE,   /* choosing a conversion candidate (the stock one uses its Enter sound) */
    SND_TOUCH,       /* touch-down on a key that switches something (Shift, Caps, tabs, language) */
    SND_TAB,         /* ... and when it is let go: another board, page or language */
    SND_TOGGLE_ON,   /* ... switched on */
    SND_TOGGLE_OFF,  /* ... switched off */
    SND_CURSOR,      /* D-pad cursor move (stock table entry; where the stock keyboard plays it is not known) */
    SND_OK,          /* bottom button that submits */
    SND_CANCEL,      /* bottom button that does not submit */
    SND_ERROR,       /* submit refused (validation message) */
    SND_COUNT
} SndAction;

typedef struct { const char *action, *names; float vol, pitch; } SndDef;
static const SndDef SND_DEF[SND_COUNT] = {
    [SND_KEY] = {"key", "key_input", 0.866f, 1.0f},
    [SND_KEY_RELEASE] = {"key_release", "key_input_release", 0.378f, 1.0f},
    [SND_BACKSPACE] = {"backspace", "key_backspace", 0.724f, 1.0f},
    [SND_ENTER] = {"enter", "key_enter", 0.441f, 1.0f},
    [SND_CONVERT] = {"convert", "key_conversion", 0.756f, 1.0f},
    [SND_CANDIDATE] = {"candidate", "key_enter", 0.441f, 1.0f},
    [SND_TOUCH] = {"touch", "touch", 0.236f, 1.0f},
    [SND_TAB] = {"tab", "toggle_release", 0.504f, 1.0f},
    [SND_TOGGLE_ON] = {"toggle_on", "key_on", 0.567f, 1.0f},
    [SND_TOGGLE_OFF] = {"toggle_off", "key_off", 0.205f, 1.0f},
    [SND_CURSOR] = {"cursor", "key_cursor", 0.378f, 1.0f},
    [SND_OK] = {"ok", "key_enter", 0.441f, 1.0f},
    [SND_CANCEL] = {"cancel", "toggle_release", 0.567f, 0.86f},
    [SND_ERROR] = {"error", "key_error", 0.331f, 1.0f},
};

/* what a touched key sounds like: *press at touch-down, *release when the finger goes up (SND_COUNT = nothing) */
static inline void snd_touch_pair(SndAction a, SndAction *press, SndAction *release) {
    *press = a;
    *release = SND_COUNT;
    if (a == SND_KEY) *release = SND_KEY_RELEASE;
    if (a == SND_TAB || a == SND_TOGGLE_ON || a == SND_TOGGLE_OFF) { *press = SND_TOUCH; *release = a; }
}
