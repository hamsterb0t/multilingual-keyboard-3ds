/* Replace a small settings file without ever leaving it half written: the new text goes to <path>.tmp first, so a full or
 * pulled SD card / power-off costs at most the new settings, not the old ones. Plain C (also built by the host tests).
 * The 3DS FS refuses to rename over an existing file, hence remove + rename; save_recover() covers a stop in between. */
#pragma once
#include <stdbool.h>
#include <stdio.h>
static inline bool save_file(const char *path, const void *data, size_t n) {
    char tmp[160];
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) return false;
    FILE *f = fopen(tmp, "wb");
    if (!f) return false;
    bool ok = fwrite(data, 1, n, f) == n;
    if (fclose(f) || !ok) { remove(tmp); return false; }
    remove(path);
    return rename(tmp, path) == 0;
}
/* before reading: a missing file with a .tmp beside it = stopped between remove and rename */
static inline void save_recover(const char *path) {
    char tmp[160];
    if (snprintf(tmp, sizeof tmp, "%s.tmp", path) >= (int)sizeof tmp) return;
    FILE *f = fopen(path, "rb");
    if (f) fclose(f);
    else rename(tmp, path);
}
