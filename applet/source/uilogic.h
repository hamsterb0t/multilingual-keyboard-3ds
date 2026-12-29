/* Pure UI decisions used by main.c (no libctru / citro2d), unit-tested on the host in tests/host_cur/. */
#ifndef UKBD_UILOGIC_H
#define UKBD_UILOGIC_H

/* Text cursor, as DecorCursor / DecorCursor_blink of the stock layouts: 1 x 20 px, its right edge at the insertion point and
 * 1 px above the line box; shown for 30 of 62 frames. Not shown while the caller's grey hint text stands in the empty line
 * (eight native stock captures over more than one blink). */
#define UI_CURSOR_W 1.0f
#define UI_CURSOR_H 20.0f
#define UI_CURSOR_DY (-1.0f)
static inline int ui_cursor_shown(unsigned frame, int hint_shown) { return !hint_shown && frame % 62 < 30; }

/* Draw this frame?  For half a second after the last input always, later only when the cursor appears or disappears. */
#define UI_DRAW_AFTER 30
static inline int ui_must_draw(unsigned tick, unsigned last_input) {
    return tick - last_input < UI_DRAW_AFTER || tick % 62 == 0 || tick % 62 == 30;
}

/* where the candidate strip gets its list from */
enum {
    UI_CANDS_NONE,     /* nothing to show */
    UI_CANDS_LIVE,     /* ime_candidates() on the engine itself (nothing pending, the call changes nothing) */
    UI_CANDS_PREVIEW   /* ime_candidates() on a copy: a multi-tap (ケータイ) is pending and the call would end it */
};
/* pred_on: dictionary tab on; reading_len / romaji_len / tap_key: the ime_ctx fields of the same names.
 * A pending romaji consonant gets no list: ending it would turn e.g. "k" into a literal letter of the reading. */
static inline int ui_cands_source(int pred_on, int reading_len, int romaji_len, int tap_key) {
    if (!pred_on || reading_len <= 0 || romaji_len > 0) return UI_CANDS_NONE;
    return tap_key ? UI_CANDS_PREVIEW : UI_CANDS_LIVE;
}

/* Boxed text area (the caller's "fixed width" option: folder names, the user name, ...): one box per character, TextArea_02 of
 * the stock layouts.  Box pitch by the number of boxes, up to 16 in a row, as the stock applet sets it; a box is 17 x 24 before
 * scaling. */
typedef struct { int n, rows; float pitch, s, x0, y0; } UiBoxes;   /* x0, y0 = top left corner of the first box on the screen */
static inline int ui_round(float v) { int i = (int)(v + 0.5f); return i > v + 0.5f ? i - 1 : i; }
static inline UiBoxes ui_boxes(int n) {
    static const unsigned char pitch[16] = {28, 28, 28, 28, 28, 28, 28, 28, 28, 28, 27, 26, 21, 20, 19, 18};
    UiBoxes b;
    b.n = n < 1 ? 1 : n > 32 ? 32 : n;
    b.rows = b.n > 16 ? 2 : 1;
    b.pitch = b.n < 16 ? pitch[b.n] : 17;
    b.s = b.pitch / 17.0f;
    b.x0 = 160.0f + ui_round(-0.5f * b.pitch * (b.n > 16 ? 16 : b.n));
    b.y0 = 30.0f - ui_round(12.0f * b.s * b.rows);
    return b;
}
static inline float ui_box_x(const UiBoxes *b, int i) { return b->x0 + b->pitch * (i % 16); }
static inline float ui_box_y(const UiBoxes *b, int i) { return b->y0 + 24.0f * b->s * (i / 16); }
/* left edge of the 2 px cursor: on the left edge of the next free box; at the right end of a reading, or of the last box */
static inline float ui_box_cursor(const UiBoxes *b, int at, float reading_w) {
    if (reading_w > 0) return ui_box_x(b, at >= b->n ? b->n - 1 : at) + ui_round(reading_w) - 2;
    return at >= b->n ? ui_box_x(b, b->n - 1) + b->pitch - 2 : ui_box_x(b, at);
}

/* SwkbdState.button_text[] / button_submits_text[] are indexed by SwkbdButton (0 = left, 1 = middle, 2 = right/confirm),
 * not 0..nbuttons-1: a 1-button dialog uses slot 2 and a 2-button dialog uses slots 0 and 2. */
static inline int ui_button_slot(int nbuttons, int b) {
    if (nbuttons <= 1) return 2;
    if (nbuttons == 2) return b == 0 ? 0 : 2;
    return b < 0 ? 0 : b > 2 ? 2 : b;
}

#endif
