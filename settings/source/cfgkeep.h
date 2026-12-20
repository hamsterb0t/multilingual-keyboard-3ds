/* config.ini lines the settings app does not edit. Plain C: also built by tests/host_cur */
#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define CFG_HEAD "; Multilingual Keyboard settings (ukbd-settings)"

/* copies every line of f except languages= / default= / this app's own heading / blank lines (sound=..., the user's
 * own notes: saving must not drop them); always whole, '\n'-ended lines; returns bytes in out (no NUL) */
static inline size_t cfg_keep(FILE *f, char *out, size_t cap) {
    size_t n = 0;
    char line[256];
    bool cont = false, skip = false;   /* cont: `line` is the rest of a longer line */
    while (fgets(line, sizeof line, f)) {
        if (!cont) {
            const char *ln = line;
            if (!strncmp(ln, "\xEF\xBB\xBF", 3)) ln += 3;
            while (*ln == ' ' || *ln == '\t') ln++;
            skip = !strncmp(ln, "languages=", 10) || !strncmp(ln, "default=", 8) || !strncmp(ln, CFG_HEAD, sizeof CFG_HEAD - 1) ||
                   *ln == '\r' || *ln == '\n' || !*ln;
        }
        size_t l = strlen(line);
        cont = l && line[l - 1] != '\n';
        if (skip) continue;
        if (n + l + 1 > cap) break;
        memcpy(out + n, line, l);
        n += l;
    }
    if (n && out[n - 1] != '\n') out[n++] = '\n';
    return n;
}
