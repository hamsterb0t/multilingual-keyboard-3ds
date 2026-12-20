/* settings/source/uitext.h: every language has every line, with the same %s as Korean; the language choice */
#include <stdio.h>
#include "uitext.h"
static int fails, total;
#define CHECK(c, ...) do { total++; if (!(c)) { fails++; printf("FAIL %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static int count(const char *s, const char *w) { int n = 0; while ((s = strstr(s, w))) { n++; s++; } return n; }
int main(void) {
    for (int l = 0; l < UL_N; l++) {
        CHECK(UL_ID[l] && UL_NAME[l] && ui_from_id(UL_ID[l]) == l && ui_from_system(l) == l, "language %d", l);
        for (int i = 0; i < S_N; i++) {
            const char *t = UI_TEXT[l][i], *k = UI_TEXT[UL_KO][i];
            CHECK(t && *t, "%s: line %d missing", UL_ID[l], i);
            if (!t || !k) continue;
            CHECK(count(t, "%") == count(t, "%s") && count(t, "%s") == count(k, "%s"), "%s: line %d: %%s differs", UL_ID[l], i);
            CHECK(strlen(t) < 140, "%s: line %d too long", UL_ID[l], i);   /* buffers of main.c */
        }
    }
    CHECK(strlen(UI_TEXT[UL_RU][S_AUTO]) + 16 < 96, "S_AUTO buffer");
    CHECK(ui_from_id("auto") == -1 && ui_from_id("") == -1 && ui_from_id("xx") == -1, "auto");
    CHECK(ui_from_system(-1) == UL_EN && ui_from_system(12) == UL_EN && ui_from_system(7) == UL_KO, "system");
    printf("test_uitext: %d/%d passed\n", total - fails, total);
    return fails != 0;
}
