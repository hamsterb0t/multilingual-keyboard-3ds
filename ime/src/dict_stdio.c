/* stdio backend for dictionaries: works with newlib on 3DS ("sdmc:/...") and
 * Wii U ("fs:/vol/external01/...") as well as on PC. */
#include <stdio.h>
#include "ime.h"

static size_t stdio_read(void *user, uint32_t off, void *buf, size_t len) {
    FILE *fp = (FILE *)user;
    if (fseek(fp, (long)off, SEEK_SET) != 0) return 0;
    return fread(buf, 1, len, fp);
}

int ime_dict_open_stdio(ime_dict *d, void *fp) {
    if (!fp) return -1;
    return ime_dict_open(d, stdio_read, fp);
}
