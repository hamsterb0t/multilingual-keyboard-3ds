/* Host tests for settings/source/savefile.h: a save that fails half way must leave the old file as it was */
#include <string.h>
#include <stdio.h>
static int cut;   /* 1 = SD full after 3 bytes */
static size_t cut_fwrite(const void *p, size_t s, size_t n, FILE *f) { return fwrite(p, s, cut && n > 3 ? 3 : n, f); }
#define fwrite cut_fwrite
#include "savefile.h"
#undef fwrite

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
#define P "savefile_test.ini"
static bool is(const char *path, const char *want) {
    char b[64] = "";
    FILE *f = fopen(path, "rb");
    if (!f) return !want;
    size_t n = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    return want && n == strlen(want) && !memcmp(b, want, n);
}

int main(void) {
    remove(P); remove(P ".tmp");
    CHECK(save_file(P, "old settings", 12) && is(P, "old settings"));
    cut = 1;
    CHECK(!save_file(P, "new settings", 12) && is(P, "old settings") && is(P ".tmp", NULL));
    cut = 0;
    CHECK(save_file(P, "new", 3) && is(P, "new") && is(P ".tmp", NULL));
    rename(P, P ".tmp");                /* stopped between remove and rename */
    save_recover(P);
    CHECK(is(P, "new") && is(P ".tmp", NULL));
    FILE *f = fopen(P ".tmp", "wb");    /* stale half file beside a good one: the good one stays */
    if (f) { fputs("ha", f); fclose(f); }
    save_recover(P);
    CHECK(is(P, "new"));
    CHECK(save_file(P, "x", 1) && is(P, "x") && is(P ".tmp", NULL));
    remove(P);
    printf("test_savefile: %d/%d passed\n", total - fails, total);
    return fails != 0;
}
