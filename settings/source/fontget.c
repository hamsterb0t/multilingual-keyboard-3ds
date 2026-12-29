/* See fontget.h. The way of 3DS KOR Feature Unlock (source/install.c), for one-content titles: the title lists are pinned by
 * their SHA-256, and the console checks the content against them when it installs.
 * HTTP over a plain socket, not the system's HTTP service: Nimbus patches that one to send *.nintendowifi.net to Pretendo,
 * which has no copy of the update server. */
#include "fontget.h"
#include "ciahead.h"
#include <arpa/inet.h>
#include <errno.h>
#include <malloc.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/socket.h>

#define HOST "nus.cdn.c.shop.nintendowifi.net"
#define CHUNK 0x10000
#define WAIT 20000   /* ms without data before a download is given up */
#define SOC_SIZE 0x100000
#define NF (int)(sizeof FONT_TITLE / sizeof *FONT_TITLE)

u32 fontget_size(int f) { return FONT_TITLE[f].size; }

/* From the whole list, so that a console that does not answer never looks like one without the font. */
static bool absent(u64 tid) {
    u32 n = 0, got = 0;
    if (R_FAILED(AM_GetTitleCount(MEDIATYPE_NAND, &n)) || !n || n > 4096) return false;
    u64 *id = malloc(n * sizeof *id);
    bool out = id && R_SUCCEEDED(AM_GetTitleList(&got, MEDIATYPE_NAND, n, id)) && got == n;
    for (u32 i = 0; out && i < got; i++) if (id[i] == tid) out = false;
    free(id);
    return out;
}
bool fontget_missing(int f) {
    if (f < 0 || f >= NF || R_FAILED(amInit())) return false;
    bool m = absent(FONT_TITLE[f].tid);
    amExit();
    return m;
}

static struct in_addr s_ip;
static bool s_resolved;
static u32 s_got, s_all;
static u64 s_told;
static void (*s_step)(int);

static Result failed(int step) { return (Result)(0xE1000000u | (u32)step << 16 | (errno & 0xFFFF)); }
static bool readable(int s) { struct pollfd p = {s, POLLIN, 0}; return poll(&p, 1, WAIT) > 0; }

/* sink = 0: into buf (cap bytes); s_step is told when want is given. Otherwise buf holds CHUNK bytes and the data goes to that install from pos on, in whole
 * CHUNKs: a real console takes the content only in aligned pieces (E0E083F2 otherwise). Exactly want bytes, if not 0. */
static Result fetch(const char *path, u8 *buf, u32 cap, u32 *got, Handle sink, u64 pos, u32 want) {
    static char head[0x1000];
    u32 have = 0, len = 0, st = 0, fill = 0, total = 0;
    bool haslen = false, chunked = false;
    int s, k;
    Result r = 0;
    char *end = NULL;
    *got = 0;
    if (!s_resolved) {
        struct hostent *h = gethostbyname(HOST);
        if (!h || h->h_addrtype != AF_INET || !h->h_addr_list[0]) return (Result)0xE1010000u;
        memcpy(&s_ip, h->h_addr_list[0], 4);
        s_resolved = true;
    }
    if ((s = socket(AF_INET, SOCK_STREAM, IPPROTO_IP)) < 0) return failed(2);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(80), .sin_addr = s_ip};
    if (connect(s, (struct sockaddr *)&a, sizeof a)) { r = failed(3); goto out; }
    k = snprintf(head, sizeof head, "GET /ccs/download/%s HTTP/1.1\r\nHost: " HOST "\r\nUser-Agent: CTR/P/1.0.0/r61631\r\nConnection: close\r\n\r\n", path);
    if (send(s, head, k, 0) != k) { r = failed(4); goto out; }
    while (!end) {
        if (have == sizeof head - 1) { errno = 0; r = failed(6); goto out; }
        if (!readable(s) || (k = recv(s, head + have, sizeof head - 1 - have, 0)) <= 0) { r = failed(5); goto out; }
        have += (u32)k, head[have] = 0;
        end = strstr(head, "\r\n\r\n");
    }
    *end = 0;
    if (sscanf(head, "HTTP/1.%*d %lu", &st) != 1) { errno = 0; r = failed(6); goto out; }
    if (st != 200) { r = -(Result)(st ? st : 1); goto out; }
    for (char *l = strstr(head, "\r\n"); l; l = strstr(l + 2, "\r\n")) {
        if (!strncasecmp(l + 2, "Content-Length:", 15)) len = strtoul(l + 17, NULL, 10), haslen = true;
        if (!strncasecmp(l + 2, "Transfer-Encoding:", 18)) chunked = true;
    }
    if (chunked || (want && haslen && len != want)) { errno = 0; r = failed(6); goto out; }
    end += 4;
    have -= (u32)(end - head);
    while (!haslen || total < len) {
        u32 room = sink ? CHUNK - fill : cap - total;
        u8 *to = buf + (sink ? fill : total);
        if (!room) {
            if (!sink && !haslen && want && total == want) {
                u8 extra;
                if (have) { r = -2; break; }
                if (!readable(s) || (k = recv(s, &extra, 1, 0)) < 0) { r = failed(5); break; }
                if (k > 0) r = -2;
                break;
            }
            r = -2;
            break;
        }
        if (have) { k = (int)(have < room ? have : room); memcpy(to, end, (u32)k); end += k, have -= (u32)k; }
        else if (!readable(s) || (k = recv(s, to, room, 0)) < 0) { r = failed(5); break; }
        if (!k) { if (haslen) { errno = 0; r = failed(5); } break; }   /* closed before the end */
        total += (u32)k;
        if (want && total > want) { r = -2; break; }
        if (!sink) {
            if (want && s_step && osGetTime() - s_told > 200) s_told = osGetTime(), s_step((int)((u64)total * 100 / want));
            continue;
        }
        fill += (u32)k, s_got += (u32)k;
        if (fill == CHUNK || (haslen && total == len)) {
            u32 w = 0;
            r = FSFILE_Write(sink, &w, pos, buf, fill, 0);
            if (R_SUCCEEDED(r) && w != fill) r = -3;
            if (R_FAILED(r)) break;
            pos += fill, fill = 0;
            if (s_step) s_step((int)((u64)s_got * 100 / s_all));
        }
    }
    if (R_SUCCEEDED(r) && fill) {   /* the server gave no length */
        u32 w = 0;
        r = FSFILE_Write(sink, &w, pos, buf, fill, 0);
        if (R_SUCCEEDED(r) && w != fill) r = -3;
    }
out:
    closesocket(s);
    *got = total;
    return r;
}

/* Not online yet: connect with the console's saved settings, and stay connected until acExit(). */
static void online(void) {
    u32 st = 0;
    ACU_GetStatus(&st);
    if (st == 3) return;
    acuConfig cfg = {0};
    Handle ev = 0;
    ACU_CreateDefaultConfig(&cfg);
    ACU_SetNetworkArea(&cfg, 2);
    ACU_SetAllowApType(&cfg, AC_AP_TYPE_SLOT1 | AC_AP_TYPE_SLOT2 | AC_AP_TYPE_SLOT3);
    ACU_SetRequestEulaVersion(&cfg);
    if (R_FAILED(svcCreateEvent(&ev, RESET_ONESHOT))) return;
    if (R_SUCCEEDED(ACU_ConnectAsync(&cfg, ev))) svcWaitSynchronization(ev, 60000000000LL);
    svcCloseHandle(ev);
    for (int i = 0; i < 50 && (R_FAILED(ACU_GetStatus(&st)) || st != 3); i++) svcSleepThread(100000000LL);
}

static FgResult install(const FontTitle *t, u8 *buf, Result *code) {
    static u8 tmd[0x2000], cetk[0x1000], head[CIA_HEAD];
    char url[64];
    u8 h[32];
    u32 nt = 0, nk = 0, n = 0, w = 0, id = 0;
    Handle cia;
    snprintf(url, sizeof url, "%016llX/tmd.%u", t->tid, t->version);
    if (R_FAILED(*code = fetch(url, tmd, sizeof tmd, &nt, 0, 0, 0))) return FG_NET;
    snprintf(url, sizeof url, "%016llX/cetk", t->tid);
    if (R_FAILED(*code = fetch(url, cetk, sizeof cetk, &nk, 0, 0, 0))) return FG_NET;
    ch_sha256(tmd, nt, h);
    if (memcmp(h, t->sha, 32) || !cia_head(head, tmd, nt, cetk, nk, t, &id)) return FG_SERVER;
    if (!absent(t->tid)) return FG_INSTALL;   /* once more, right before it is written */
    if (R_FAILED(*code = AM_StartCiaInstall(MEDIATYPE_NAND, &cia))) return FG_INSTALL;
    *code = FSFILE_Write(cia, &w, 0, head, CIA_HEAD, 0);
    if (R_FAILED(*code) || w != CIA_HEAD) { AM_CancelCIAInstall(cia); return FG_INSTALL; }
    snprintf(url, sizeof url, "%016llX/%08lX", t->tid, (u32)id);
    *code = fetch(url, buf, CHUNK, &n, cia, CIA_HEAD, t->size);
    if (R_FAILED(*code) || n != t->size) { AM_CancelCIAInstall(cia); return FG_NET; }
    return R_FAILED(*code = AM_FinishCiaInstall(cia)) ? FG_INSTALL : FG_OK;
}

/* the socket service for the downloads */
static u32 *s_soc;
static bool s_ac;
static Result net_open(void) {
    s_resolved = false;
    s_ac = R_SUCCEEDED(acInit());
    if (s_ac) online();
    s_soc = memalign(0x1000, SOC_SIZE);
    Result r = s_soc ? socInit(s_soc, SOC_SIZE) : -1;
    if (R_FAILED(r)) { free(s_soc); if (s_ac) acExit(); }
    return r;
}
static void net_close(void) {
    socExit();
    free(s_soc);
    if (s_ac) acExit();
}
static bool nand_full(u32 need, Result *code) {
    FS_ArchiveResource res;
    return R_FAILED(*code = FSUSER_GetArchiveResource(&res, SYSTEM_MEDIATYPE_CTR_NAND)) || (u64)res.freeClusters * res.clusterSize < need + 0x400000ULL;
}

FgResult fontget_install(u32 mask, void (*step)(int), Result *code) {
    FgResult r = FG_OK;
    *code = 0;
    s_step = step, s_got = s_all = 0;
    if (R_FAILED(*code = amInit())) return FG_INSTALL;
    for (int f = 0; f < NF; f++) if (mask >> f & 1) { if (absent(FONT_TITLE[f].tid)) s_all += FONT_TITLE[f].size; else mask &= ~(1u << f); }
    if (!mask) { amExit(); return FG_OK; }
    if (nand_full(s_all, code)) { amExit(); return FG_SPACE; }
    u8 *buf = malloc(CHUNK);
    *code = buf ? net_open() : -1;
    if (R_FAILED(*code)) r = FG_NET;
    else {
        for (int f = 0; f < NF && r == FG_OK; f++) {
            if (!(mask >> f & 1)) continue;
            u32 start = s_got;
            for (int again = 0; again < 3; again++) {   /* a weak connection: start this one over */
                s_got = start;
                r = install(&FONT_TITLE[f], buf, code);
                if (r != FG_NET) break;
                svcSleepThread(1000000000LL);
            }
        }
        net_close();
    }
    free(buf);
    amExit();
    return r;
}

/* ---- the original Korean font over another one (as in the FontSwap app, app/source/fontfix.c) */
#define KR 2   /* in FONT_TITLE */

typedef enum { LOOK_UNKNOWN, LOOK_ORIGINAL, LOOK_OLD /* as long as the original: may be that of the older title version 0 */, LOOK_OTHER } Look;
static bool s_whole;   /* kr_look() read the whole file */
static bool room(void) {   /* memory for two fonts: without it the original could look like another one */
    void *p = malloc(0xC00000);
    free(p);
    return p;
}
static Look kr_look(void) {
    s_whole = false;
    if (R_FAILED(romfsMountFromTitle(FONT_TITLE[KR].tid, MEDIATYPE_NAND, "krft"))) return LOOK_UNKNOWN;
    Look out = LOOK_UNKNOWN;
    FILE *f = fopen("krft:/cbf_ko-Hang-KR.bcfnt.lz", "rb");
    long n = f && !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
    u8 *b = n > 0 && n < 0x1000000 ? malloc((size_t)n) : NULL;
    if (b && !fseek(f, 0, SEEK_SET) && fread(b, 1, (size_t)n, f) == (size_t)n) {   /* one that cannot be read may well be the original */
        size_t m = 0;
        u8 h[32], *u = n > 0x80 && !memcmp(b, "CFNT", 4) ? b : ch_lz11(b, (size_t)n, &m);   /* some put it there as it is */
        if (u == b) m = (size_t)n;
        out = LOOK_OTHER, s_whole = true;
        if (u && m == KR_FONT_SIZE) ch_sha256(u, m, h), out = memcmp(h, KR_FONT_SHA, 4) ? LOOK_OLD : LOOK_ORIGINAL;
        if (u != b) free(u);
    }
    free(b);
    if (f) fclose(f);
    romfsUnmount("krft");
    return out;
}
bool fontget_kr_replaced(void) {
    FS_ArchiveResource res;   /* a full SD Card is another problem: the font may be fine, only its copy cannot be made */
    if (R_SUCCEEDED(FSUSER_GetArchiveResource(&res, SYSTEM_MEDIATYPE_SD)) && (u64)res.freeClusters * res.clusterSize < 0x800000) return false;
    return room() && kr_look() == LOOK_OTHER;
}
/* A list of titles alone does not say what the console has: a title can be there and be damaged, or be listed late.
 * 2 = the original can be read, 1 = another font is there and whole, 0 = neither */
static int kr_now(void) {
    int s = 0;
    for (int k = 0; k < 3 && !s; k++) {
        if (k) svcSleepThread(300000000LL);
        s = kr_look() == LOOK_ORIGINAL ? 2 : s_whole;
    }
    return s;
}

/* downloaded and checked. Kept while the console is without the font: no Wi-Fi is needed to try again. */
static u8 *s_kr, s_krhead[CIA_HEAD];

static FgResult kr_get(Result *code) {
    static u8 tmd[0x2000], cetk[0x1000];
    const FontTitle *t = &FONT_TITLE[KR];
    char url[64];
    u8 h[32], k[32];
    u32 nt = 0, nk = 0, n = 0, id = 0;
    snprintf(url, sizeof url, "%016llX/tmd.%u", t->tid, t->version);
    if (R_FAILED(*code = fetch(url, tmd, sizeof tmd, &nt, 0, 0, 0))) return FG_NET;
    snprintf(url, sizeof url, "%016llX/cetk", t->tid);
    if (R_FAILED(*code = fetch(url, cetk, sizeof cetk, &nk, 0, 0, 0))) return FG_NET;
    ch_sha256(tmd, nt, h), ch_sha256(cetk, nk, k);
    if (memcmp(h, t->sha, 32) || memcmp(k, KR_TICKET_SHA, 32) || !cia_head(s_krhead, tmd, nt, cetk, nk, t, &id)) return FG_SERVER;
    snprintf(url, sizeof url, "%016llX/%08lX", t->tid, (u32)id);
    if (R_FAILED(*code = fetch(url, s_kr, t->size, &n, 0, 0, t->size))) return FG_NET;
    if (n != t->size) { *code = (Result)0xE1050000u; return FG_NET; }
    ch_sha256(s_kr, n, h);
    if (memcmp(h, KR_CONTENT_SHA, 32)) { *code = (Result)0xE1080000u; return FG_NET; }   /* damaged on the way */
    return FG_OK;
}

/* Gives it to the system. over: with the call that replaces a title. */
static Result kr_put(bool over) {
    Handle cia;
    u32 w = 0, size = FONT_TITLE[KR].size;
    Result r = over ? AM_StartCiaInstallOverwrite(&cia, MEDIATYPE_NAND) : AM_StartCiaInstall(MEDIATYPE_NAND, &cia);
    if (R_FAILED(r)) return r;
    r = FSFILE_Write(cia, &w, 0, s_krhead, CIA_HEAD, 0);
    if (R_SUCCEEDED(r) && w != CIA_HEAD) r = -3;
    for (u32 at = 0; R_SUCCEEDED(r) && at < size; at += CHUNK) {
        u32 k = size - at < CHUNK ? size - at : CHUNK;
        r = FSFILE_Write(cia, &w, CIA_HEAD + at, s_kr + at, k, 0);
        if (R_SUCCEEDED(r) && w != k) r = -3;
    }
    if (R_FAILED(r)) { AM_CancelCIAInstall(cia); return r; }
    return AM_FinishCiaInstall(cia);
}

static bool power_low(void) {
    u8 level = 5, charging = 0;
    bool plug = false;
    if (R_FAILED(ptmuInit())) return false;   /* unknown */
    Result r = PTMU_GetBatteryLevel(&level);
    PTMU_GetBatteryChargeState(&charging);
    PTMU_GetAdapterState(&plug);
    ptmuExit();
    return R_SUCCEEDED(r) && level < 2 && !charging && !plug;
}

FgResult fontget_restore_kr(void (*step)(int), Result *code) {
    FgResult r = FG_OK;
    const u64 tid = FONT_TITLE[KR].tid;
    *code = 0;
    s_step = step;
    if (R_FAILED(*code = amInit())) return s_kr ? FG_LOST : FG_INSTALL;
    if (!s_kr) {   /* not while the console is without the font: then only installing helps */
        if (!room()) r = FG_INSTALL, *code = -1;
        else if (power_low()) r = FG_POWER;
        else if (nand_full(FONT_TITLE[KR].size, code)) r = FG_SPACE;
        else if (!(s_kr = malloc(FONT_TITLE[KR].size))) r = FG_INSTALL, *code = -1;
        else if (R_FAILED(*code = net_open())) r = FG_NET;
        else {
            for (int again = 0; again < 3; again++) {   /* a weak connection: once more */
                if (again) svcSleepThread(1000000000LL);
                r = kr_get(code);
                if (r != FG_NET) break;
            }
            net_close();
        }
    }
    if (r == FG_OK) {   /* everything is in memory and checked before the console is asked to change anything */
        int now = 1;
        if (step) step(100);
        for (int k = 0; k < 5 && now != 2; k++) {
            if (k > 1 && now == 1) break;   /* the old font is still there and whole: both ways were tried */
            if (k) svcSleepThread(500000000LL);
            *code = kr_put(!(k & 1) && !absent(tid));
            now = kr_now();
            if (R_SUCCEEDED(*code) && now != 2) *code = (Result)0xE1090000u;
        }
        r = now == 2 ? FG_OK : now ? FG_INSTALL : FG_LOST;
    }
    if (r != FG_LOST) free(s_kr), s_kr = NULL;
    amExit();
    return r;
}
