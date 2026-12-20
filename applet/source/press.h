/* Pressed look of a key (used by main.c and by the host test with the console's own files). */
#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "lyt.h"

static int find_ci(const Layout *L, const char *name) {
    for (int i = 0; i < L->npanes; i++)
        if (!strcasecmp(L->panes[i].name, name)) return i;
    return -1;
}

/* The label of the pressed key (gn = its pane, N_Key_01): the animations name one label (T_key_00) for all the plain keys, also
 * for those whose picture has another representative (P_key_01 has no T_key_01), so without this the pressed key keeps its dark
 * label. Labels placed elsewhere than T_key_00 in their key have their own entry; T_key_00 would move them.
 * The whole name counts, not only its end: N_romanKey_01 (the globe) used to colour T_key_01, the "2" key. */
static void anim_label(Layout *L, const LAnim *A, char (*names)[21], int n, const char *gn) {
    char own[24];
    snprintf(own, sizeof own, "T_%s", gn + 2);
    int t = find_ci(L, own), t0 = find_ci(L, "T_key_00");
    if (t < 0 || t0 < 0 || L->panes[t].tx != L->base_panes[t0].tx || L->panes[t].ty != L->base_panes[t0].ty) return;
    for (int i = 0; i < n; i++) if (!strcasecmp(names[i], own)) return;
    lyt_anim_as(L, A, t, -1, "T_key_00", L->panes[t].name);
}

/* Pressed look (K11): the stock n0s1 ("normal -> selected", 2 frames, a step) names one representative key per key shape;
 * apply it to the pressed key through the representative with the same picture size and texture. Before this only the
 * representative keys themselves (e.g. 천지인 ㅣ, ㄱㅋ) showed the orange pressed state. */
static void anim_pressed(Layout *L, const LAnim *A, int pane) {
    const char *gn = L->panes[pane].name, *us = strrchr(gn, '_');
    if (!us) { lyt_anim(L, A, pane, -1); return; }
    static char names[160][21];
    int n = lanim_list(A, names, 160);
    for (int i = 0; i < n; i++) {   /* the key itself is named in the animation */
        size_t l = strlen(names[i]), ul = strlen(us);
        int q = l > ul && !strcasecmp(names[i] + l - ul, us) ? find_ci(L, names[i]) : -1;
        while (q >= 0 && q != pane) q = L->panes[q].parent;   /* only a pane inside the pressed key counts */
        if (q == pane) { anim_label(L, A, names, n, gn); lyt_anim(L, A, pane, -1); return; }
    }
    char own[24];
    snprintf(own, sizeof own, "P_%s", gn + 2);
    int op = find_ci(L, own);
    if (op < 0) { lyt_anim(L, A, pane, -1); return; }
    const LPane *O = &L->panes[op];
    for (int i = 0; i < n; i++) {
        if (strncasecmp(names[i], "P_key_", 6)) continue;
        int rp = find_ci(L, names[i]);
        if (rp < 0 || rp == op) continue;
        const LPane *R = &L->panes[rp];
        if (R->w != O->w || R->h != O->h || R->mat < 0 || O->mat < 0 || L->mats[R->mat].tex != L->mats[O->mat].tex) continue;
        anim_label(L, A, names, n, gn);
        lyt_anim_as(L, A, pane, -1, strrchr(names[i], '_'), us);
        return;
    }
    lyt_anim(L, A, pane, -1);
}
