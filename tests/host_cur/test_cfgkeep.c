/* Host tests for settings/source/cfgkeep.h: saving the settings must keep the config.ini lines the app does not edit */
#include "cfgkeep.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static char out[4096];
static size_t keep(const char *ini, size_t cap) {
    FILE *f = fopen("cfgkeep.tmp", "wb");
    if (!f) return (size_t)-1;
    fwrite(ini, 1, strlen(ini), f);
    fclose(f);
    memset(out, '#', sizeof out);
    f = fopen("cfgkeep.tmp", "rb");
    size_t n = cfg_keep(f, out, cap);
    fclose(f);
    remove("cfgkeep.tmp");
    return n;
}
static bool kept(const char *ini, const char *want) {
    size_t n = keep(ini, sizeof out);
    return n == strlen(want) && !memcmp(out, want, n);
}

int main(void) {
    CHECK(kept("", ""));
    CHECK(kept(CFG_HEAD "\nlanguages=ko,ja\ndefault=ko\n", ""));                     /* only this app's lines */
    CHECK(kept(CFG_HEAD "\nlanguages=ko\ndefault=ko\nsound=0\n", "sound=0\n"));      /* was dropped: sounds back on */
    CHECK(kept("\xEF\xBB\xBFlanguages=ko\r\nsound_mode=b\r\n\r\n  default=ko\r\nsound_key=key_input", "sound_mode=b\r\nsound_key=key_input\n"));
    CHECK(kept("; my note\nlanguages=ko\n", "; my note\n"));
    char big[1200] = "languages=";                                                   /* longer than the line buffer */
    memset(big + 10, 'x', 700);
    strcpy(big + 710, "\nsound=0\n");
    CHECK(kept(big, "sound=0\n"));
    big[0] = ';';
    CHECK(kept(big, big));
    CHECK(keep("sound=0\nsound_key=key_input\n", 12) == 8 && out[12] == '#');        /* full: stays inside cap */
    CHECK(keep("sound=0", 8) == 8 && out[7] == '\n' && out[8] == '#');
    printf("test_cfgkeep: %d/%d passed\n", total - fails, total);
    return fails != 0;
}
