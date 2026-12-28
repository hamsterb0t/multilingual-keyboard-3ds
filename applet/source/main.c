/* Multilingual Keyboard — library applet replacing the system swkbd (AppID 0x401).
 *
 * Looks like the stock keyboard: the stock layouts/textures/animations/messages are read
 * at run time from the console's own swkbd RomFS (kept intact in our CXI / by LayeredFS),
 * see lyt.c.  Input engines come from the engine (ime/).
 *
 * Protocol (caller side = libctru applets/swkbd.c, aptLaunchLibraryApplet):
 *   REQUEST(capture info) -> we reply RESPONSE(capture memory block; the caller copies its screens in)
 *   WAKEUP(SwkbdState, shared memory) -> UI -> text at text_offset, result
 *   [filter callback: MESSAGE(SwkbdState) to the caller, MESSAGE back with callback_result]
 *   PrepareToCloseLibraryApplet + CloseLibraryApplet(SwkbdState, shared memory)
 */
#include <3ds.h>
#include <citro2d.h>
#include <dirent.h>
#include <malloc.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include "ime.h"
#include "imefull.h"
#include "lyt.h"
#include "press.h"
#include "snd.h"
#include "symbols.h"
#include "utf16.h"
#include "xfont.h"
#include "uilogic.h"

u32 __ctru_heap_size = 0x001D0000;        /* capture block (~0.8 MB, more from the HOME Menu) + UI (applet budget is ~5.8 MB) */
u32 __ctru_linear_heap_size = 0x00230000; /* textures (the screen buffers are in VRAM), other-font tables + glyph atlas (xfont.c) */

static Result sdmc_rc;
void __appInit(void) { srvInit(); fsInit(); sdmc_rc = archiveMountSdmc(); }  /* not an application: no default aptInit */
extern u32 __ctru_heap, __ctru_linear_heap;
void __appExit(void) { archiveUnmountAll(); fsExit(); srvExit(); }

/* A caller may open the keyboard again the moment it closed, and all library applets share one 6 MB commit limit; libctru checks
 * once and calls svcBreak. The previous keyboard's memory comes back when its process is really gone, so:
 *  - nothing may keep it: see gsp_leave_like_stock(),
 *  - leave_memory() gives back both heaps but the main stack before CloseLibraryApplet wakes the caller,
 *  - the heaps are no larger than needed, so that a new keyboard fits beside what is left of the old one,
 *  - should there still be no room, wait a little, then take a smaller linear heap rather than crash.
 * The wait runs before every init: svc calls only (Makefile: -Wl,--wrap=__system_allocateHeaps). */
#ifndef HEAP_WAIT_MS
#define HEAP_WAIT_MS 3000
#endif
#define LINEAR_MIN 0x00200000
static u32 heap_waited_ms;
static u32 heap_used0, heap_max0;   /* commit at the first look */
static s64 heap_room(void) {        /* free commit, or -1 = unknown */
    Handle rl = 0;
    if (R_FAILED(svcGetResourceLimit(&rl, CUR_PROCESS_HANDLE))) return -1;
    s64 max = 0, cur = 0;
    ResourceLimitType t = RESLIMIT_COMMIT;
    Result r = svcGetResourceLimitLimitValues(&max, rl, &t, 1);
    if (R_SUCCEEDED(r)) r = svcGetResourceLimitCurrentValues(&cur, rl, &t, 1);
    svcCloseHandle(rl);
    if (!heap_max0) { heap_max0 = (u32)max; heap_used0 = (u32)cur; }
    return R_FAILED(r) ? -1 : max - cur;
}
void __real___system_allocateHeaps(void);
void __wrap___system_allocateHeaps(void) {
    s64 room;
    while ((room = heap_room()) >= 0 && room < (s64)__ctru_heap_size + __ctru_linear_heap_size && heap_waited_ms < HEAP_WAIT_MS) {
        svcSleepThread(5 * 1000 * 1000LL);
        heap_waited_ms += 5;
    }
    if (room >= (s64)__ctru_heap_size + LINEAR_MIN && room < (s64)__ctru_heap_size + __ctru_linear_heap_size)
        __ctru_linear_heap_size = (u32)(room - __ctru_heap_size) & ~0xFFFu;
#ifdef UKBD_TEST_HIGHMEM   /* emulator: push our memory up to where it is on a real New 3DS */
    { u32 tmp; svcControlMemory(&tmp, 0, 0, UKBD_TEST_HIGHMEM, MEMOP_ALLOC_LINEAR, MEMPERM_READ | MEMPERM_WRITE); }
#endif
    __real___system_allocateHeaps();
}
/* citro3d gives the GPU the address of vertex and index lists as a distance from 0x18000000, in a 28-bit field. An application's
 * memory is always near enough, but on a New 3DS library applets get theirs from 0x27C00000 up, so that the distance overflowed
 * and all that citro2d draws (letters, lines) was missing, while lyt.c (immediate mode) was fine. Count from our own linear heap
 * instead (Makefile: -Wl,--wrap=C3D_SetBufInfo). */
void __real_C3D_SetBufInfo(C3D_BufInfo *info);
void __wrap_C3D_SetBufInfo(C3D_BufInfo *info) {
    C3D_BufInfo b = *info;
#ifndef UKBD_TEST_OLDBUF
    u32 base = osConvertVirtToPhys((void *)__ctru_linear_heap);   /* page aligned */
    bool ok = base != 0;
    for (int i = 0; i < b.bufCount; i++) if (b.base_paddr + b.buffers[i].offset < base) ok = false;
    if (ok) {
        for (int i = 0; i < b.bufCount; i++) b.buffers[i].offset += b.base_paddr - base;
        b.base_paddr = base;
    }
#endif
    __real_C3D_SetBufInfo(&b);
}
/* Before CloseLibraryApplet: the linear heap (the HOME Menu reallocates its linear memory at fixed addresses as soon as it
 * wakes; Azahar: "LinearAllocate: Trying to allocate already allocated memory" -> black screens) and the regular heap above the
 * main stack, which libctru puts at its bottom. Only svc / APT calls on static data after this: no malloc, stdio or dbg().
 * The idle GSP event thread's stack goes too; nothing signals it any more (gsp_leave_like_stock). */
extern u32 __stacksize__;
static void leave_memory(void) {
    u32 tmp = 0, a = (__ctru_heap + __stacksize__ + 7 + 0xFFF) & ~0xFFFu, end = __ctru_heap + __ctru_heap_size;
    svcControlMemory(&tmp, __ctru_linear_heap, 0, __ctru_linear_heap_size, MEMOP_FREE, 0);
    __ctru_linear_heap_size = 0;
    if (a < end && R_FAILED(svcControlMemory(&tmp, a, 0, end - a, MEMOP_FREE, 0)))
        for (; a < end; a += 0x1000) svcControlMemory(&tmp, a, 0, 0x1000, MEMOP_FREE, 0);   /* a page still shared (capture block) stays */
#ifdef UKBD_WAITLOG
    s64 room = heap_room();   /* static text only: what this process and the rest of the applets still hold */
    char t[] = "ukbd left 00000000";
    u32 left = heap_max0 - (u32)room;
    for (int i = 0; i < 8; i++) t[17 - i] = "0123456789abcdef"[(left >> (4 * i)) & 15];
    svcOutputDebugString(t, sizeof t - 1);
#endif
}

/* the engine (ime/) extension API (newer engine) — optional at link time */
#pragma weak ime_composing
#pragma weak ime_candidates
#pragma weak ime_cand_get
#pragma weak ime_cand_select
#pragma weak ime_keypad_key_jamo
#pragma weak ime_keypad_key_label
#pragma weak ime_ja_toggle_key_kana
#pragma weak ime_attach_dict
#pragma weak ime_dict_open_stdio
static bool ext_ok(void) { return ime_composing != NULL; }

static void dbg(const char *fmt, ...) {
    char b[160];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    svcOutputDebugString(b, n);
#ifdef UKBD_DEBUGLOG
    FILE *f = fopen("sdmc:/ukbd_dbg.log", "a");
    if (f) { fwrite(b, 1, n, f); fputc(10, f); fclose(f); }
#endif
}

/* ---------------- APT: library-applet side ---------------- */
static Result apt_prepare_close_library_applet(bool not_pause, bool exiting, bool jump_home) {
    u32 cmd[16];
    cmd[0] = IPC_MakeHeader(0x25, 3, 0);
    cmd[1] = not_pause;
    cmd[2] = exiting;
    cmd[3] = jump_home;
    return aptSendCommand(cmd);
}
/* GetLockHandle(0x0001,1,0): the stock keyboard asks with pos 5 ("auto library") and APT answers with the slot it really
 * belongs to — SysLibrary (3) when a system applet such as the HOME Menu launched it, AppLibrary (1) under an application.
 * Registering as AppLibrary while the HOME Menu is the caller left the HOME Menu black after CloseLibraryApplet (Azahar). */
static Result apt_get_lock_handle(u32 attr, u32 *corrected, Handle *lock) {
    u32 cmd[16];
    cmd[0] = IPC_MakeHeader(0x1, 1, 0);
    cmd[1] = attr;
    Result r = aptSendCommand(cmd);
    if (R_SUCCEEDED(r)) r = cmd[1];
    if (R_SUCCEEDED(r)) { *corrected = cmd[2]; *lock = cmd[5]; }
    return r;
}
/* libctru's gspInit registers the GSP interrupt relay queue with flags 0x1 (bit 0 = may save/restore the VRAM system
 * area — what an application or the HOME Menu itself uses). The stock keyboard registers with 0x2. A session holding
 * bit 0 resets the VRAM-sys-area backup state when it closes (Azahar gsp_gpu.cpp ClientDisconnected ->
 * vram_backup_handler.ResetState), which is the HOME Menu's: after [OK] it stayed on its old frame / black.
 * Re-register with the stock flags (throw-away event) just before leaving, then unregister as the stock applet does.
 * The first registration must be given back before that: the real GSP module (11.x, RegisterInterruptRelayQueue) stores the new
 * event over the old one without closing it. An event holds a reference on the process that made it, so every keyboard opened
 * stayed behind for good (real O3DS: 0x60000 more committed per opening, still there after 25 s; after three of them
 * the kernel ran out of small objects while loading the fourth). */
static void gsp_leave_like_stock(void) {
    Handle ev = 0, mem = 0;
    u8 tid = 0;
    GSPGPU_UnregisterInterruptRelayQueue();
    if (R_SUCCEEDED(svcCreateEvent(&ev, RESET_ONESHOT))) {
        Result r = GSPGPU_RegisterInterruptRelayQueue(ev, 0x2, &mem, &tid);
        dbg("gsp: re-register flags=2 rc=%lx tid=%u", r, tid);
        if (mem) svcCloseHandle(mem);
    }
    GSPGPU_UnregisterInterruptRelayQueue();
    if (ev) svcCloseHandle(ev);
}

#ifdef UKBD_NO_TOP
/* a bottom-screen-only replacement for the libctru gfx layer, so that the applet never touches the TOP
 * screen: libctru's gfxInit() presents a (black) top framebuffer straight away and gfxScreenSwapBuffers/gfxSwapBuffers do
 * the same. These definitions replace every gfx.o symbol that citro3d/citro2d use, so gfx.o is not linked at all. Only the
 * bottom screen (BGR8, double buffered, linear memory) exists; the top screen stays exactly as the HOME Menu left it. */
static u8 *nt_fb[2];
static int nt_cur;
static void nt_present(void) { gspPresentBuffer(GFX_BOTTOM, nt_cur, nt_fb[nt_cur], nt_fb[nt_cur], 240 * 3, GSP_BGR8_OES | 0x100); }
static void ukbd_gfx_init_bottom(void) {
    gspInit();
    for (int i = 0; i < 2; i++) {
        nt_fb[i] = linearAlloc(320 * 240 * 3);
        if (nt_fb[i]) { memset(nt_fb[i], 0, 320 * 240 * 3); GSPGPU_FlushDataCache(nt_fb[i], 320 * 240 * 3); }
    }
    nt_present();
    gspWaitForEvent(GSPGPU_EVENT_VBlank0, true);
    GSPGPU_SetLcdForceBlack(0);
}
u8 *gfxGetFramebuffer(gfxScreen_t screen, gfx3dSide_t side, u16 *width, u16 *height) {
    (void)side;
    if (width) *width = 240;
    if (height) *height = screen == GFX_TOP ? 400 : 320;
    return nt_fb[nt_cur ^ 1];
}
void gfxScreenSwapBuffers(gfxScreen_t scr, bool hasStereo) {
    (void)hasStereo;
    if (scr != GFX_BOTTOM) return;   /* never the top screen */
    nt_cur ^= 1;
    nt_present();
}
void gfxFlushBuffers(void) {}
bool gfxIsWide(void) { return false; }
#endif

#ifdef UKBD_GSP02
/* libctru's gspInit registers the GSP relay queue with flags 0x1; the stock keyboard
 * registers with 0x2 only. Build with EXTRA_LDFLAGS=-Wl,--wrap=GSPGPU_RegisterInterruptRelayQueue so that gspInit's call
 * goes through here and uses 0x2 from the start. */
Result __real_GSPGPU_RegisterInterruptRelayQueue(Handle eventHandle, u32 flags, Handle *outMemHandle, u8 *threadID);
Result __wrap_GSPGPU_RegisterInterruptRelayQueue(Handle eventHandle, u32 flags, Handle *outMemHandle, u8 *threadID) {
    return __real_GSPGPU_RegisterInterruptRelayQueue(eventHandle, 0x2, outMemHandle, threadID);
}
#endif
/* ReceiveCaptureBufferInfo(0x0041,1,0): the stock keyboard reads the capture-buffer info that the caller sent with
 * SendCaptureBufferInfo right after the WAKEUP parameter (Azahar log: the only APT call the stock applet makes that we
 * did not). (UKBD_RECV_CAPINFO) */
static Result apt_receive_capture_buffer_info(void *buf, u32 size, u32 *got) {
    u32 cmd[16];
    u32 *sb = getThreadStaticBuffers();
    u32 s0 = sb[0], s1 = sb[1];
    sb[0] = IPC_Desc_StaticBuffer(size, 0);
    sb[1] = (u32)buf;
    cmd[0] = IPC_MakeHeader(0x41, 1, 0);
    cmd[1] = size;
    Result r = aptSendCommand(cmd);
    sb[0] = s0; sb[1] = s1;
    if (R_SUCCEEDED(r)) r = cmd[1];
    if (R_SUCCEEDED(r) && got) *got = cmd[2];
    return r;
}
/* the bit of our own kind of applet in the transition lock (NS: application, library, system, system library) */
static void apt_unlock(APT_AppletAttr attr) { if ((attr & 7) < 4) APT_UnlockTransition(0x10u << (attr & 7)); }
/* NS answers 0xE0A0CC08 while another transition holds the lock: ask again until it agrees, as the stock applet does */
static void apt_prepare_close_wait(bool exiting, bool jump_home) {
    for (int i = 0; i < 500; i++) {
        Result r = apt_prepare_close_library_applet(true, exiting, jump_home);
        if (i == 0 || R_SUCCEEDED(r)) dbg("apt: PrepareToClose rc=%lx try=%d", r, i);
        if (R_SUCCEEDED(r) || (u32)r == 0xC8A0CFFC) break;
        svcSleepThread(10 * 1000 * 1000LL);
    }
}
static Result apt_close_library_applet(const void *param, u32 size, Handle handle) {
    u32 cmd[16];
    cmd[0] = IPC_MakeHeader(0x28, 1, 4);
    cmd[1] = size;
    cmd[2] = IPC_Desc_SharedHandles(1);
    cmd[3] = handle;
    cmd[4] = IPC_Desc_StaticBuffer(size, 0);
    cmd[5] = (u32)param;
    return aptSendCommand(cmd);
}

/* ---------------- UTF helpers ---------------- */
/* u8_to_u16 / u16_to_u8: utf16.h */

/* ---------------- fonts ---------------- */
/* F_SYS = the console's shared font; 1 + XF_* = another system font drawn through xfont.c (glyph atlas) */
enum { F_SYS = 0 };
static C2D_TextBuf tbuf;
static u8 region = CFG_REGION_USA;
static int font_for(u16 c);   /* below the input methods: the choice depends on the current language */
static bool sys_has(u16 c) { return fontGlyphIndexFromCodePoint(NULL, c) != fontGetInfo(NULL)->alterCharIndex; }

/* Glyph scale and place as in the stock applet: font size / FINF size (25 x 30), cell top = line box top + (ascent - baseline)
 * x scale. Fitted to the pixels of native stock captures: 15 x 18 text = scale 0.600 x 0.600, box centred on the
 * key. (The factors 0.86 / 0.91 used before came from comparing ink boxes of scaled window captures.) */
#define SMALL_W 11.0f   /* our own small text: language buttons, messages */
#define SMALL_H 14.0f
/* text callback for lyt + own drawing: cw/ch = glyph cell size in pixels */
static float text_cb(float x, float y, float cw, float ch, const u16 *s, size_t n, u32 col, bool measure) {
    float x0 = x;
    size_t i = 0;
    while (i < n) {
        int f = font_for(s[i]);
        size_t j = i;
        /* one run converts into run[256] below: at most 60 units (<= 3 bytes each, a surrogate pair 4 bytes),
         * so a long line is drawn in pieces instead of being cut off */
        while (j < n && j - i < 60 && font_for(s[j]) == f && s[j] != '\n') j++;
        if (j < n && j > i && s[j - 1] >= 0xD800 && s[j - 1] <= 0xDBFF && s[j] >= 0xDC00 && s[j] <= 0xDFFF) j++;
        if (j == i) { i++; continue; }
        char run[256];
        u16_to_u8(s + i, j - i, run, sizeof run);
        FINF_s *fi = f == F_SYS ? fontGetInfo(NULL) : xf_info(f - 1);
        float sx = cw / (fi->width ? fi->width : 25), sy = ch / (fi->height ? fi->height : 30);
        if (f != F_SYS) {
            FINF_s *si = fontGetInfo(NULL);
            float base = si->ascent * ch / (si->height ? si->height : 30);
            for (size_t k = i; k < j; k++) x += xf_draw(f - 1, xf_glyph(f - 1, s[k]), x, y, sx, sy, base, col, measure);
            i = j;
            continue;
        }
        C2D_Text t;
        C2D_TextFontParse(&t, NULL, tbuf, run);
        float w;
        /* citro2d multiplies every scale by 30 / cell height and puts the cell's top at y */
        float k = fi->tglp->cellHeight ? fi->tglp->cellHeight / 30.0f : 1.0f;
        C2D_TextGetDimensions(&t, sx * k, sy * k, &w, NULL);
        if (!measure) C2D_DrawText(&t, C2D_WithColor, x, y + (fi->ascent - fi->tglp->baselinePos) * sy, 0.5f, sx * k, sy * k, col);
        x += w;
        i = j;
    }
    return x - x0;
}

/* ---------------- stock resources ---------------- */
static LMsg msg;
static Layout L_bg, L_text, L_trans, L_mode, L_btn, L_key, L_arw;
static LAnim A_mode, A_mode_in, A_key_sel, A_key_in, A_key_tog, A_btn, A_text_in, A_trans_in;
static bool pred_on = true;   /* dictionary tab (prediction) on, as the stock keyboard starts */
static bool have_trans, have_arw;

/* A modified keyboard title may be installed (e.g. one whose Phone tab types kana): this applet reads that title's texts.
 * Its Phone tab is not the one our keys are for, so then use the stock texts of the US keyboard. */
static bool phone_own;
static const char *phone_tab_name = "Phone";
static const struct { const char *label; const u16 *s; } PHONE_OWN[] = {
    {"cell_keytop_alpha", u".,?@\nabc\ndef\nghi\njkl\nmno\npqrs\ntuv\nwxyz\n\n\uE0570\n"},
    {"cell_keytop_alpha_c", u".,?@\nABC\nDEF\nGHI\nJKL\nMNO\nPQRS\nTUV\nWXYZ\n\n\uE0570\n"},
    {"cell_keytop_number", u"1\n2\n3\n4\n5\n6\n7\n8\n9\n\n0\n"},
    {"cell_input_alpha", u".,?!-':@/$#&1\nabc2\ndef3\nghi4\njkl5\nmno6\npqrs7\ntuv8\nwxyz9\n\n 0\n"},
    {"cell_input_alpha_c", u".,?!-':@/$#&1\nABC2\nDEF3\nGHI4\nJKL5\nMNO6\nPQRS7\nTUV8\nWXYZ9\n\n 0\n"},
    {"cell_input_number", u"1\n2\n3\n4\n5\n6\n7\n8\n9\n\n0\n"},
    {"cell_l03", u"Abc"}, {"cell_l04", u"123"},
};

static const u16 *M(const char *label, u32 *len) {
    static const u16 empty[1];
    if (phone_own)
        for (size_t i = 0; i < sizeof PHONE_OWN / sizeof *PHONE_OWN; i++)
            if (!strcmp(label, PHONE_OWN[i].label)) {
                for (*len = 0; PHONE_OWN[i].s[*len]; ) ++*len;
                return PHONE_OWN[i].s;
            }
    const u16 *s = lmsg_get(&msg, label, len);
    if (!s || !*len) { *len = 0; return empty; }
    return s;
}

static void open_messages(void) {
    /* message/<region>_<language>/: pick the folder matching the system language, else the first one */
    static const char *const KEY[] = {"Japanese", "English", "French", "German", "Italian", "Spanish", "Simp_Chinese",
                                      "Hangeul", "Dutch", "Portuguese", "Russian", "Trad_Chinese"};
    u8 lang = 1;
    if (R_SUCCEEDED(cfguInit())) { CFGU_GetSystemLanguage(&lang); cfguExit(); }
    char path[160], first[64] = "", pick[64] = "";
    DIR *d = opendir("romfs:/message");
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        if (!first[0]) snprintf(first, sizeof first, "%s", e->d_name);
        if (lang < 12 && strstr(e->d_name, KEY[lang]) && !pick[0]) snprintf(pick, sizeof pick, "%s", e->d_name);
    }
    closedir(d);
    phone_tab_name = lang == CFG_LANGUAGE_FR ? "Tél." : lang == CFG_LANGUAGE_ES ? "Móvil" : lang == CFG_LANGUAGE_PT ? "Tel. Cel." : "Phone";
    snprintf(path, sizeof path, "romfs:/message/%s/swkbd_msbt_LZ.bin", pick[0] ? pick : first);
    lmsg_open(&msg, path);
}
/* ---------------- input methods ---------------- */
enum { KT_QWERTY, KT_CELL, KT_50ON, KT_GRID, KT_NUM, KT_PHONE };   /* KT_PHONE: KT_CELL's file, Latin multi-tap */
typedef struct {
    const char *id, *tab;
    u8 kind;
    ime_mode ime, ime_ext;   /* engine mode without / with the extension API (NOEXT = needs ext) */
    const char *q[3];        /* QWERTY labels: normal, caps, shift (45 keys) */
    const char *code;        /* QWERTY codes sent to the engine (NULL = labels) */
    const char *msgq[3];     /* stock message labels overriding q[] when present */
} IMDef;

#define EN_N "1234567890-qwertyuiopasdfghjkl:'`zxcvbnm,./=@"
#define EN_C "1234567890-QWERTYUIOPASDFGHJKL:'`ZXCVBNM,./=@"
#define EN_S "!@#$%^&*()_QWERTYUIOPASDFGHJKL;\"~ZXCVBNM<>?+|"
#define KO_N "1234567890-ㅂㅈㄷㄱㅅㅛㅕㅑㅐㅔㅁㄴㅇㄹㅎㅗㅓㅏㅣ:'`ㅋㅌㅊㅍㅠㅜㅡ,./=@"
#define KO_C "1234567890-ㅃㅉㄸㄲㅆㅛㅕㅑㅒㅖㅁㄴㅇㄹㅎㅗㅓㅏㅣ:'`ㅋㅌㅊㅍㅠㅜㅡ,./=@"
#define KO_S "!@#$%^&*()_ㅃㅉㄸㄲㅆㅛㅕㅑㅒㅖㅁㄴㅇㄹㅎㅗㅓㅏㅣ;\"~ㅋㅌㅊㅍㅠㅜㅡ<>?+|"
#define RU_N "1234567890-йцукенгшщзфывапролджэёячсмитьбю.="
#define RU_C "1234567890-ЙЦУКЕНГШЩЗФЫВАПРОЛДЖЭЁЯЧСМИТЬБЮ.="
#define RU_S "!\"№;%:?*()_ЙЦУКЕНГШЩЗФЫВАПРОЛДЖЭЁЯЧСМИТЬБЮ,+"
#define ZY_N "ㄅㄉˇˋㄓˊ˙ㄚㄞㄢㄦㄆㄊㄍㄐㄔㄗㄧㄛㄟㄣㄇㄋㄎㄑㄕㄘㄨㄜㄠㄤ'`ㄈㄌㄏㄒㄖㄙㄩㄝㄡㄥ=@"
#define CJ_N "1234567890-手田水口廿卜山戈人心日尸木火土竹十大中:'`重難金女月弓一,./=@"

enum { IM_EN, IM_KO, IM_KO_CJI, IM_JA, IM_JA_KATA, IM_JA_50, IM_JA_CELL, IM_ZH_PY, IM_ZH_ZY, IM_ZH_CJ, IM_RU, IM_EU, IM_COUNT };
#define NOEXT ((ime_mode)0xFF)
static const IMDef IMS[IM_COUNT] = {
    [IM_EN] = {"en", "A", KT_QWERTY, IME_LATIN, IME_LATIN, {EN_N, EN_C, EN_S}, NULL, {"qwerty_keytop", "qwerty_keytop_c", "qwerty_keytop_s"}},
    [IM_KO] = {"ko", "한", KT_QWERTY, IME_HANGUL_2BEOL, IME_HANGUL_2BEOL, {KO_N, KO_C, KO_S}, NULL, {"qwerty_keytop_jp", "qwerty_keytop_jp_c", "qwerty_keytop_ru_s"}},
    [IM_KO_CJI] = {"ko_cji", "천지인", KT_CELL, NOEXT, IME_HANGUL_CHEONJIIN, {0}, NULL, {0}},
    [IM_JA] = {"ja", "かな", KT_QWERTY, IME_ROMAJI_HIRAGANA, IME_JA_ROMAJI, {EN_N, EN_C, EN_S}, NULL, {0}},
    [IM_JA_KATA] = {"ja_kata", "カナ", KT_QWERTY, IME_ROMAJI_KATAKANA, IME_ROMAJI_KATAKANA, {EN_N, EN_C, EN_S}, NULL, {0}},
    [IM_JA_50] = {"ja_50", "50音", KT_50ON, IME_LATIN, IME_JA_KANA, {0}, NULL, {0}},
    [IM_JA_CELL] = {"ja_cell", "ケータイ", KT_CELL, NOEXT, IME_JA_TOGGLE, {0}, NULL, {0}},
    [IM_ZH_PY] = {"zh_py", "拼音", KT_QWERTY, NOEXT, IME_ZH_PINYIN, {EN_N, EN_C, EN_S}, NULL, {0}},
    [IM_ZH_ZY] = {"zh_zy", "注音", KT_QWERTY, NOEXT, IME_ZH_ZHUYIN, {ZY_N, ZY_N, EN_S}, NULL, {0}},
    [IM_ZH_CJ] = {"zh_cj", "倉頡", KT_QWERTY, NOEXT, IME_ZH_CANGJIE, {CJ_N, CJ_N, EN_S}, EN_N, {0}},
    [IM_RU] = {"ru", "Рус", KT_QWERTY, IME_LATIN, IME_LATIN, {RU_N, RU_C, RU_S}, NULL, {"qwerty_keytop_ru", "qwerty_keytop_ru_c", 0}},
    [IM_EU] = {"eu", "Àé", KT_QWERTY, IME_LATIN, IME_LATIN_DEADKEY, {EN_N, EN_C, EN_S}, NULL, {"qwerty_keytop", "qwerty_keytop_c", "qwerty_keytop_s"}},
};
static ime_mode im_engine(int i) { return ext_ok() ? IMS[i].ime_ext : IMS[i].ime; }
static bool im_usable(int i) { return im_engine(i) != NOEXT; }

/* ---------------- symbol pages (grid) ---------------- */
#define GRID_KEYS 36
#define MAXPAGES 24
static u16 gpage[MAXPAGES][GRID_KEYS], gpage_c[MAXPAGES][GRID_KEYS];
static int npages, more_page;   /* pages from more_page on belong to the tab [More] (tabs4) */
static void add_page(const u16 *s, u32 n, const u16 *c, u32 cn) {
    for (u32 off = 0; off < n && npages < MAXPAGES; off += GRID_KEYS) {
        memset(gpage[npages], 0, sizeof gpage[0]);
        memset(gpage_c[npages], 0, sizeof gpage_c[0]);
        for (u32 k = 0; k < GRID_KEYS && off + k < n; k++) {
            gpage[npages][k] = s[off + k] == ' ' ? 0 : s[off + k];
            gpage_c[npages][k] = c && off + k < cn ? (c[off + k] == ' ' ? 0 : c[off + k]) : gpage[npages][k];
        }
        npages++;
    }
}
static bool page_has_case(int pg) { return memcmp(gpage[pg], gpage_c[pg], sizeof gpage[0]) != 0; }
static void add_page8(const char *s) {
    u16 b[256];
    size_t n = u8_to_u16(s, b, 256);
    add_page(b, n, NULL, 0);
}
static void build_pages(bool four) {
    char lab[32], labc[32];
    for (int i = 0; i < 4; i++) {
        u32 n;
        snprintf(lab, sizeof lab, "sign_keytop_%02d", i);
        const u16 *s = M(lab, &n);
        if (n) add_page(s, n, NULL, 0);
    }
    if (!npages) for (int i = 0; i < 3; i++) add_page8(SYM_PAGES[i]);
    add_page8(SYM_PAGES[3]);
    add_page8(SYM_PAGES[4]);
    u16 full[94];
    for (int i = 0; i < 94; i++) full[i] = 0xFF01 + i;
    if (four) {
        add_page(ICON_CODES, sizeof ICON_CODES / 2, NULL, 0);
        add_page(full, 94, NULL, 0);
    }
    int before = more_page = npages;
    for (int i = 0; i < 8; i++) {
        u32 n, cn;
        snprintf(lab, sizeof lab, "euro_keytop_%02d", i);
        snprintf(labc, sizeof labc, "euro_keytop_%02d_c", i);
        const u16 *s = M(lab, &n), *c = M(labc, &cn);
        if (n) add_page(s, n, c, cn);
    }
    if (npages == before) for (int i = 0; i < 4; i++) add_page8(EURO_PAGES[i]);
    if (four) return;
    add_page(ICON_CODES, sizeof ICON_CODES / 2, NULL, 0);
    add_page(full, 94, NULL, 0);
}

/* ---------------- state ---------------- */
static SwkbdState st;
/* HOME (Nintendo SDK) reads SwkbdState.result as a full s32 and pre-fills it with -1 in the request.  devkitARM defaults to
 * -fshort-enums (sizeof(SwkbdResult)==1), so a plain `st.result = X` stores only the low byte and leaves 0xFFFFFFxx: HOME then
 * decoded OK as "cancel" and its folder dialog never applied the rename (K8).  Always write all four bytes. */
static void set_result(int v) { memcpy((u8 *)&st + offsetof(SwkbdState, result), &v, 4); }
static ime_ctx ime;
static int im = IM_KO, im_lang = IM_KO;  /* im_lang = the non-English language on the 2nd key */
/* Shared font first; a glyph it lacks (hanzi on a KOR unit, Hangul on a JPN unit...) comes from the other
 * system fonts in the order fitting the current language: simplified first for pinyin, traditional for zhuyin/cangjie. */
static int font_for(u16 c) {
    static u16 cc[256];
    static u8 cf[256], cp[256];
    if (c < 0x80 || (c >= 0xE000 && c <= 0xF8FF)) return F_SYS;
    static const u8 ORD[4][XF_N] = {{XF_STD, XF_TW, XF_CN, XF_KR}, {XF_CN, XF_TW, XF_STD, XF_KR},
                                    {XF_TW, XF_CN, XF_STD, XF_KR}, {XF_KR, XF_STD, XF_TW, XF_CN}};
    bool kr = (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0x3131 && c <= 0x318E) || (c >= 0x1100 && c <= 0x11FF);
    int pref = kr ? 3 : im_lang == IM_ZH_PY ? 1 : im_lang == IM_ZH_ZY || im_lang == IM_ZH_CJ ? 2 : 0;
    u8 h = c & 0xFF;
    if (cc[h] == c && cp[h] == pref + 1) return cf[h];
    int f = F_SYS;
    if (!sys_has(c))
        for (int k = 0; k < XF_N; k++) {
            int x = ORD[pref][k];
            if (x != xf_system() && xf_glyph(x, c) >= 0) { f = 1 + x; break; }
        }
    cc[h] = c, cf[h] = f, cp[h] = pref + 1;
    return f;
}
/* A syllable the console's font lacks (it has the 2350 of KS X 1001): the stock keyboard writes it as the part it can show and
 * the rest as a jamo, 닏 -> 니ㄷ (typing 니다 passes through it). out[] gets 1-4 units. */
static size_t syl_split(u16 c, u16 out[4]) {
    out[0] = c;
    if (c < 0xAC00 || c > 0xD7A3 || font_for(c) != F_SYS || sys_has(c)) return 1;
    /* final -> first / second half as finals (ㄺ = ㄹ + ㄱ), and finals / initials as jamo */
    static const u8 T1[28] = {0, 1, 2, 1, 4, 4, 4, 7, 8, 8, 8, 8, 8, 8, 8, 8, 16, 17, 17, 19, 20, 21, 22, 23, 24, 25, 26, 27};
    static const u8 T2[28] = {[3] = 19, [5] = 22, [6] = 27, [9] = 1, [10] = 16, [11] = 17, [12] = 19, [13] = 25, [14] = 26, [15] = 27, [18] = 19};
    static const u16 JT[28] = {0, 0x3131, 0x3132, 0, 0x3134, 0, 0, 0x3137, 0x3139, 0, 0, 0, 0, 0, 0, 0, 0x3141, 0x3142, 0,
                               0x3145, 0x3146, 0x3147, 0x3148, 0x314A, 0x314B, 0x314C, 0x314D, 0x314E};
    static const u16 JL[19] = {0x3131, 0x3132, 0x3134, 0x3137, 0x3138, 0x3139, 0x3141, 0x3142, 0x3143, 0x3145, 0x3146, 0x3147,
                               0x3148, 0x3149, 0x314A, 0x314B, 0x314C, 0x314D, 0x314E};
    int i = c - 0xAC00, l = i / 588, v = i % 588 / 28, t = i % 28;
    u16 lv = c - t;
    if (T2[t] && sys_has(lv + T1[t])) { out[0] = lv + T1[t]; out[1] = JT[T2[t]]; return 2; }   /* 닑 -> 닐ㄱ */
    size_t n = 0;
    if (sys_has(lv)) out[n++] = lv;
    else { out[n++] = JL[l]; out[n++] = 0x314F + v; }
    if (t) out[n++] = JT[T1[t]];
    if (T2[t] && n < 4) out[n++] = JT[T2[t]];
    return n;
}
static int lang_list[IM_COUNT], nlang;
static int kt = -1;                      /* loaded keytop kind */
static int key_tidx[64];                 /* T_key_NN pane index per key */
/* Tabs at the bottom. Stock has four on US and European consoles (tabs4); ours shows the first and the third elsewhere,
 * where the other boards are languages of the globe key. */
enum { TAB_ABC, TAB_MORE, TAB_SYM, TAB_PHONE };
static int tab;
static bool tabs4;
#define sym_tab (tab != TAB_ABC)         /* a tab without languages and candidates */
static int mt_key, mt_i;                 /* phone tab: the key tapped last and the position in its letters, valid while run_len */
static bool mt_num;                      /* phone tab: [123] */
static int punct_i = -1;                 /* 천지인 .,?! key: position in its cycle while tapped in a row (the mark is before the cursor) */
static int page, caps, shift, nbuttons = 2;
static int pressed_pane = -1;            /* pane under the finger (for the pressed look) */
static Layout *pressed_lyt;

#define MAXTEXT 2048
static u16 text[MAXTEXT];
static size_t text_len, cursor, max_len = 256;
static u16 klab[64][12];
static u8 klen[64];
static u32 kcode[64];
static ime_cand_list cands;
/* Units before the cursor typed on the Korean QWERTY board since the last end of input. The stock keyboard keeps the whole run
 * underlined, and Enter active, until Enter / Space / another board or the cursor keys end it; ours commits by syllable. */
static size_t run_len;
static void flush_ime(void);
static size_t ncand, cand_first;
static u16 dlg_msg[256];
static size_t dlg_len;
static int dlg_frames;

static void insert_u16(const u16 *s, size_t n) {
    n = u16_fit(s, n, max_len > text_len ? max_len - text_len : 0);   /* never half a surrogate pair at the limit */
    for (size_t i = 0; i < n; i++) {
        memmove(text + cursor + 1, text + cursor, (text_len - cursor) * 2);
        text[cursor++] = s[i];
        text_len++;
    }
}
/* ケータイ board in katakana (its [かな] key, then shown as [カナ]): the engine writes hiragana */
static bool cell_kata(void) { return im == IM_JA_CELL && shift; }
static void to_kata(u16 *s, size_t n) {
    for (size_t i = 0; i < n; i++) if ((s[i] >= 0x3041 && s[i] <= 0x3096) || s[i] == 0x309D || s[i] == 0x309E) s[i] += 0x60;
}
static void take_commit(void) {
    u16 tmp[IME_COMMIT_MAX];
    size_t n = ime_take_commit(&ime, tmp, IME_COMMIT_MAX);
    if (cell_kata()) to_kata(tmp, n);
    for (size_t i = 0; i < n; i++) {
        u16 sp[4];
        size_t k = syl_split(tmp[i], sp);   /* the caller could not show it either */
        if (k > 1) insert_u16(sp, k);
        else {
            size_t j = i + 1;
            while (j < n && !(tmp[j] >= 0xAC00 && tmp[j] <= 0xD7A3)) j++;   /* surrogate pairs stay together */
            insert_u16(tmp + i, j - i);
            i = j - 1;
        }
    }
}
static void flush_ime(void) { imefull_flush(&ime, take_commit); take_commit(); run_len = 0; }
static ime_ctx cand_scratch;   /* copy of the engine for a candidate preview (plain struct, dictionaries are shared) */
static void refresh_cands(void) {
    ncand = cand_first = 0;
    if (!ext_ok() || !ime_candidates || cell_kata()) return;   /* stock: no conversion in katakana */
    /* ime_candidates() also ends a pending romaji / multi-tap.  While a ケータイ multi-tap is pending, the stock
     * keyboard already lists candidates for the reading shown, so ask a copy: the list is the one the engine itself
     * gives once the tap ends, and ime_cand_select() on the engine ends the tap and consumes the same reading. */
    switch (ui_cands_source(pred_on, ime.reading_len, ime.romaji_len, ime.tap_key)) {
    case UI_CANDS_LIVE: ncand = ime_candidates(&ime, &cands); break;
    case UI_CANDS_PREVIEW: cand_scratch = ime; ncand = ime_candidates(&cand_scratch, &cands); break;
    default: break;
    }
}

/* ---------------- config (sdmc:/3ds/ukbd/config.ini) ---------------- */
static int cfg_found;
static void load_config(void) {
    nlang = 0;
    char line[256] = "";
    char langs[200] = "ko,ja,zh_py,zh_zy,zh_cj,ru,eu,ko_cji,ja_50,ja_cell,ja_kata", def[32] = "";
    if (region == CFG_REGION_JPN) strcpy(langs, "ja,ja_50,ja_cell,ja_kata,ko,ko_cji,zh_py,zh_zy,zh_cj,ru,eu");
    else if (region == CFG_REGION_CHN) strcpy(langs, "zh_py,zh_zy,zh_cj,ko,ko_cji,ja,ja_50,ja_cell,ja_kata,ru,eu");
    else if (region == CFG_REGION_TWN) strcpy(langs, "zh_zy,zh_cj,zh_py,ko,ko_cji,ja,ja_50,ja_cell,ja_kata,ru,eu");
    else if (region == CFG_REGION_USA || region == CFG_REGION_EUR || region == CFG_REGION_AUS)
        strcpy(langs, "eu,ru,ko,ko_cji,ja,ja_50,ja_cell,ja_kata,zh_py,zh_zy,zh_cj");
    FILE *f = fopen("sdmc:/3ds/ukbd/config.ini", "r");
    cfg_found = f != NULL;
    if (f) {
        while (fgets(line, sizeof line, f)) {
            char *nl = strpbrk(line, "\r\n");
            if (nl) *nl = 0;
            char *ln = line;   /* Notepad "UTF-8 (BOM)" files start with EF BB BF; also allow leading/trailing blanks */
            if ((unsigned char)ln[0] == 0xEF && (unsigned char)ln[1] == 0xBB && (unsigned char)ln[2] == 0xBF) ln += 3;
            while (*ln == ' ' || *ln == '	') ln++;
            for (char *e = ln + strlen(ln); e > ln && (e[-1] == ' ' || e[-1] == '	'); ) *--e = 0;
            if (!strncmp(ln, "languages=", 10)) snprintf(langs, sizeof langs, "%s", ln + 10);
            else if (!strncmp(ln, "default=", 8)) { char *v = ln + 8; while (*v == ' ') v++; snprintf(def, sizeof def, "%s", v); }
            else if (!strncmp(ln, "sound", 5) && strchr(ln, '=')) {   /* sound=0|1, sound_<action>=name[,name...] (snd.c) */
                char *eq = strchr(ln, '=');
                *eq = 0;
                for (char *e = eq; e > ln && (e[-1] == ' ' || e[-1] == '	'); ) *--e = 0;
                char *v = eq + 1;
                while (*v == ' ') v++;
                snd_config(ln, v);
            }
        }
        fclose(f);
    }
    char *save, *tok = strtok_r(langs, ", ", &save);
    while (tok) {
        for (int i = 0; i < IM_COUNT; i++)
            if (i != IM_EN && !strcmp(IMS[i].id, tok) && im_usable(i)) {
                bool dup = false;
                for (int k = 0; k < nlang; k++) dup |= lang_list[k] == i;
                if (!dup) lang_list[nlang++] = i;
            }
        tok = strtok_r(NULL, ", ", &save);
    }
    if (!nlang) lang_list[nlang++] = IM_KO;
    im_lang = lang_list[0];
    im = (region == CFG_REGION_USA || region == CFG_REGION_EUR || region == CFG_REGION_AUS) ? IM_EN : im_lang;
    for (int i = 0; i < IM_COUNT; i++)
        if (def[0] && !strcmp(IMS[i].id, def) && im_usable(i)) { im = i; if (i != IM_EN) im_lang = i; }
}

/* ---------------- layouts per mode ---------------- */
static const char *const KT_ARC[] = {"romfs:/swkbd_qwerty_LZ.bin", "romfs:/swkbd_cell_LZ.bin", "romfs:/swkbd_kana_LZ.bin",
                                     "romfs:/swkbd_grid_LZ.bin", "romfs:/swkbd_tenkey_LZ.bin", "romfs:/swkbd_cell_LZ.bin"};
/* the same board has another name in other regions (lyt_unify) */
static const char *const KT_NAME[][4] = {{"Keytop_qwerty_cn", "Keytop_qwerty", "Keytop_qwerty_tw"}, {"Keytop_cellphone"},
                                         {"Keytop_50on", "Keytop_50on_cn"}, {"Keytop_grid", "Keytop_grid_cn", "Keytop_grid_tw"},
                                         {"Keytop_numeric"}, {"Keytop_cellphone"}};
static const char *const MODE_NAME[] = {"KeytopModeSelect_2p", "KeytopModeSelect_2p_TW", "KeytopModeSelect_3p", "KeytopModeSelect", NULL};

static bool relayout;   /* a fresh L_key has none of the states set by prepare_keytop yet */
static void load_keytop(int k) {
    dbg("load_keytop %d (cur %d)", k, kt);
    if (kt == k) return;
    if (kt >= 0) { dbg("free old"); lyt_free(&L_key); dbg("freed lyt"); lanim_free(&A_key_sel); lanim_free(&A_key_in); lanim_free(&A_key_tog); dbg("freed anims"); }
    LArc a;
    char n[48];
    kt = -1;
    relayout = true;
    if (larc_open(&a, KT_ARC[k])) {
        dbg("arc opened %s", KT_ARC[k]);
        const char *stem = larc_pick(&a, KT_NAME[k]);
        snprintf(n, sizeof n, "%s.bclyt", stem);
        if (lyt_load(&L_key, &a, n)) { kt = k; lyt_unify(&L_key, stem); }
        dbg("lyt_load -> kt=%d", kt);
        snprintf(n, sizeof n, "%s_n0s1.bclan", stem);
        if (lanim_load(&A_key_sel, &a, n)) lanim_unify(&A_key_sel, stem);
        snprintf(n, sizeof n, "%s_i0.bclan", stem);
        if (lanim_load(&A_key_in, &a, n)) lanim_unify(&A_key_in, stem);
        snprintf(n, sizeof n, "%s_s1t0.bclan", stem);
        if (lanim_load(&A_key_tog, &a, n)) lanim_unify(&A_key_tog, stem);
    }
    larc_close(&a);
    { struct mallinfo mi = mallinfo(); dbg("load_keytop done kt=%d npanes=%d linfree=%lu heapused=%d", kt, kt >= 0 ? L_key.npanes : -1, (unsigned long)linearSpaceFree(), mi.uordblks); }
    pressed_pane = -1;
    pressed_lyt = NULL;
    for (int i = 0; i < 64; i++) {
        char T[16];
        snprintf(T, sizeof T, "T_key_%02d", i);
        key_tidx[i] = kt >= 0 ? lyt_find(&L_key, T) : -1;
    }
}

static bool char_banned(u32 c);
static int cur_kind(void) {
    if (st.type == SWKBD_TYPE_NUMPAD) return KT_NUM;
    if (tab == TAB_PHONE) return KT_PHONE;
    if (sym_tab) return KT_GRID;
    return IMS[im].kind;
}
static int page_first(void) { return tab == TAB_MORE ? more_page : 0; }
static int page_end(void) { return tabs4 && tab != TAB_MORE ? more_page : npages; }
static void page_step(int d) {
    int a = page_first(), n = page_end() - a;
    if (n > 0) page = a + (page - a + d + n) % n;
}
static void set_tab(int t) { tab = t; page = page_first(); caps = shift = 0; mt_num = false; }

/* line i of a stock message with one line per key of the 12-key board */
static const u16 *msg_line(const char *label, int i, u32 *len) {
    u32 n, a = 0;
    const u16 *s = M(label, &n);
    for (; i > 0 && a < n; a++) if (s[a] == '\n') i--;
    u32 e = a;
    while (e < n && s[e] != '\n') e++;
    *len = i ? 0 : e - a;
    return s + a;
}
/* The phone tab's letters of key i (cell_input_alpha, e.g. "abc2"; a space is first on 0), without what the caller forbids */
static int phone_letters(int i, u16 *out, int cap) {
    u32 n;
    int k = 0;
    const u16 *s = msg_line(caps ? "cell_input_alpha_c" : "cell_input_alpha", i, &n);
    for (u32 j = 0; j < n && k < cap; j++) if (!char_banned(s[j])) out[k++] = s[j];
    return k;
}
/* The panes the stock US / European phone board shows in place of the Japanese ones (several touch areas overlap); NULL = no key */
static const char *phone_pane(const char *b) {
    if (!strcasecmp(b, "B_key_09") || !strcasecmp(b, "B_key_JPDaku") || !strcasecmp(b, "B_key_Cps")) return mt_num ? NULL : "B_key_Cps";
    if (!strcasecmp(b, "B_key_11") || !strcasecmp(b, "B_key_Dic")) return NULL;
    if (!strcasecmp(b, "B_key_Ent") || !strcasecmp(b, "B_key_Spc") || !strcasecmp(b, "B_key_EntUSEU")) return st.multiline ? "B_key_EntUSEU" : NULL;
    if (!strcasecmp(b, "B_key_L01") || !strcasecmp(b, "B_key_L02") || !strcasecmp(b, "B_keyUSEU_L01")) return "B_keyUSEU_L01";
    if (!strcasecmp(b, "B_key_L03") || !strcasecmp(b, "B_key_L04") || !strcasecmp(b, "B_keyUSEU_L02")) return "B_keyUSEU_L02";
    if (!strcasecmp(b, "B_key_Ret") && !run_len) return NULL;
    return b;
}

/* The stock labels of the other alphabet are Hangul only on Korean consoles (romaji on Japanese ones, zhuyin on Taiwanese ones),
 * and "ru" is Cangjie in Taiwan: use them only if they are letters of the language asked for. */
static bool msg_fits(int i, const u16 *s, u32 n) {
    u16 lo = i == IM_KO ? 0x3131 : i == IM_RU ? 0x0400 : 0, hi = i == IM_KO ? 0x318E : 0x04FF;
    if (!lo) return true;
    for (u32 k = 0; k < n; k++) if (s[k] >= lo && s[k] <= hi) return true;
    return false;
}

/* fill klab/kcode for the current keytop */
static void build_keys(void) {
    memset(klen, 0, sizeof klen);
    memset(kcode, 0, sizeof kcode);
    int k = cur_kind();
    if (k == KT_QWERTY) {
        const IMDef *d = &IMS[im];
        int v = shift ? 2 : caps ? 1 : 0;
        u16 lab[64], code[64];
        u32 n = 0;
        if (d->msgq[v]) {
            const u16 *s = M(d->msgq[v], &n);
            if (n >= 45 && msg_fits(im, s, n)) memcpy(lab, s, 45 * 2);
            else n = 0;
        }
        if (n < 45) n = u8_to_u16(d->q[v] ? d->q[v] : EN_N, lab, 64);
        size_t cn = d->code ? u8_to_u16(v == 2 ? EN_S : (v ? EN_C : EN_N), code, 64) : 0;
        for (int i = 0; i < 45 && i < (int)n; i++) {
            klab[i][0] = lab[i];
            klen[i] = 1;
            kcode[i] = (d->code && v != 2 && i < (int)cn) ? code[i] : lab[i];
        }
    } else if (k == KT_GRID) {
        for (int i = 0; i < GRID_KEYS; i++) {
            u16 c = (caps || shift) ? gpage_c[page][i] : gpage[page][i];
            if (c) { klab[i][0] = c; klen[i] = 1; kcode[i] = c; }
        }
    } else if (k == KT_PHONE) {
        for (int i = 0; i < 11; i++) {
            u32 n;
            const u16 *s = msg_line(mt_num ? "cell_keytop_number" : caps ? "cell_keytop_alpha_c" : "cell_keytop_alpha", i, &n);
            if (n > 12) n = 12;
            memcpy(klab[i], s, n * 2);
            klen[i] = n;
            kcode[i] = n ? (mt_num ? s[0] : (u32)(i + 1)) : 0;
        }
    } else if (k == KT_CELL) {
        dbg("build cell");
        static const int pad_of_idx[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 0, 11}; /* idx 9 = *, 10 = 0, 11 = # */
        for (int i = 0; i < 12; i++) {
            int pk = pad_of_idx[i];
            const u16 *s = NULL;
            /* 천지인 key caps as on Samsung phones: two jamo (ㄱㅋ), the cycle still reaches ㄲ */
            if (im == IM_KO_CJI) s = ime_keypad_key_label ? ime_keypad_key_label(&ime, pk)
                                     : ime_keypad_key_jamo ? ime_keypad_key_jamo(&ime, pk) : NULL;
            if (im == IM_JA_CELL && ime_ja_toggle_key_kana) s = ime_ja_toggle_key_kana(pk);
            int n = 0;
            while (s && s[n] && n < 4) { klab[i][n] = s[n]; n++; }
            if (cell_kata()) to_kata(klab[i], n);
            klen[i] = n;
            kcode[i] = pk == 10 ? IME_KEY_PAD_STAR : pk == 11 ? IME_KEY_PAD_HASH : IME_KEY_PAD(pk);
        }
        if (im == IM_KO_CJI) {                  /* * = .,?! (left of ㅇㅁ), # = Space (right of it), see cji_layout */
            static const u16 punct_lab[] = {'.', ',', '?', '!'};
            memcpy(klab[9], punct_lab, sizeof punct_lab);
            klen[9] = 4;
            u32 n;
            const u16 *s = M("qwerty_space", &n);   /* cell_space of the Korean messages reads "Blank" */
            u16 fb[12];
            if (!n || n > 12) { n = u8_to_u16("Space", fb, 12); s = fb; }
            memcpy(klab[11], s, n * 2);
            klen[11] = n;
        }
    } else if (k == KT_50ON) {
        u32 n;
        const u16 *s = M(shift ? "kana50_keytop_k" : "kana50_keytop_h", &n);
        u16 fb[64];
        if (n < 50) {
            n = u8_to_u16(shift ? "ワラヤマハナタサカアヲリユミヒニチシキインルヨムフヌツスクウ、レ！メヘネテセケエ。ロ？モホノトソコオ"
                                : "わらやまはなたさかあをりゆみひにちしきいんるよむふぬつすくう、れ！めへねてせけえ。ろ？もほのとそこお",
                          fb, 64);
            s = fb;
        }
        for (int i = 0; i < 50 && i < (int)n; i++)
            if (s[i] != ' ' && s[i] != 0x3000) { klab[i][0] = s[i]; klen[i] = 1; kcode[i] = s[i]; }
    } else if (k == KT_NUM) {
        for (int i = 0; i < 10; i++) { klab[i][0] = '0' + i; klen[i] = 1; kcode[i] = '0' + i; }
    }
}

/* conversion dictionaries (the engine (ime/) .imd) from sdmc:/3ds/ukbd/dict or sdmc:/3ds/kbd/dict */
static ime_dict dict_main, dict_aux;
static FILE *dict_fp[2];
static const char *dict_name[2];
static void open_dict(int slot, const char *name) {
    ime_dict *d = slot ? &dict_aux : &dict_main;
    if (dict_name[slot] && name && !strcmp(dict_name[slot], name)) { ime_attach_dict(&ime, slot, d); return; }
    ime_attach_dict(&ime, slot, NULL);
    if (dict_fp[slot]) { fclose(dict_fp[slot]); dict_fp[slot] = NULL; }
    dict_name[slot] = NULL;
    if (!name) return;
    static const char *const dirs[] = {"sdmc:/3ds/ukbd/dict/", "sdmc:/3ds/kbd/dict/"};
    char path[96];
    for (int i = 0; i < 2 && !dict_fp[slot]; i++) {
        snprintf(path, sizeof path, "%s%s", dirs[i], name);
        dict_fp[slot] = fopen(path, "rb");
    }
    if (dict_fp[slot] && ime_dict_open_stdio(d, dict_fp[slot]) == 0) { ime_attach_dict(&ime, slot, d); dict_name[slot] = name; }
    else if (dict_fp[slot]) { fclose(dict_fp[slot]); dict_fp[slot] = NULL; }
}
static void attach_dicts(int n) {
    if (!ext_ok() || !ime_attach_dict || !ime_dict_open_stdio) return;
    const char *m = NULL, *x = NULL;
    switch (n) {
    case IM_JA: case IM_JA_50: case IM_JA_CELL: m = "ja_kanji.imd"; break;
    case IM_ZH_PY: m = "zh_pinyin_s.imd"; x = "zh_pinyin_abbr_s.imd"; break;
    case IM_ZH_ZY: m = "zh_zhuyin_t.imd"; break;
    case IM_ZH_CJ: m = "zh_cangjie.imd"; break;
    }
    open_dict(0, m);
    open_dict(1, x);
}

static void set_im(int n) {
    punct_i = -1;
    flush_ime();
    im = n;
    attach_dicts(n);
    if (n != IM_EN) im_lang = n;
    caps = shift = 0;
    imefull_set_mode(&ime, im_engine(n), take_commit);
    refresh_cands();
}
static void cycle_lang(int dir) {
    /* order: English, then the configured languages */
    int seq[IM_COUNT + 1], n = 0, cur = 0;
    seq[n++] = IM_EN;
    for (int i = 0; i < nlang; i++) seq[n++] = lang_list[i];
    for (int i = 0; i < n; i++) if (seq[i] == im) cur = i;
    set_im(seq[(cur + dir + n) % n]);
}
static void next_lang_on_key(void) {
    if (im == IM_EN || nlang < 2) { set_im(im_lang); return; }
    int cur = -1;   /* a mode that is not in the list (천지인 한/영 -> 2-beolsik) continues with the first language */
    for (int i = 0; i < nlang; i++) if (lang_list[i] == im) cur = i;
    set_im(lang_list[(cur + 1) % nlang]);
}

/* ---------------- validation / filter ---------------- */
static void show_msg(const char *label, const char *fallback, int arg) {
    u32 n;
    const u16 *s = M(label, &n);
    u16 b[256];
    if (!n) { n = u8_to_u16(fallback, b, 256); s = b; }
    dlg_len = 0;
    for (u32 i = 0; i < n && dlg_len < 240; i++) {
        if (s[i] == '%' && i + 1 < n && (s[i + 1] == 'd' || s[i + 1] == 'l')) {
            if (s[i + 1] == 'd') { char t[12]; int k = snprintf(t, sizeof t, "%d", arg); for (int j = 0; j < k; j++) dlg_msg[dlg_len++] = t[j]; i++; }
            else { dlg_msg[dlg_len++] = (u16)arg; i += 2; }
        } else dlg_msg[dlg_len++] = s[i];
    }
    dlg_frames = 150;
}

static bool char_banned(u32 c) {
    if ((st.filter_flags & SWKBD_FILTER_AT) && c == '@') return true;
    if ((st.filter_flags & SWKBD_FILTER_PERCENT) && c == '%') return true;
    if ((st.filter_flags & SWKBD_FILTER_BACKSLASH) && c == '\\') return true;
    return false;
}

/* returns true if the text may be submitted */
static bool validate(void) {
    size_t blank = 0, digits = 0;
    for (size_t i = 0; i < text_len; i++) {
        if (text[i] == ' ' || text[i] == 0x3000 || text[i] == '\n') blank++;
        if ((text[i] >= '0' && text[i] <= '9') || (text[i] >= 0xFF10 && text[i] <= 0xFF19)) digits++;
        if (char_banned(text[i])) { show_msg("dlg_banned_char_err", "Character not allowed.\n\"%lc\"", text[i]); return false; }
    }
    switch (st.valid_input) {
    case SWKBD_NOTEMPTY: if (!text_len) return false; break;
    case SWKBD_NOTEMPTY_NOTBLANK: if (!text_len || blank == text_len) return false; break;
    case SWKBD_NOTBLANK: if (text_len && blank == text_len) return false; break;
    case SWKBD_FIXEDLEN: if (text_len != max_len) return false; break;
    default: break;
    }
    if ((st.filter_flags & SWKBD_FILTER_DIGITS) && digits > st.max_digits) {
        if (st.max_digits == 0) show_msg("dlg_no_number", "Numbers cannot be used.", 0);
        else show_msg("dlg_number_err", "Up to %d digits.", st.max_digits);
        return false;
    }
    return true;
}

/* ---------------- callback round trip to the caller ---------------- */
static u8 *shmem;
static NS_APPID caller;
static Handle sig_event, param_event;
/* The caller can cancel us at any time (APT CancelLibraryApplet -> parameter signal 0x0C WAKEUP_CANCEL; 0x0D for "cancel
 * all"). The stock keyboard then closes at once (Azahar log, KOR System Settings jumping to another title with its
 * preloaded keyboard: ReceiveParameter 0x0C -> ReplySleepQuery -> PrepareToCloseLibraryApplet(1,0,0) -> CloseLibraryApplet
 * 0x400). The caller waits for that close, so a keyboard that ignores the signal freezes it (black screens). */
static bool cancelled;
static bool apt_is_cancel(APT_Command c) { return c == APTCMD_WAKEUP_CANCEL || c == APTCMD_WAKEUP_CANCELALL; }
/* Non-blocking: take a pending parameter (if the parameter event fired) and report whether it cancels us. */
static bool poll_cancel(void) {
    if (cancelled) return true;
    if (!param_event || svcWaitSynchronization(param_event, 0) != 0) return false;
    static u8 pb[sizeof(SwkbdState)];
    size_t got = 0;
    NS_APPID s = 0;
    APT_Command c = APTCMD_NONE;
    Handle h = 0;
    if (R_FAILED(APT_ReceiveParameter(APPID_SOFTWARE_KEYBOARD, pb, sizeof pb, &s, &c, &got, &h))) return false;
    if (h) svcCloseHandle(h);
    dbg("apt: parameter while open sender=%lx cmd=%d size=%u", (u32)s, (int)c, (unsigned)got);
    if (apt_is_cancel(c)) cancelled = true;
    return cancelled;
}
/* text + NUL into the caller's shared memory, cut to what fits (st.shared_memory_size comes from the caller); returns units */
static u16 put_text(u8 *mem, u32 size) {
    size_t n = text_len;
    if (size < 2) return 0;
    n = u16_fit(text, n, size / 2 - 1 < 0xFFFF ? size / 2 - 1 : 0xFFFF);   /* never half a surrogate pair */
    memcpy(mem, text, n * 2);
    ((u16 *)mem)[n] = 0;
    return (u16)n;
}
static int run_callback(void) {
    if (!shmem) return SWKBD_CALLBACK_OK;
    st.text_offset = 0;
    st.text_length = put_text(shmem, st.shared_memory_size);
    APT_SendParameter(APPID_SOFTWARE_KEYBOARD, caller, APTCMD_MESSAGE, &st, sizeof st, 0);
    static SwkbdState back;
    for (int i = 0; i < 600; i++) {
        /* the answer comes with the parameter event. Waiting on sig_event here swallowed (auto-reset) a HOME / power /
         * sleep notification that arrived meanwhile: poll_apt_signal then never saw it, a sleep query stayed unanswered */
        if (!param_event || svcWaitSynchronization(param_event, 16 * 1000 * 1000) < 0) svcSleepThread(16 * 1000 * 1000);
        NS_APPID s = 0;
        APT_Command c = APTCMD_NONE;
        size_t got = 0;
        Handle h = 0;
        if (R_FAILED(APT_ReceiveParameter(APPID_SOFTWARE_KEYBOARD, &back, sizeof back, &s, &c, &got, &h))) continue;
        if (h) svcCloseHandle(h);
        if (apt_is_cancel(c)) { cancelled = true; return SWKBD_CALLBACK_OK; }
        if (c == APTCMD_MESSAGE && got >= sizeof back) {
            st.callback_result = back.callback_result;
            memcpy(st.callback_msg, back.callback_msg, sizeof st.callback_msg);
            if (back.callback_result != SWKBD_CALLBACK_OK) {
                dlg_len = 0;
                while (dlg_len < 255 && back.callback_msg[dlg_len]) { dlg_msg[dlg_len] = back.callback_msg[dlg_len]; dlg_len++; }
                dlg_frames = 150;
            }
            return back.callback_result;
        }
    }
    return SWKBD_CALLBACK_OK;
}

/* ---------------- texts & states on the stock layouts ---------------- */
static u16 lab_tab[3][16];
static u8 lab_tab_n[3];

static void set_texts(int nb) {
    u32 n;
    const u16 *s = M("char_type_00", &n);
    lyt_set_text(&L_mode, "T_ktpMode_00", n ? s : u"일반", n ? n : 2);
    s = M("char_type_02", &n);
    lyt_set_text(&L_mode, tabs4 ? "T_ktpMode_02" : "T_ktpMode_01", n ? s : u"기호", n ? n : 2);
    if (tabs4) {
        s = M("char_type_01", &n);
        lyt_set_text(&L_mode, "T_ktpMode_01", s, n);
        static u16 own[16];
        s = M("char_type_03", &n);
        if (phone_own) { s = own; n = u8_to_u16(phone_tab_name, own, 16); }
        lyt_set_text(&L_mode, "T_ktpMode_03", s, n);
    }
    static u16 bt[3][32];
    static const char *defl[3][3] = {{"bottom_1btn_decide", 0, 0}, {"bottom_2btn_cancel", "bottom_2btn_decide", 0},
                                     {"bottom_3btn_cancel", "bottom_3btn_etc", "bottom_3btn_decide"}};
    static const char *pane[3][3] = {{"T_btn_01", 0, 0}, {"T_btn_00", "T_btn_02", 0}, {"T_btn_00", "T_btn_01", "T_btn_02"}};
    static const char *paneB[3][3] = {{"T_btnB_01", 0, 0}, {"T_btnB_00", "T_btnB_02", 0}, {"T_btnB_00", "T_btnB_01", "T_btnB_02"}};
    for (int b = 0; b < nb; b++) {
        size_t len = 0;
        if (st.button_text[b][0]) { while (len < 16 && st.button_text[b][len]) { bt[b][len] = st.button_text[b][len]; len++; } }
        else {
            const u16 *d = M(defl[nb - 1][b], &n);
            len = n < 32 ? n : 32;
            memcpy(bt[b], d, len * 2);
            if (!len) { bt[b][0] = 'O'; bt[b][1] = 'K'; len = 2; }
        }
        lyt_set_text(&L_btn, pane[nb - 1][b], bt[b], len);
        lyt_set_text(&L_btn, paneB[nb - 1][b], bt[b], len);
    }
}



static void set_msg_text(Layout *L, const char *pane, const char *label, const char *fallback, u16 *buf, size_t cap) {
    u32 n;
    const u16 *s = M(label, &n);
    if (n && n < cap) memcpy(buf, s, n * 2);
    else n = u8_to_u16(fallback, buf, cap);
    lyt_set_text(L, pane, buf, n);
}

static bool lang_bar_fits(void);
static size_t lang_label(int i, u16 *t, size_t cap);

/* Both 12-key boards (천지인, ケータイ): the four stock tabs on the left are [this mode][ABC][symbols][globe], so no cell of the
 * board stays empty. 천지인 (user's wishes after the real-hardware tests): the 3 x 4 pad is ㅣㆍㅡ / ㄱㅋ ㄴㄹ ㄷㅌ / ㅂㅍ ㅅㅎ ㅈㅊ /
 * [.,?!] [ㅇㅁ] [Space, also over the bottom right cell], right column Bsp / Ent / next character; no 한/영 key (globe).
 * The wide Space is built from the stock bottom right key: its left end, its plain middle stretched, its right end. */
static const char *const CJI_SPACE[3] = {"P_key_11", "P_key_Dic", "P_key_Ret"};   /* left end, middle, right end; N_key_11 is the key */
static void cji_layout(Layout *L) {
    int key = find_ci(L, "N_key_11"), spc = find_ci(L, "N_key_Spc"), ret = find_ci(L, "N_key_Ret"), ic = find_ci(L, "P_key_RetIcon"),
        t = find_ci(L, "T_key_11"), st_ = find_ci(L, "T_key_Spc"), p[3];
    for (int i = 0; i < 3; i++) if ((p[i] = find_ci(L, CJI_SPACE[i])) < 0) return;
    if (key < 0 || spc < 0 || ret < 0 || ic < 0 || t < 0 || st_ < 0 || spc > ic || key > p[0] || key > p[1] || key > p[2]) return;
    const LPane R = L->panes[p[2]];            /* the stock key: 52 px wide, 70 px right key beside it */
    float end = R.w / 2, x0 = -L->panes[p[0]].w / 2, x1 = L->panes[ret].tx - L->panes[key].tx + R.w / 2;
    for (int i = 0; i < 3; i++) {
        LPane *P = &L->panes[p[i]];
        float u0 = i == 0 ? 0 : 0.5f, u1 = i == 2 ? 1 : 0.5f;
        *P = R;
        memcpy(P->name, L->base_panes[p[i]].name, sizeof P->name);
        P->parent = key;
        P->origin = 4;
        P->w = i == 1 ? x1 - x0 - 2 * end : end;
        P->tx = i == 0 ? x0 + end / 2 : i == 1 ? (x0 + x1) / 2 : x1 - end / 2;
        for (int k = 0; k < 4; k++) P->uv[2 * k] = k & 1 ? u1 : u0;
    }
    L->panes[t].tx = (x0 + x1) / 2 + L->panes[st_].tx;
    L->panes[t].ty = L->panes[st_].ty;
    L->panes[t].fw = L->panes[st_].fw;
    L->panes[t].fh = L->panes[st_].fh;
    L->panes[ic].parent = spc;                 /* → moves into the old Space key */
}
static void cji_space_pressed(Layout *L, const LAnim *A) {   /* after the key's own animation */
    int r = find_ci(L, CJI_SPACE[2]), t = find_ci(L, "T_key_11");
    lyt_anim(L, A, find_ci(L, "N_key_11"), -1);              /* the picture shared by the three parts */
    for (int i = 0; i < 2; i++) { int p = find_ci(L, CJI_SPACE[i]); if (p >= 0 && r >= 0) memcpy(L->panes[p].vc, L->panes[r].vc, sizeof L->panes[p].vc); }
    if (t < 0) return;
    float x = L->panes[t].tx, y = L->panes[t].ty;
    lyt_anim_as(L, A, t, -1, "T_key_Spc", L->panes[t].name);
    L->panes[t].tx = x + 1; L->panes[t].ty = y - 1;          /* pressed labels move 1 px, as all the others */
}
static const char *cji_key(const char *s) {   /* touched key -> what it does on the 천지인 board */
    if (cur_kind() != KT_CELL || im != IM_KO_CJI) return s;
    return !strcasecmp(s, "key_11") || !strcasecmp(s, "key_Ret") ? "key_Spc" : !strcasecmp(s, "key_Spc") ? "key_Ret"
         : !strcasecmp(s, "key_09") ? "key_11" /* .,?! */ : s;
}

/* 50-sound board: the stock one has no language key. [かな][カナ] become one [カナ] key (lit = katakana, as Caps) and the
 * globe key in the bottom left corner. */
static void kana_layout(Layout *L) {
    static u16 lab[4];
    lyt_set_text(L, "T_key_hira", lab, u8_to_u16("カナ", lab, 4));
    lyt_set_text(L, "T_key_kata", lab, 0);   /* draw_lang_globe */
}

static void prepare_keytop(void) {
    dbg("prepare_keytop kt=%d", kt);
    Layout *L = &L_key;
    lyt_reset(L);
    if (kt == KT_CELL && im == IM_KO_CJI) cji_layout(L);   /* stock 12-key board */
    char T[24];
    for (int i = 0; i < 64; i++) {
        snprintf(T, sizeof T, "T_key_%02d", i);
        int t = lyt_find(L, T);
        if (t < 0) continue;
        L->otext[t] = klab[i];
        L->olen[t] = klen[i];
    }
    static u16 lab_space[16], lab_caps[16], lab_shift[16];
    if (kt == KT_QWERTY) {
        set_msg_text(L, "T_key_Spc", "qwerty_space", "Space", lab_space, 16);
        set_msg_text(L, "T_Key_Cps", "qwerty_caps", "Caps", lab_caps, 16);
        set_msg_text(L, "T_Key_Sft", "qwerty_shift", "Shift", lab_shift, 16);
        lyt_set_vis(L, "T_key_Tra", 0);
        lyt_set_vis(L, "N_dictionary", 0);
        lyt_set_vis(L, "P_Key_BspIconJP", 0);
        lyt_set_vis(L, "T_key_BspJP", 0);
        lyt_set_vis(L, "P_key_CpsIcon", 0);
        lyt_set_vis(L, "P_key_SftIcon", 0);
        lyt_set_vis(L, "N_romanKey_02", 0);
        /* language keys: [A/영] [current language] */
        u32 n;
        const u16 *s = M("qwerty_eiji", &n);
        if (n && n < 16) { memcpy(lab_tab[0], s, n * 2); lab_tab_n[0] = n; }
        else lab_tab_n[0] = u8_to_u16("ABC", lab_tab[0], 16);
        lab_tab_n[1] = u8_to_u16(IMS[im_lang].tab, lab_tab[1], 16);
        lyt_set_text(L, "T_romanKey_01", lab_tab[0], lab_tab_n[0]);
        /* one language: stock look [영][한]; more: globe icon drawn instead of the label (cycles) */
        lyt_set_text(L, "T_romanKey_00", lab_tab[1], nlang < 2 ? lab_tab_n[1] : 0);
        if (nlang >= 2 && !lang_bar_fits()) {   /* no room to list the languages: show the current one on Space */
            u32 sn;
            const u16 *sp = M("qwerty_space", &sn);
            size_t k = 0;
            if (sn && sn < 8) { memcpy(lab_space, sp, sn * 2); k = sn; } else k = u8_to_u16("Space", lab_space, 16);
            lab_space[k++] = ' '; lab_space[k++] = '(';
            k += lang_label(im, lab_space + k, 16 - k - 1);
            if (k < 16) lab_space[k++] = ')';
            lyt_set_text(L, "T_key_Spc", lab_space, k);
        }
    } else if (kt == KT_GRID) {
        set_msg_text(L, "T_key_Spc", "grid_space", "Space", lab_space, 16);
        lyt_set_vis(L, "T_key_Tra", 0);
        lyt_set_vis(L, "P_key_BspJPicon", 0);
        lyt_set_vis(L, "T_key_BspJP", 0);
        static u16 pg[12];
        char b[12];
        snprintf(b, sizeof b, "%d/%d", page - page_first() + 1, page_end() - page_first());
        lyt_set_text(L, "T_page", pg, u8_to_u16(b, pg, 12));
    } else if (kt == KT_PHONE) {   /* as the stock US / European board; [EN] (word prediction) stays greyed, we have none */
        static const char *const hide[] = {"T_key_Tra", "N_key_Ent", "N_key_Spc", "N_keyJPDaku", "N_key_11", "N_key_L01", "N_key_L02",
                                           "N_key_L03", "N_key_L04", "P_Key_BspJPIcon", "T_key_BspJP", "T_key_Dic"};
        for (size_t i = 0; i < sizeof hide / sizeof *hide; i++) lyt_set_vis(L, hide[i], 0);
        lyt_set_vis(L, "N_key_Cps", mt_num ? 0 : -1);
        lyt_set_vis(L, "N_key_09", mt_num ? -1 : 0);
        u32 l4;
        M("cell_l04", &l4);   /* none in Russian: its three keys are Cyrillic, Abc, 123 */
        set_msg_text(L, "T_keyUSEU_L01", l4 ? "cell_l03" : "cell_l02", "Abc", lab_caps, 16);
        set_msg_text(L, "T_keyUSEU_L02", l4 ? "cell_l04" : "cell_l03", "123", lab_shift, 16);
    } else if (kt == KT_CELL) {
        set_msg_text(L, "T_key_Spc", "qwerty_space", "Space", lab_space, 16);
        lyt_set_vis(L, "T_key_Tra", 0);
        lyt_set_vis(L, "N_key_EntUSEU", 0);
        lyt_set_vis(L, "N_keyJPDaku", 0);
        lyt_set_vis(L, "N_key_Cps", 0);
        lyt_set_vis(L, "N_key_Dic", 0);
        lyt_set_vis(L, "P_Key_BspJPIcon", 0);
        lyt_set_vis(L, "T_key_BspJP", 0);
        lab_tab_n[0] = u8_to_u16(im == IM_KO_CJI ? "한" : cell_kata() ? "カナ" : "かな", lab_tab[0], 16);
        lab_tab_n[1] = u8_to_u16("ABC", lab_tab[1], 16);
        lab_tab_n[2] = u8_to_u16(im == IM_KO_CJI ? "!#1" : "☆", lab_tab[2], 16);   /* !#1 as on Korean phones */
        lyt_set_text(L, "T_key_L01", lab_tab[0], lab_tab_n[0]);
        lyt_set_text(L, "T_key_L02", lab_tab[1], lab_tab_n[1]);
        lyt_set_text(L, "T_key_L03", lab_tab[2], lab_tab_n[2]);
        lyt_set_text(L, "T_key_L04", lab_tab[2], 0);   /* draw_lang_globe */
        bool cji = im == IM_KO_CJI;
        lyt_set_vis(L, "T_key_Spc", cji ? 0 : -1);     /* its label is T_key_11 there */
        for (int i = 0; i < 4; i++) { char n[24]; snprintf(n, sizeof n, "N_keyUSEU_L%02d", i); lyt_set_vis(L, n, 0); snprintf(n, sizeof n, "T_keyUSEU_L%02d", i); lyt_set_vis(L, n, 0); }
    } else if (kt == KT_50ON) {
        set_msg_text(L, "T_key_Spc", "kana50_space", "Spc", lab_space, 16);
        lyt_set_vis(L, "T_key_Tra", 0);
        kana_layout(L);
    } else if (kt == KT_NUM) {
        static u16 e1[2], e2[2];
        e1[0] = st.numpad_keys[0];
        e2[0] = st.numpad_keys[1];
        lyt_set_text(L, "T_key_etc01", e1, e1[0] ? 1 : 0);
        lyt_set_text(L, "T_key_etc02", e2, e2[0] ? 1 : 0);
        lyt_set_vis(L, "N_key_etc01", e1[0] ? 1 : 0);
        lyt_set_vis(L, "N_key_etc02", e2[0] ? 1 : 0);
        lyt_set_vis(L, "P_Key_BspJPIc_00", 0);   /* Japanese backspace variant, hidden like the stock board */
        lyt_set_vis(L, "T_key_BspJP_00", 0);
    }
    /* states: inactive enter in single-line mode, toggles and the pressed key */
    dbg("pk: before update");
    lyt_update(L);
    dbg("pk: after update");
    int ent = find_ci(L, kt == KT_PHONE ? "N_key_EntUSEU" : "N_key_Ent");   /* the numpad has no Enter: root -1 would grey the whole board */
    /* single line: stock greys Enter while there is nothing to confirm; with a syllable / reading in progress it is
     * active (pressing it ends the composition, handle_key_pane key_Ent) */
    bool composing = run_len || (ime_composing && ime_composing(&ime));
    if (!st.multiline && ent >= 0 && (!composing || kt == KT_PHONE)) lyt_anim(L, &A_key_in, ent, -1);
    if (kt == KT_QWERTY) {
        lyt_anim(L, &A_key_tog, find_ci(L, im == IM_EN ? "N_romanKey_00" : "N_romanKey_01"), -1);
        if (caps) lyt_anim(L, &A_key_tog, find_ci(L, "N_Key_Cps"), -1);
        if (shift) lyt_anim(L, &A_key_tog, find_ci(L, "N_Key_Sft"), -1);
    } else if (kt == KT_GRID && !page_has_case(page)) lyt_anim(L, &A_key_in, find_ci(L, "N_key_Cps"), -1); /* stock: greyed */
    else if (kt == KT_GRID && (caps || shift)) lyt_anim(L, &A_key_tog, find_ci(L, "N_key_Cps"), -1);
    else if (kt == KT_PHONE) {
        lyt_anim(L, &A_key_tog, find_ci(L, mt_num ? "N_keyUSEU_L02" : "N_keyUSEU_L01"), -1);
        if (caps) lyt_anim(L, &A_key_tog, find_ci(L, "N_key_Cps"), -1);
        if (mt_num) lyt_anim(L, &A_key_in, find_ci(L, "N_key_09"), -1);
        lyt_anim(L, &A_key_in, find_ci(L, "N_key_Dic"), -1);
        if (!run_len) lyt_anim(L, &A_key_in, find_ci(L, "N_key_Ret"), -1);
    }
    else if (kt == KT_CELL) lyt_anim(L, &A_key_tog, find_ci(L, im == IM_EN ? "N_key_L02" : "N_key_L01"), -1);
    else if (kt == KT_50ON && shift) lyt_anim(L, &A_key_tog, find_ci(L, "N_key_hira"), -1);
    if (pressed_lyt == L && pressed_pane >= 0) {
        anim_pressed(L, &A_key_sel, pressed_pane);
        if (kt == KT_CELL && im == IM_KO_CJI && !strcasecmp(L->panes[pressed_pane].name, "N_key_11")) cji_space_pressed(L, &A_key_sel);
    }
    dbg("pk: done");
}

/* The caller's "fixed width" option (folder names, the user name): one box per character, filled ones lighter. */
static bool boxed;
static UiBoxes boxes;
static void prepare_boxes(void) {
    int np = lyt_find(&L_text, "N_textAreaMSC"), used = lyt_find(&L_text, "P_textAreaMSC01"), empty = lyt_find(&L_text, "P_textAreaMSC02");
    if (np < 0 || used < 0 || empty < 0) return;
    u8 col[2][4][4];
    memcpy(col[0], L_text.panes[empty].vc, sizeof col[0]);
    memcpy(col[1], L_text.panes[used].vc, sizeof col[1]);
    L_text.panes[np].sx = L_text.panes[np].sy = boxes.s;
    for (int i = 0; i < 32; i++) {
        char n[20];
        snprintf(n, sizeof n, "T_textAreaMSC%02d", i + 1);
        lyt_set_vis(&L_text, n, 0);   /* the characters: draw_boxed_text() */
        n[0] = 'P';
        int k = lyt_find(&L_text, n);
        if (k < 0) continue;
        LPane *P = &L_text.panes[k];
        P->vis = i < boxes.n;
        P->tx = (boxes.x0 - 160) / boxes.s + 17 * (i % 16);
        P->ty = (30 - boxes.y0) / boxes.s - 24 * (i / 16);
        memcpy(P->vc, col[(size_t)i < text_len], sizeof P->vc);
    }
    lyt_set_vis(&L_text, "T_trans", 0);
}

static void prepare_common(void) {
    lyt_reset(&L_mode);
    lyt_update(&L_mode);
    char tn[16];
    snprintf(tn, sizeof tn, "P_ktpMode_%02d", tabs4 ? tab & 3 : sym_tab);
    lyt_anim(&L_mode, &A_mode, find_ci(&L_mode, tn), -1);
    if (tabs4 && st.type == SWKBD_TYPE_QWERTY)   /* stock: only the first tab then */
        for (int i = 1; i < 4; i++) { snprintf(tn, sizeof tn, "P_ktpMode_%02d", i); lyt_anim(&L_mode, &A_mode_in, find_ci(&L_mode, tn), -1); }
    lyt_reset(&L_btn);
    if (pressed_lyt == &L_btn && pressed_pane >= 0) lyt_anim(&L_btn, &A_btn, pressed_pane, -1);
    lyt_update(&L_btn);   /* after: the pressed button also moves down by 1 px */
    lyt_reset(&L_text);
    if (boxed) prepare_boxes();
    lyt_update(&L_text);
    if (!boxed) {
        lyt_anim(&L_text, &A_text_in, -1, -1);
        lyt_set_vis(&L_text, "T_textArea", 0);
        lyt_set_vis(&L_text, "T_textArea_guide", 0);
        /* stock shows only the dotted rules under lines 1-2 (P_baseLine_03/05); solid 00/02/04 and the top 01 stay hidden */
        static const char *const hide_rule[] = {"P_baseLine_00", "P_baseLine_01", "P_baseLine_02", "P_baseLine_04"};
        for (int i = 0; i < 4; i++) lyt_set_vis(&L_text, hide_rule[i], 0);
    }
    if (have_trans) {
        lyt_reset(&L_trans);
        lyt_update(&L_trans);
        if (!ncand) { lyt_anim(&L_trans, &A_trans_in, lyt_find(&L_trans, "P_transL"), -1); lyt_anim(&L_trans, &A_trans_in, lyt_find(&L_trans, "P_transR"), -1); }
        for (int i = 0; i < 12; i++) { char n[20]; snprintf(n, sizeof n, "T_transArea_%02d", i); lyt_set_vis(&L_trans, n, 0); }
        /* prediction on: the stock tab is green with a white icon (its bclan only has the orange touch
         * state, so the colours are set here: those of the lit tabs in Keytop_*_s1t0) */
        int ti = lyt_find(&L_trans, "P_transOnOff"), ii = lyt_find(&L_trans, "p_transOnOffIcon");
        /* stock symbol tab: no candidate strip, dictionary tab shown off.  -1 = as in the file: the override outlives
         * lyt_reset, so without it the strip stayed hidden after leaving the symbol tab */
        static const char *const strip[] = {"P_transArea", "P_transL", "P_transR"};
        bool off = sym_tab || (im == IM_EN && nlang < 2);   /* English likewise; with more languages the strip holds their buttons */
        for (int i = 0; i < 3; i++) lyt_set_vis(&L_trans, strip[i], off ? 0 : -1);
        if (!off && pred_on && ti >= 0) {
            static const u8 top[4] = {70, 229, 189, 255}, bot[4] = {11, 164, 133, 255};
            LPane *P = &L_trans.panes[ti];
            memcpy(P->vc[0], top, 4); memcpy(P->vc[1], top, 4); memcpy(P->vc[2], bot, 4); memcpy(P->vc[3], bot, 4);
            if (ii >= 0 && L_trans.panes[ii].mat >= 0) {
                LMat *Mi = &L_trans.mats[L_trans.panes[ii].mat];
                memset(Mi->black, 255, 3); memset(Mi->white, 255, 3);
            }
        }
    }
}


/* globe icon (own drawing): ring, meridian ellipse, centre meridian, equator and two latitudes */
static void arc_poly(float cx, float cy, float rx, float ry, float a0, float a1, int seg, float th, u32 col) {
    float px = cx + rx * cosf(a0), py = cy + ry * sinf(a0);
    for (int i = 1; i <= seg; i++) {
        float a = a0 + (a1 - a0) * i / seg, x = cx + rx * cosf(a), y = cy + ry * sinf(a);
        C2D_DrawLine(px, py, col, x, y, col, th, 0.5f);
        px = x; py = y;
    }
}
static void draw_globe(float cx, float cy, float r, u32 col) {
    const float PI2 = 6.2831853f, th = 1.3f;
    arc_poly(cx, cy, r, r, 0, PI2, 20, th, col);
    arc_poly(cx, cy, r * 0.45f, r, 0, PI2, 16, th, col);
    C2D_DrawLine(cx, cy - r, col, cx, cy + r, col, th, 0.5f);
    C2D_DrawLine(cx - r, cy, col, cx + r, cy, col, th, 0.5f);
    for (int k = -1; k <= 1; k += 2) {
        float y = cy + k * r * 0.5f, hw = sqrtf(r * r - (y - cy) * (y - cy));
        C2D_DrawLine(cx - hw, y, col, cx + hw, y, col, th, 0.5f);
    }
}
static void draw_lang_globe(void) {
    if (kt < 0 || st.type == SWKBD_TYPE_NUMPAD || sym_tab) return;
    const char *nm = kt == KT_QWERTY ? "T_romanKey_00" : kt == KT_CELL ? "T_key_L04" : kt == KT_50ON ? "T_key_kata" : NULL;
    if (!nm || (nlang < 2 && kt == KT_QWERTY)) return;
    int i = lyt_find(&L_key, nm);
    if (i < 0) return;
    float x0, y0, x1, y1;
    lyt_rect(&L_key, i, &x0, &y0, &x1, &y1);
    draw_globe((x0 + x1) / 2, (y0 + y1) / 2, 7.0f, C2D_Color32(60, 60, 60, 255));
}

/* 천지인: small digit hints at the top right of the jamo keys (1-9, 0) */
static void draw_cji_marks(void) {
    if (kt != KT_CELL || im != IM_KO_CJI || cur_kind() != KT_CELL) return;
    static const char *const nm[10] = {"P_key_00", "P_key_01", "P_key_02", "P_key_03", "P_key_04", "P_key_05", "P_key_06", "P_key_07", "P_key_08", "P_key_10"};
    for (int i = 0; i < 10; i++) {
        int p = lyt_find(&L_key, nm[i]);
        if (p < 0) continue;
        float x0, y0, x1, y1;
        lyt_rect(&L_key, p, &x0, &y0, &x1, &y1);
        u16 c = i < 9 ? '1' + i : '0';
        float w = text_cb(0, 0, 8.6f, 11, &c, 1, 0, true);
        text_cb(x1 - w - 5, y0 + 1, 8.6f, 11, &c, 1, C2D_Color32(95, 95, 95, 255), false);
    }
}

/* text area: wrapped lines, cursor, preedit */
static unsigned ui_tick;   /* VBlanks since the keyboard opened, drawn or not */
static void draw_boxed_text(void) {
    const UiBoxes *b = &boxes;
    FINF_s *fi = fontGetInfo(NULL);
    /* up to 9 boxes: the font's own size, as stock */
    float fw = b->n < 10 ? fi->width : 15 * b->s, fh = b->n < 10 ? fi->height : 18 * b->s;
    u32 ink = C2D_Color32(30, 30, 30, 255);
    u16 raw[IME_PREEDIT_MAX], pre[4 * IME_PREEDIT_MAX];
    size_t rn = ime_preedit(&ime, raw, IME_PREEDIT_MAX), pn = 0;
    if (cell_kata()) to_kata(raw, rn);
    for (size_t i = 0; i < rn; i++) pn += syl_split(raw[i], pre + pn);
    bool secret = st.password_mode != SWKBD_PASSWORD_NONE;
    static const u16 dot = 0x2022;
    for (size_t i = 0; i < text_len && i < (size_t)b->n; i++) {
        size_t n = text[i] >= 0xD800 && text[i] <= 0xDBFF && i + 1 < text_len ? 2 : 1;
        bool hide = secret && !(st.password_mode == SWKBD_PASSWORD_HIDE_DELAY && i + 1 == cursor && !pn);
        const u16 *c = hide ? &dot : &text[i];
        if (hide) n = 1;
        float w = text_cb(0, 0, fw, fh, c, n, 0, true);
        text_cb(ui_box_x(b, i) + (b->pitch - w) / 2, floorf(ui_box_y(b, i) + 3 * b->s + 0.5f), fw, fh, c, n, ink, false);
        if (n == 2) i++;
    }
    int at = cursor < (size_t)b->n ? (int)cursor : b->n;
    int in = at < b->n ? at : b->n - 1;
    float y = ui_box_y(b, in), w = 0, shift = 0;
    if (pn) {   /* the reading lies over the boxes, not divided among them */
        if (secret && st.password_mode == SWKBD_PASSWORD_HIDE) for (size_t i = 0; i < pn; i++) pre[i] = dot;
        w = text_cb(0, 0, fw, fh, pre, pn, 0, true);
        float x = ui_box_x(b, in), top = floorf(y + 3 * b->s + 0.5f), base = top + 18 * b->s, part = floorf(base);
        if (x + w > 314) shift = x + w - 314;   /* a long one ends at the right edge */
        x -= shift;
        float x1 = x + ui_round(w);
        lyt_begin();
        lyt_draw_quad(x, top, x1, ceilf(base), C2D_Color32(249, 255, 233, 200));
        if (part < base) lyt_draw_quad(x, part, x1, part + 1, C2D_Color32(255, 108, 60, (u8)(240 * (part + 1 - base))));
        lyt_draw_quad(x, ceilf(base), x1, ceilf(base + 2 * b->s), C2D_Color32(255, 108, 60, 240));
        lyt_end();
        text_cb(x, top, fw, fh, pre, pn, C2D_Color32(50, 50, 50, 255), false);
    }
    if (ui_cursor_shown(ui_tick, 0)) {
        float cx = ui_box_cursor(b, at, w) - shift;
        lyt_begin();
        lyt_draw_quad(cx, y, cx + 2, y + ui_round(23 * b->s), C2D_Color32(255, 78, 25, 255));
        lyt_end();
    }
}

static void draw_text_area(void) {
    if (boxed) { draw_boxed_text(); return; }
    int ti = lyt_find(&L_text, "T_textArea");
    float fw = 13, fh = 16;
    u32 ink = C2D_Color32(40, 40, 40, 255), hintc = C2D_Color32(168, 168, 168, 255);
    if (ti >= 0) {
        LPane *P = &L_text.panes[ti];
        if (P->fh > 0) { fw = P->fw; fh = P->fh; }
    }
    const float X0 = 20, W = 250, LINE_H = 18, TOP0 = 11;   /* TOP0: fitted to stock pixels */
    const int VIS = 2;
    static u16 disp[MAXTEXT + 4 * IME_PREEDIT_MAX];
    u16 raw[IME_PREEDIT_MAX], pre[4 * IME_PREEDIT_MAX];
    size_t rn = ime_preedit(&ime, raw, IME_PREEDIT_MAX), pn = 0;
    if (cell_kata()) to_kata(raw, rn);
    for (size_t i = 0; i < rn; i++) pn += syl_split(raw[i], pre + pn);
    size_t dn = 0;
    for (size_t i = 0; i < cursor; i++) disp[dn++] = text[i];
    size_t pre_at = dn;
    for (size_t i = 0; i < pn; i++) disp[dn++] = pre[i];
    for (size_t i = cursor; i < text_len; i++) disp[dn++] = text[i];
    size_t cur_at = pre_at + pn;
    if (st.password_mode != SWKBD_PASSWORD_NONE)
        for (size_t i = 0; i < dn; i++) {
            bool last = i + 1 == cur_at && st.password_mode == SWKBD_PASSWORD_HIDE_DELAY;
            if (!last && disp[i] != '\n') disp[i] = 0x2022;
        }
    static size_t ls[256];
    int nl = 0;
    ls[nl++] = 0;
    float x = 0;
    for (size_t i = 0; i < dn && nl < 255; i++) {
        if (disp[i] == '\n') { ls[nl++] = i + 1; x = 0; continue; }
        float w = text_cb(0, 0, fw, fh, &disp[i], 1, 0, true);
        if (x + w > W) { ls[nl++] = i; x = 0; }
        x += w;
    }
    int cl = 0;
    for (int l = 0; l < nl; l++) if (ls[l] <= cur_at) cl = l;
    int first = cl - VIS + 1 > 0 ? cl - VIS + 1 : 0;
    float top0 = TOP0;
    bool hint = dn == 0 && st.hint_text[0];
    if (hint) {
        size_t hn = 0;
        while (hn < 64 && st.hint_text[hn]) hn++;
        text_cb(X0, top0, fw, fh, st.hint_text, hn, hintc, false);
    }
    float cx = X0, cy = top0;
    for (int l = first; l < nl && l < first + VIS; l++) {
        size_t a = ls[l], b = l + 1 < nl ? ls[l + 1] : dn;
        float y = top0 + (l - first) * LINE_H;
        if (cur_at == a) { cx = X0; cy = y; }
        float xx = X0;
        for (size_t i = a; i < b; i++) {
            if (disp[i] == '\n') continue;
            bool inpre = i + run_len >= pre_at && i < pre_at + pn;
            float w = text_cb(xx, y, fw, fh, &disp[i], 1, ink, false);
            if (inpre) {
                lyt_begin();
                lyt_draw_quad(xx, y + fh - 1, xx + w, y + fh, C2D_Color32(255, 78, 25, 170));   /* stock: two rows, the lower one denser */
                lyt_draw_quad(xx, y + fh, xx + w, y + fh + 1, C2D_Color32(255, 78, 25, 200));
                lyt_end();
            }
            if (i + 1 == cur_at) { cx = xx + w; cy = y; }
            xx += w;
        }
    }
    if (ui_cursor_shown(ui_tick, hint)) {
        lyt_begin();
        lyt_draw_quad(cx - UI_CURSOR_W, cy + UI_CURSOR_DY, cx, cy + UI_CURSOR_DY + UI_CURSOR_H, C2D_Color32(255, 78, 25, 255));
        lyt_end();
    }
}

static float cand_x0(void) {
    int ai = lyt_find(&L_trans, "P_transArea");
    float x0 = 6, y0, x1, y1;
    if (ai >= 0) lyt_rect(&L_trans, ai, &x0, &y0, &x1, &y1);
    return x0 + 30 < 56 ? 56 : x0 + 30;   /* right of the dictionary tab */
}

/* language buttons listed in the candidate strip (next to the dictionary tab) while it is empty:
 * [ABC][한][かな]..., touch one to switch directly.  Listed only when every button gets >= LB_MIN px;
 * otherwise the globe key alone cycles (and Space shows the current language). */
#define LB_MIN 30.0f
static int lb_seq[IM_COUNT + 1], lb_n;
/* button label; falls back to Latin when the console's fonts lack a glyph (e.g. hanzi on a KOR unit) */
static size_t lang_label(int i, u16 *t, size_t cap) {
    static const char *const alt[IM_COUNT] = {[IM_ZH_PY] = "PY", [IM_ZH_ZY] = "ZY", [IM_ZH_CJ] = "CJ", [IM_JA] = "JA", [IM_RU] = "RU"};
    size_t n = u8_to_u16(IMS[i].tab, t, cap);
    for (size_t k = 0; k < n; k++) {
        if (alt[i] && font_for(t[k]) == F_SYS && !sys_has(t[k])) return u8_to_u16(alt[i], t, cap);
    }
    return n;
}
static float lb_x[IM_COUNT + 2];
static bool lang_bar_on(void) {
    return have_trans && nlang >= 2 && !ncand && kt >= 0 && st.type != SWKBD_TYPE_NUMPAD && !sym_tab;
}
static void lang_bar_span(float *a, float *b) {
    *a = cand_x0() - 24;
    if (*a < 52) *a = 52;   /* right of the dictionary tab */
    *b = 262;
    int r = lyt_find(&L_trans, "P_transL");
    float x0, y0, x1, y1;
    if (r >= 0) { lyt_rect(&L_trans, r, &x0, &y0, &x1, &y1); if (x0 > *a + 60) *b = x0 - 2; }
}
static bool lang_bar_layout(void) {
    lb_n = 0;
    lb_seq[lb_n++] = IM_EN;
    for (int i = 0; i < nlang; i++) lb_seq[lb_n++] = lang_list[i];
    float a, b, need = 0, w[IM_COUNT + 1];
    lang_bar_span(&a, &b);
    for (int i = 0; i < lb_n; i++) {
        u16 t[16];
        size_t n = lang_label(lb_seq[i], t, 16);
        w[i] = text_cb(0, 0, SMALL_W, SMALL_H, t, n, 0, true) + 10;
        if (w[i] < LB_MIN) w[i] = LB_MIN;
        need += w[i];
    }
    if (need > b - a) return false;
    float extra = (b - a - need) / lb_n, x = a;   /* spread the spare width evenly */
    if (extra > 14) extra = 14;
    for (int i = 0; i < lb_n; i++) { lb_x[i] = x; x += w[i] + extra; }
    lb_x[lb_n] = x;
    return true;
}
static bool lang_bar_fits(void) { return lang_bar_layout(); }
static void draw_lang_bar(void) {
    if (!lang_bar_on() || !lang_bar_layout()) return;
    lyt_begin();
    for (int i = 0; i < lb_n; i++) {
        bool cur = lb_seq[i] == im;
        u32 c = cur ? C2D_Color32(48, 180, 140, 255) : C2D_Color32(70, 86, 80, 255);
        lyt_draw_quad(lb_x[i] + 1, 60, lb_x[i + 1] - 1, 78, c);
    }
    lyt_end();
    for (int i = 0; i < lb_n; i++) {
        u16 t[16];
        size_t n = lang_label(lb_seq[i], t, 16);
        float w = text_cb(0, 0, SMALL_W, SMALL_H, t, n, 0, true);
        text_cb((lb_x[i] + lb_x[i + 1] - w) / 2, 62, SMALL_W, SMALL_H, t, n, C2D_Color32(255, 255, 255, 255), false);
    }
}
static int lang_bar_hit(int px, int py) {
    if (!lang_bar_on() || py < 58 || py >= 80 || !lang_bar_layout()) return -1;
    for (int i = 0; i < lb_n; i++)
        if (px >= lb_x[i] && px < lb_x[i + 1]) return lb_seq[i];
    return -1;
}

/* candidates that fit on the page starting at `first` (the same measuring as draw_candidates) */
static size_t cand_fit(size_t first, void *arg) {
    (void)arg;
    float x = cand_x0(), a, end;
    lang_bar_span(&a, &end);
    size_t i = first;
    for (; i < ncand; i++) {
        u16 b[64];
        size_t n = ime_cand_get(&cands, i, b, 64);
        float w = text_cb(0, 0, 15, 18, b, n, 0, true);
        if (x + w > end) break;
        x += w + 10;
    }
    return i - first;
}
/* -1 = P_transL, +1 = P_transR, 0 = neither */
static int cand_arrow_hit(int px, int py) {
    static const char *const arrow[] = {"P_transL", "P_transR"};
    for (int k = 0; k < 2; k++) {
        int i = lyt_find(&L_trans, arrow[k]);
        float x0, y0, x1, y1;
        if (i < 0) continue;
        lyt_rect(&L_trans, i, &x0, &y0, &x1, &y1);
        if (px >= x0 && px < x1 && py >= y0 && py < y1) return k ? 1 : -1;
    }
    return 0;
}
static void draw_candidates(void) {
    if (!have_trans || !ncand) return;
    float x = cand_x0(), a, end;
    lang_bar_span(&a, &end);   /* stop before the page arrows */
    u32 col = C2D_Color32(255, 255, 255, 255);
    size_t nshow = cand_fit(cand_first, NULL);
    for (size_t i = cand_first; i < cand_first + nshow; i++) {
        u16 b[64];
        size_t n = ime_cand_get(&cands, i, b, 64);
        float w = text_cb(0, 0, 15, 18, b, n, 0, true);
        text_cb(x, 60, 15, 18, b, n, col, false);
        x += w + 10;
    }
}

static void draw_dialog(void) {
    if (dlg_frames <= 0) return;
    dlg_frames--;
    lyt_begin();
    lyt_draw_quad(20, 70, 300, 170, C2D_Color32(250, 250, 245, 245));
    lyt_draw_quad(20, 70, 300, 72, C2D_Color32(200, 120, 60, 255));
    lyt_end();
    float y = 82;
    size_t a = 0;
    for (size_t i = 0; i <= dlg_len; i++)
        if (i == dlg_len || dlg_msg[i] == '\n') {
            float w = text_cb(0, 0, SMALL_W, SMALL_H, dlg_msg + a, i - a, 0, true);
            text_cb(160 - w / 2, y, SMALL_W, SMALL_H, dlg_msg + a, i - a, C2D_Color32(40, 40, 40, 255), false);
            y += 18;
            a = i + 1;
        }
}

/* ---------------- top screen: the caller's own picture ---------------- */
static aptCaptureBufInfo capinfo;
static void *capmem;
#ifndef UKBD_NO_TOP
/* Screen buffers: in the VRAM places the stock keyboard uses, not in our linear heap.
 *  - GSP SaveVramSysArea has copied the caller's screens to the B buffers and shows those, so nothing changes on the
 *    screen until we present; A is filled with the caller's picture before gfxInit presents it: no black frame.
 *  - VRAM outlives us: the last picture stays up until the caller draws again. (Buffers in our heap were on display
 *    while the heap was given back: the screen blinked.)
 *  - The CPU may only READ video memory: the stock exheader maps it read-only (kernel descriptor FF91F000, bit 20 = RO).
 *    A memcpy into it crashed the real O3DS at the first frame (Luma dump: data abort writing 1F1E6008);
 *    Azahar does not check this. Pictures are built in linear memory and the GPU copies them (vram_copy).
 * We close on B: GSP RestoreVramSysArea first puts back the other blocks, then shows the caller's own buffers again. */
#define FB_TOP_A 0x1F1E6000
#define FB_TOP_B 0x1F273000
#define FB_BOT_A 0x1F48F000
#define FB_BOT_B 0x1F4C7800
/* The GPU target, too, only where GSP saves the caller's VRAM (blocks of 512 KB: 3-5 and 7-11; 0-2 and 6 are not saved,
 * and vramAlloc hands out block 0 first: it overwrote whatever the caller kept there). */
#define VRAM_COLOR 0x1F180000
#define VRAM_DEPTH 0x1F380000
#include "capture.h"
static int fb_next = -1;   /* >= 0: gfxInit is asking for its buffers (top, top, bottom, bottom) */
static void vram_copied(void *ev) { LightEvent_Signal((LightEvent *)ev); }
/* linear memory -> video memory by the GPU (w = 240 * 3 bytes per column, both sides contiguous). Waits, but never for ever. */
static void vram_copy(u8 *lin, u8 *vram, u32 size) {
    static LightEvent done;
    LightEvent_Init(&done, RESET_ONESHOT);
    GSPGPU_FlushDataCache(lin, size);
    gspSetEventCallback(GSPGPU_EVENT_PPF, vram_copied, &done, true);
    if (R_SUCCEEDED(GX_TextureCopy((u32 *)lin, GX_BUFFER_DIM(240 * 3 / 16, 0), (u32 *)vram, GX_BUFFER_DIM(240 * 3 / 16, 0), size, 8)))
        LightEvent_WaitTimeout(&done, 100 * 1000 * 1000LL);
    gspSetEventCallback(GSPGPU_EVENT_PPF, NULL, NULL, true);
}
void *__real_linearAlloc(size_t size);
/* the caller's picture (black if it left none and must = true) into the screen buffer fb in video memory */
static bool put_capture(GSPGPU_FramebufferFormat f, u32 off, u32 cols, u8 *fb, int shift, bool must) {
    u32 fmt = f & 7, bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    bool have = capmem && fmt <= 4 && off <= capinfo.size && capinfo.size - off >= 256 * cols * bpp;
    if (!have && !must) return false;
    u32 size = cols * 240 * 3;
    u8 *lin = __real_linearAlloc(size);
    if (!lin) return false;
    if (have) for (u32 x = 0; x < cols; x++) cap_column_bgr8((const u8 *)capmem + off, lin + x * 240 * 3, fmt, x, shift);
    else memset(lin, 0, size);
    vram_copy(lin, fb, size);
    linearFree(lin);
    return true;
}
static bool put_top(u8 *fb, bool darken, bool must) { return put_capture(capinfo.top.format, capinfo.top.leftOffset, 400, fb, darken, must); }
static bool put_bottom(u8 *fb, bool must) { return put_capture(capinfo.bottom.format, capinfo.bottom.leftOffset, 320, fb, 0, must); }
void *__wrap_linearAlloc(size_t size) {   /* Makefile: -Wl,--wrap=linearAlloc */
    static const u32 at[4] = {FB_TOP_A, FB_TOP_B, FB_BOT_A, FB_BOT_B};
    if (fb_next < 0 || fb_next > 3) return __real_linearAlloc(size);
    u8 *fb = (u8 *)at[fb_next];
    if (fb_next == 0) put_top(fb, st.darken_top_screen != 0, true);
    if (fb_next == 2) put_bottom(fb, true);
    fb_next++;
    return fb;
}
/* leave the caller's picture on both screens, in the B buffers */
static void leave_picture(void) {
    static const struct { gfxScreen_t s; u32 b; } scr[2] = {{GFX_TOP, FB_TOP_B}, {GFX_BOTTOM, FB_BOT_B}};
    bool done[2] = {false, false};
    for (int k = 0; k < 2 && !(done[0] && done[1]); k++) {
        for (int i = 0; i < 2; i++) {
            if (done[i]) continue;
            u8 *back = gfxGetFramebuffer(scr[i].s, GFX_LEFT, NULL, NULL);
            done[i] = (u32)back == scr[i].b;
            if (!(i ? put_bottom(back, false) : put_top(back, false, false))) { done[i] = true; continue; }
            gfxScreenSwapBuffers(scr[i].s, false);
        }
        gspWaitForVBlank();
        gspWaitForVBlank();
    }
}
#endif

/* ---------------- open / close animation ----------------
 * Stock ApltFade_D_00 SceneIn / SceneOut (16 frames each, docs/PLAN.md): the keyboard (P_Aplt_00) rises from 48 px
 * below and fades in over the caller's bottom screen (P_App_00), which a black mask darkens from 0 to 140; closing is
 * the reverse. The caller copied its bottom screen into the capture block (8x8 tiles, 256 px columns, see capture.h):
 * it becomes a 512x256 texture here. Keyboard over the picture at alpha a == keyboard drawn opaque, then the picture
 * over it at alpha 1 - a, so the layouts need no alpha of their own. -DUKBD_NO_FADE leaves it out. */
#ifndef UKBD_NO_FADE
#include "capture.h"
#define FADE_DY 48.0f
#define FADE_MASK 140
/* The texture (512x256, up to 512 KB of linear memory in RGBA8) lives only while an animation runs: freed right after
 * the opening, rebuilt for the closing from the capture block, which stays ours (heap, not linear) until exit. No
 * linear memory for it at close: no closing animation. */
static C3D_Tex fade_tex;
static bool fade_ok;
static bool fade_load(void) {
    if (fade_ok) return true;
    if (!capmem) return false;
    static const GPU_TEXCOLOR TF[5] = {GPU_RGBA8, GPU_RGB8, GPU_RGB565, GPU_RGBA5551, GPU_RGBA4};
    u32 fmt = capinfo.bottom.format & 7;
    if (fmt > 4) return false;
    u32 bpp = fmt == GSP_RGBA8_OES ? 4 : fmt == GSP_BGR8_OES ? 3 : 2;
    u32 off = capinfo.bottom.leftOffset;
    if (off > capinfo.size || capinfo.size - off < CAP_BOT_BYTES(bpp)) return false;
    if (!C3D_TexInit(&fade_tex, CAP_TEX_W, CAP_TEX_H, TF[fmt])) return false;
    memset(fade_tex.data, 0, fade_tex.size);
    cap_bottom_to_tex((const u8 *)capmem + off, fade_tex.data, fmt);
    C3D_TexFlush(&fade_tex);
    C3D_TexSetFilter(&fade_tex, GPU_NEAREST, GPU_NEAREST);
    fade_ok = true;
    return true;
}
static void fade_free(void) {
    if (fade_ok) C3D_TexDelete(&fade_tex);
    fade_ok = false;
}
/* rows y0..y1 of the caller's picture, darkened by the mask (0..255) and drawn at alpha a */
static void fade_rows(float y0, float y1, float mask, float a) {
    if (y1 <= y0 || a <= 0) return;
    Tex3DS_SubTexture sub = {320, (u16)(y1 - y0), 0.0f, 1.0f - y0 / CAP_TEX_H, 320.0f / CAP_TEX_W, 1.0f - y1 / CAP_TEX_H};
    C2D_Image img = {&fade_tex, &sub};
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, C2D_Color32f(0, 0, 0, a), mask / 255.0f);
    C2D_DrawImageAt(img, 0, y0, 0.6f, &tint, 1.0f, 1.0f);
}
/* t = 1: keyboard in place; t = 0: keyboard gone. Call before drawing the bottom screen (moves it down) */
static void fade_begin(float t) {
    float dy = FADE_DY * (1.0f - t);
    C2D_ViewReset();
    C2D_ViewTranslate(0, dy);
    lyt_set_offset(dy);
}
/* ... and after: the caller's picture above the keyboard, and over it at alpha 1 - t */
static void fade_end(float t) {
    float dy = FADE_DY * (1.0f - t), mask = FADE_MASK * t;
    C2D_ViewReset();
    lyt_set_offset(0);
    fade_rows(0, dy, mask, 1.0f);
    fade_rows(dy, 240, mask, 1.0f - t);
}
#endif

/* ---------------- key handling ---------------- */
static int result_button = -1;
static bool banned;           /* the caller's filter callback answered SWKBD_CALLBACK_CLOSE */
#ifndef UKBD_CLOSE_FRAMES
#define UKBD_CLOSE_FRAMES 0   /* 24 (0.4 s) was tried for the HOME freeze: no effect */
#endif

static void do_backspace(void) {
    size_t k;
    if (ime_backspace(&ime) == IME_IGNORED && (k = u16_before(text, cursor))) {   /* a surrogate pair goes as a whole */
        memmove(text + cursor - k, text + cursor, (text_len - cursor) * 2);
        cursor -= k;
        text_len -= k;
        run_len = run_len > k ? run_len - k : 0;
    }
    refresh_cands();
}

static void type_code(u32 c) {
    if (char_banned(c)) return;
    size_t before = text_len;
    imefull_key(&ime, c, take_commit);
    take_commit();
    run_len = im == IM_KO && cur_kind() == KT_QWERTY ? run_len + (text_len - before) : 0;
    refresh_cands();
}
static void type_direct(u16 c) {
    flush_ime();
    if (!char_banned(c)) insert_u16(&c, 1);
    refresh_cands();
}

static bool button_submits(int b) { return st.button_submits_text[b] || b == nbuttons - 1; }
static void press_button(int b) {
    flush_ime();
    bool submits = button_submits(b);
    if (submits) {
        if (!validate()) { snd_play(SND_ERROR); return; }
        int cb = (st.filter_flags & SWKBD_FILTER_CALLBACK) ? run_callback() : SWKBD_CALLBACK_OK;
        if (cb == SWKBD_CALLBACK_CONTINUE) { snd_play(SND_ERROR); return; }
        if (cb == SWKBD_CALLBACK_CLOSE) { snd_play(SND_ERROR); banned = true; return; }   /* the main loop shows its message, then closes */
    }
    snd_play(submits ? SND_OK : SND_CANCEL);
    result_button = b;
}

/* A bottom button acts when it is let go on it, as the stock one does (touch sound at touch-down, its own at release). */
static int btn_wait = -1;     /* button index being held, -1 = none */
static int btn_hit, btn_pic;  /* its touch pane and picture in L_btn */

static void reload(void) { load_keytop(cur_kind()); build_keys(); }

/* 천지인 long press (Samsung): holding a jamo key >= CJI_LONG_MS types its digit (ㅣ1 ㆍ2 ㅡ3 / ㄱㅋ4 ㄴㄹ5 ㄷㅌ6 /
 * ㅂㅍ7 ㅅㅎ8 ㅈㅊ9 / ㅇㅁ0, the hints drawn by draw_cji_marks) and ends the syllable being composed; a shorter press is
 * the jamo, so these keys act on release instead of touch-down. */
#ifndef CJI_LONG_MS
#define CJI_LONG_MS 500
#endif
static char lp_name[24];      /* pending key pane ("B_key_NN"), empty = none */
static u64 lp_t0;
static bool key_snd_mute;     /* the key's sound was already played at touch-down (천지인 keys act on release) */
static bool snd_touching;     /* handling a touch-down: the sound has a second half, played when the finger goes up */
static SndAction snd_up = SND_COUNT;
static void key_snd(SndAction a) {
    if (key_snd_mute) return;
    SndAction press = a, release = SND_COUNT;
    if (snd_touching) snd_touch_pair(a, &press, &release);
    snd_play(press);
    snd_up = release;
}
static int cji_digit_key(const char *bname) {   /* digit for a 천지인 jamo key pane, -1 otherwise */
    if (cur_kind() != KT_CELL || im != IM_KO_CJI || strncasecmp(bname, "B_key_", 6)) return -1;
    const char *d = bname + 6;
    if (d[0] < '0' || d[0] > '9' || d[1] < '0' || d[1] > '9' || d[2]) return -1;
    int i = (d[0] - '0') * 10 + (d[1] - '0');
    return i <= 8 ? '1' + i : i == 10 ? '0' : -1;
}

/* s = the key's name without "B_" */
static bool handle_key(const char *s) {
    int kind = cur_kind();
    int punct_prev = punct_i;
    punct_i = -1;
    if (kind == KT_PHONE) {
        int i = !strncasecmp(s, "key_", 4) && s[4] >= '0' && s[4] <= '9' ? atoi(s + 4) : -1;
        if (i >= 0 && i < 64 && kcode[i]) {
            u16 c[24];
            int n = mt_num ? 1 : phone_letters(i, c, 24);
            key_snd(SND_KEY);
            if (mt_num) c[0] = kcode[i];
            if (n <= 0) return true;
            if (!mt_num && run_len && mt_key == i) { do_backspace(); mt_i = (mt_i + 1) % n; } else mt_i = 0;
            size_t before = text_len;
            type_direct(c[mt_i]);
            mt_key = i;
            run_len = !mt_num && text_len > before ? 1 : 0;   /* shown as in progress until -> or another key */
            return true;
        }
        if (!strncasecmp(s, "keyUSEU_L0", 10)) { key_snd(SND_TAB); flush_ime(); mt_num = s[10] == '2'; caps = 0; build_keys(); return true; }
        if (!strcasecmp(s, "key_Ret")) { key_snd(SND_KEY); flush_ime(); return true; }
        if (strcasecmp(s, "key_Bsp")) flush_ime();
    }
    if (!strncasecmp(s, "key_", 4) && s[4] >= '0' && s[4] <= '9') {
        int i = atoi(s + 4);
        if (kind == KT_CELL && im == IM_KO_CJI && i == 11) {
            static const u16 P[] = {'.', ',', '?', '!'};
            key_snd(SND_KEY);
            if (punct_prev >= 0) do_backspace();
            flush_ime();
            if (text_len < max_len) punct_i = (punct_prev + 1) % 4;   /* text full: nothing for the next tap to replace */
            type_direct(P[(punct_prev + 1) % 4]);
            build_keys();
            return true;
        }
        if (i < 64 && kcode[i]) {
            u32 c = kcode[i];
            key_snd(SND_KEY);
            if (kind == KT_QWERTY) {
                type_code(c);
                if (shift) { shift = 0; build_keys(); }
            } else if (kind == KT_GRID || kind == KT_NUM) type_direct((u16)c);
            else if (kind == KT_50ON && im_engine(im) == IME_LATIN) type_direct((u16)c);
            else { type_code(c); if (kind == KT_CELL) build_keys(); }
        }
        return true;
    }
    if (!strcasecmp(s, "key_Bsp")) { key_snd(SND_BACKSPACE); do_backspace(); if (kind == KT_CELL) build_keys(); return true; }
    if (!strcasecmp(s, "key_Ent") || !strcasecmp(s, "key_EntUSEU")) {
        key_snd(SND_ENTER);
        if (run_len || (ime_composing && ime_composing(&ime))) { flush_ime(); refresh_cands(); return true; }
        if (st.multiline) type_direct('\n');
        return true;
    }
    if (!strcasecmp(s, "key_Spc")) {
        if (!ncand && ext_ok() && ime_candidates && !cell_kata() && (ime.reading_len || ime.romaji_len)) ncand = ime_candidates(&ime, &cands);
        if (ncand && ime_cand_select) { key_snd(SND_CONVERT); ime_cand_select(&ime, &cands, 0); take_commit(); refresh_cands(); return true; }
        key_snd(SND_KEY);
        if (im == IM_KO_CJI) { type_code(' '); build_keys(); return true; }  /* Samsung: 1st space ends the syllable */
        bool ja = im == IM_JA || im == IM_JA_50 || im == IM_JA_CELL || im == IM_JA_KATA;
        type_direct(ja && kind != KT_QWERTY && kind != KT_GRID ? 0x3000 : ' ');
        return true;
    }
    if (!strcasecmp(s, "key_Cps")) { key_snd(caps ? SND_TOGGLE_OFF : SND_TOGGLE_ON); caps = !caps; shift = 0; build_keys(); return true; }
    if (!strcasecmp(s, "key_Sft")) { key_snd(shift ? SND_TOGGLE_OFF : SND_TOGGLE_ON); shift = !shift; build_keys(); return true; }
    if (!strcasecmp(s, "romanKey_00")) { key_snd(SND_TAB); if (im != IM_EN) set_im(IM_EN); reload(); return true; }
    if (!strcasecmp(s, "romanKey_01") || !strcasecmp(s, "romanKey_02")) { key_snd(SND_TAB); next_lang_on_key(); reload(); return true; }
    if (!strcasecmp(s, "key_L01") && im == IM_JA_CELL) { key_snd(SND_TAB); flush_ime(); shift = !shift; refresh_cands(); build_keys(); return true; }   /* かな <-> カナ */
    if (!strcasecmp(s, "key_L01")) { key_snd(SND_TAB); return true; }   /* this mode's own tab (lit) */
    if (!strcasecmp(s, "key_L04")) { key_snd(SND_TAB); if (nlang < 2) set_im(IM_EN); else next_lang_on_key(); reload(); return true; }   /* globe */
    if (!strcasecmp(s, "key_L02")) { key_snd(SND_TAB); set_im(IM_EN); reload(); return true; }
    if (!strcasecmp(s, "key_L03")) { key_snd(SND_TAB); flush_ime(); refresh_cands(); set_tab(TAB_SYM); reload(); return true; }
    if (!strcasecmp(s, "key_hira")) { key_snd(shift ? SND_TOGGLE_OFF : SND_TOGGLE_ON); shift = !shift; build_keys(); return true; }   /* kana_layout */
    if (!strcasecmp(s, "key_kata")) { key_snd(SND_TAB); if (nlang < 2) set_im(IM_EN); else next_lang_on_key(); reload(); return true; }
    if (!strcasecmp(s, "key_bar")) { key_snd(SND_KEY); if (im_engine(im) == IME_JA_KANA) type_code(0x30FC); else type_direct(0x30FC); return true; }   /* part of the reading: らーめん */
    if (!strcasecmp(s, "key_dakuten") || !strcasecmp(s, "key_handakuten") || !strcasecmp(s, "key_sutegana")) {
        key_snd(SND_KEY);   /* three keys: ゛ (つ -> づ) ゜ (は -> ぱ) and small kana (つ -> っ) */
        bool sep = im_engine(im) == IME_JA_KANA;
        if (ext_ok()) type_code(sep && !strcasecmp(s, "key_dakuten") ? 0x309B : sep && !strcasecmp(s, "key_handakuten") ? 0x309C : IME_KEY_JA_MODIFY);
        return true;
    }
    if (!strcasecmp(s, "key_Ret")) { key_snd(SND_KEY); if (ext_ok()) { imefull_key(&ime, IME_KEY_NEXT, take_commit); take_commit(); refresh_cands(); } return true; }
    if (!strncasecmp(s, "key_etc", 7)) {
        u16 c = st.numpad_keys[s[8] == '2' ? 1 : 0];
        if (c) { key_snd(SND_KEY); type_direct(c); }
        return true;
    }
    return false;
}

static bool handle_key_pane(const char *bname) { return handle_key(cji_key(bname + 2)); }

/* ---------------- main ---------------- */
/* APT notifications while the keyboard is open (non-blocking). Returns 1 when it must close now (HOME / POWER allowed by
 * the caller, shutdown, order to close; the result is set), 2 after a sleep query or a sleep (handled here), else 0. */
static int poll_apt_signal(void) {
    if (svcWaitSynchronization(sig_event, 0) != 0) return 0;
    APT_Signal sig = APTSIGNAL_NONE;
    if (R_FAILED(APT_InquireNotification(APPID_SOFTWARE_KEYBOARD, &sig))) return 0;
    if (sig == APTSIGNAL_HOMEBUTTON && st.allow_home) { set_result(SWKBD_HOMEPRESSED); return 1; }
    if (sig == APTSIGNAL_POWERBUTTON && st.allow_power) { set_result(SWKBD_POWERPRESSED); return 1; }
    /* Lid closed while typing: never leave the query unanswered (the system would wait for us). Reject like the
     * stock applet does right before closing — nothing to restore on wake-up. If the system sleeps anyway,
     * acknowledge and stop drawing until the wake-up signal (real-hardware behaviour unverified). */
    if (sig == APTSIGNAL_SLEEP_QUERY) APT_ReplySleepQuery(APPID_SOFTWARE_KEYBOARD, APTREPLY_REJECT);
    if (sig == APTSIGNAL_SLEEP_ENTER) {
        APT_ReplySleepNotificationComplete(APPID_SOFTWARE_KEYBOARD);
        for (int t = 0; t < 36000; t++) {   /* <= 1 h, then carry on regardless */
            if (svcWaitSynchronization(sig_event, 100000000LL) != 0) continue;
            APT_Signal s2 = APTSIGNAL_NONE;
            if (R_SUCCEEDED(APT_InquireNotification(APPID_SOFTWARE_KEYBOARD, &s2)) &&
                (s2 == APTSIGNAL_SLEEP_WAKEUP || s2 == APTSIGNAL_SLEEP_CANCEL)) break;
        }
    }
    /* system shutdown / order to close: return at once (as "power pressed") instead of being killed */
    if (sig == APTSIGNAL_SHUTDOWN || sig == APTSIGNAL_ORDERTOCLOSE) { set_result(SWKBD_POWERPRESSED); return 1; }
    return sig == APTSIGNAL_SLEEP_QUERY || sig == APTSIGNAL_SLEEP_ENTER ? 2 : 0;
}

/* one frame of the bottom screen; fade < 1 = opening / closing animation (1 = keyboard fully in) */
#ifdef UKBD_WAITLOG
static u32 n_loops, n_drawn;
static u64 draw_ticks, draw_max;
#endif
static void draw_frame(C3D_RenderTarget *bot, float fade) {
    (void)fade;
    C2D_TextBufClear(tbuf);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
#ifdef UKBD_WAITLOG
    u64 t0 = svcGetSystemTick();
#endif
    xf_frame();
    C2D_TargetClear(bot, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(bot);
#ifndef UKBD_NO_FADE
    if (fade < 1.0f) fade_begin(fade);
#endif
    lyt_draw(&L_bg, text_cb);
    lyt_draw(&L_text, text_cb);
    if (have_trans && st.type != SWKBD_TYPE_NUMPAD) lyt_draw(&L_trans, text_cb);
    if (kt >= 0) lyt_draw(&L_key, text_cb);
    draw_lang_globe();
    draw_cji_marks();
    if (st.type != SWKBD_TYPE_NUMPAD) lyt_draw(&L_mode, text_cb);
    if (have_arw && cur_kind() == KT_GRID) lyt_draw(&L_arw, NULL);
    lyt_draw(&L_btn, text_cb);
    draw_text_area();
    draw_candidates();
    draw_lang_bar();
    draw_dialog();
#ifndef UKBD_NO_FADE
    if (fade < 1.0f) fade_end(fade);
#endif
#ifdef UKBD_ATLASDBG
    { void xf_debug_draw_atlas(void); xf_debug_draw_atlas(); }
#endif
    C3D_FrameEnd(0);
#ifdef UKBD_WAITLOG
    t0 = svcGetSystemTick() - t0;
    draw_ticks += t0;
    if (t0 > draw_max) draw_max = t0;
#endif
}

/* Over an application the stock keyboard's first act is to lower its own thread from the exheader's 0x1C to 0x31 (nn priority
 * 17), just below an application's 0x30: whatever the application still does behind the keyboard goes first. Over the HOME
 * Menu and other applets it stays at 0x1C. Left at 0x1C over System Settings, every frame we drew held up the thread that
 * feeds its music (real O3DS: crackling, gone with this; the emulator's processor is fast enough to hide it).
 * Stock code: 0x1011BC (svcSetThreadPriority) and 0x1013E8 (GetAppletManInfo: active position 0 = application). */
#define PRIO_OVER_APP 0x31
static u8 caller_pos = 0xFF;
static void lower_priority_over_app(void) {
    APT_AppletPos pos = APTPOS_NONE;
    NS_APPID req = 0, menu = 0, act = 0;
    if (R_FAILED(APT_GetAppletManInfo(APTPOS_NONE, &pos, &req, &menu, &act))) return;
    caller_pos = (u8)pos;
    if (caller_pos == APTPOS_APP) svcSetThreadPriority(CUR_THREAD_HANDLE, PRIO_OVER_APP);
}

int main(void) {
    Handle resume = 0, apt_lock = 0;
    u32 corrected = 0;
    APT_AppletAttr attr = aptMakeAppletAttr(APTPOS_APPLIB, false, false);
#ifdef UKBD_START_DELAY_MS
    /* Experiment (sdk-extra2): register later, like the slower-loading stock applet (~0.8 s vs ours ~0.37 s). */
    svcSleepThread((s64)UKBD_START_DELAY_MS * 1000000LL);
#endif
    Result lr = apt_get_lock_handle(5, &corrected, &apt_lock);   /* 5 = auto library, as the stock applet does */
    if (R_SUCCEEDED(lr) && ((corrected & 7) == APTPOS_APPLIB || (corrected & 7) == APTPOS_SYSLIB)) attr = (APT_AppletAttr)corrected;
    lower_priority_over_app();   /* before Initialize, as the stock applet does */
    if (R_FAILED(APT_Initialize(APPID_SOFTWARE_KEYBOARD, attr, &sig_event, &resume))) {
        attr = aptMakeAppletAttr(APTPOS_SYSLIB, false, false);
        if (R_FAILED(APT_Initialize(APPID_SOFTWARE_KEYBOARD, attr, &sig_event, &resume))) svcBreak(USERBREAK_PANIC);
    }
    APT_Enable(attr);
    dbg("apt: lock rc=%lx corrected=%lx attr=%lx", lr, corrected, (u32)attr);
    {   /* Report "ready" as the stock keyboard does. System Settings preloads the keyboard (PreloadLibraryApplet) and waits for
         * it to close on the way out (CancelLibraryApplet). Azahar only stubs these two calls, so nothing showed there; on the
         * real console System Settings stayed on a black screen after leaving it with our keyboard installed. */
        u32 fp[16] = { IPC_MakeHeader(0x17, 1, 0), 0 };   /* id 0, as the stock keyboard sends */
        Result pr = aptSendCommand(fp);
        Result nr = APT_NotifyToWait(APPID_SOFTWARE_KEYBOARD);
        dbg("apt: FinishPreloading rc=%lx NotifyToWait rc=%lx", pr, nr);
    }

    APT_SleepIfShellClosed();
    param_event = resume;   /* APT Initialize hands back (notification event, parameter event) */
    static u8 parambuf[sizeof(SwkbdState)];
    Handle shm = 0, capblk = 0;
    /* Wait for the caller with no time limit: a caller such as System Settings preloads the keyboard
     * (PreloadLibraryApplet) and may start it minutes later or never, cancelling it instead (K11; the old 1200 x 16 ms
     * limit fell through to the UI after ~19 s with an empty state). */
    for (;;) {
        {
            Handle evs[2] = { sig_event, resume };
            s32 idx = -1;
            svcWaitSynchronizationN(&idx, evs, resume ? 2 : 1, false, 100 * 1000 * 1000);
            if (idx == 0) {   /* notifications while idle (preloaded): never leave a sleep query unanswered */
                APT_Signal sig = APTSIGNAL_NONE;
                if (R_SUCCEEDED(APT_InquireNotification(APPID_SOFTWARE_KEYBOARD, &sig))) {
                    dbg("apt: idle notification %d", (int)sig);
                    if (sig == APTSIGNAL_SLEEP_QUERY) APT_ReplySleepQuery(APPID_SOFTWARE_KEYBOARD, APTREPLY_ACCEPT);
                    if (sig == APTSIGNAL_SLEEP_ENTER) APT_ReplySleepNotificationComplete(APPID_SOFTWARE_KEYBOARD);
                }
            }
        }
        size_t got = 0;
        NS_APPID sender = 0;
        Handle h = 0;
        APT_Command cmd = APTCMD_NONE;
        bool glanced_req = false;
#ifdef UKBD_STOCK_APT
        /* the stock keyboard GlanceParameter()s the request and then CancelParameter()s it
         * (check_sender = the caller) instead of ReceiveParameter(). */
        if (R_SUCCEEDED(APT_GlanceParameter(APPID_SOFTWARE_KEYBOARD, parambuf, sizeof parambuf, &sender, &cmd, &got, &h)) &&
            (cmd == APTCMD_REQUEST || cmd == APTCMD_SYSAPPLET_REQUEST)) {
            glanced_req = true;
            bool ok = false;
            Result cr = APT_CancelParameter(sender, 0, &ok);
            dbg("apt: glance+cancel sender=%lx rc=%lx ok=%d", (u32)sender, cr, ok);
        } else if (h) { svcCloseHandle(h); h = 0; }
#endif
        if (!glanced_req &&
            R_FAILED(APT_ReceiveParameter(APPID_SOFTWARE_KEYBOARD, parambuf, sizeof parambuf, &sender, &cmd, &got, &h)))
            continue;
        if (cmd == APTCMD_REQUEST || cmd == APTCMD_SYSAPPLET_REQUEST) {
            if (got >= sizeof capinfo) memcpy(&capinfo, parambuf, sizeof capinfo);
            u32 alloc = (*(u32 *)parambuf + 0xFFF) & ~0xFFF;
#ifdef UKBD_NOCAPBLK
            alloc = 0;
            capmem = NULL;
#else
            capmem = memalign(0x1000, alloc);
#endif
            dbg("capture block %lx", alloc);
#ifdef UKBD_TEST_CAPEXTRA   /* a caller with a larger picture: the HOME Menu in 3D needs 0xE7000 + 0x4B000 */
            { static void *volatile extra; extra = malloc(UKBD_TEST_CAPEXTRA); dbg("extra %p", extra); }
#endif
            Handle blk = 0;
            if (capmem && R_SUCCEEDED(svcCreateMemoryBlock(&blk, (u32)capmem, alloc, MEMPERM_READWRITE, MEMPERM_READWRITE)))
                capblk = blk;
            APT_SendParameter(APPID_SOFTWARE_KEYBOARD, sender, APTCMD_RESPONSE, NULL, 0, capblk);
            if (h) svcCloseHandle(h);
            continue;
        }
        if (cmd == APTCMD_WAKEUP && got >= sizeof st) {
            memcpy(&st, parambuf, sizeof st);
            shm = h;
            caller = sender;
            /* Starting us locked the applet transitions; the applet that was started unlocks them (stock does so right here).
             * Left locked (real O3DS; Azahar only stubs the call): PrepareToCloseLibraryApplet below failed, the
             * HOME button was dead afterwards and the caller hung on a black screen when it wanted to quit. */
            apt_unlock(attr);
            APT_SleepIfShellClosed();
            break;
        }
        if (h) svcCloseHandle(h);
        if (apt_is_cancel(cmd)) {
            dbg("apt: cancelled while waiting sender=%lx cmd=%d", (u32)sender, (int)cmd);
            cancelled = true;
            break;
        }
    }
    if (cancelled) {
        /* Close straight away like the stock keyboard (nothing on screen yet; the state goes back as received). */
        if (capblk) svcCloseHandle(capblk);
        if (capmem) free(capmem);
        set_result(SWKBD_NONE);
        archiveUnmountAll();
        apt_unlock(attr);
        APT_ReplySleepQuery(APPID_SOFTWARE_KEYBOARD, APTREPLY_REJECT);
        apt_prepare_close_wait(false, false);
        leave_memory();
        apt_close_library_applet(&st, sizeof st, 0);
        svcExitProcess();   /* see the normal exit below */
    }
#ifdef UKBD_RECV_CAPINFO
    {
        static u8 cbi[0x40];
        u32 cgot = 0;
        Result cr = apt_receive_capture_buffer_info(cbi, sizeof cbi, &cgot);
        dbg("apt: ReceiveCaptureBufferInfo rc=%lx got=%lu", cr, cgot);
    }
#endif

    dbg("st: type=%d nb=%d valid=%d filt=%lx save=%lx max=%u pred=%d ver=%lx shm=%lx init=%d dict=%d ist=%d ilearn=%d st=%d learn=%d txt=%d len=%u home=%d res=%d",
        st.type, st.num_buttons_m1, st.valid_input, st.filter_flags, st.save_state_flags, st.max_text_len, st.predictive_input, st.version,
        (u32)st.shared_memory_size, st.initial_text_offset, st.dict_offset, st.initial_status_offset, st.initial_learning_offset,
        st.status_offset, st.learning_offset, st.text_offset, st.text_length, st.allow_home, st.result);
    if (shm && st.shared_memory_size) {
        shmem = mappableAlloc(st.shared_memory_size);
        if (shmem && R_FAILED(svcMapMemoryBlock(shm, (u32)shmem, MEMPERM_READWRITE, MEMPERM_READWRITE))) shmem = NULL;
    }
    if (st.max_text_len) max_len = st.max_text_len < MAXTEXT ? st.max_text_len : MAXTEXT;
    if (shmem && st.initial_text_offset >= 0 && (u32)st.initial_text_offset < st.shared_memory_size && !(st.initial_text_offset & 1)) {
        const u16 *init = (const u16 *)(shmem + st.initial_text_offset);
        size_t room = (st.shared_memory_size - (u32)st.initial_text_offset) / 2;   /* never read past the caller's block */
        while (text_len < max_len && text_len < room && init[text_len]) { text[text_len] = init[text_len]; text_len++; }
    }
    cursor = text_len;
    nbuttons = st.num_buttons_m1 >= 0 && st.num_buttons_m1 <= 2 ? st.num_buttons_m1 + 1 : 2;

#ifdef UKBD_NO_TOP
    ukbd_gfx_init_bottom();
#else
    fb_next = 0;
    gfxInitDefault();
    fb_next = -1;
#endif
#ifdef UKBD_GSP02
    { Result ar = GSPGPU_AcquireRight(0); dbg("gsp: second AcquireRight rc=%lx", ar); }
#endif
    hidInit();
    Result rr = romfsInit();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(2048);   /* default 4096: ~0.3 MB of linear memory never used (a full symbol page is < 600 glyphs and lines) */
    C2D_Prepare();
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
#ifndef UKBD_NO_TOP
    {
        C3D_FrameBuf *fb = &bot->frameBuf;
        if (bot->ownsColor) vramFree(fb->colorBuf);
        if (bot->ownsDepth && fb->depthBuf) vramFree(fb->depthBuf);
        fb->colorBuf = (void *)VRAM_COLOR;
        if (fb->depthBuf) fb->depthBuf = (void *)VRAM_DEPTH;
        bot->ownsColor = bot->ownsDepth = false;
    }
#endif
    tbuf = C2D_TextBufNew(4096);
    if (R_SUCCEEDED(cfguInit())) { CFGU_SecureInfoGetRegion(&region); cfguExit(); }
    xf_log = dbg;
    xf_init(region);
    lyt_init_gfx();
    {
        FINF_s *fi = fontGetInfo(NULL);
        dbg("font sys(%d): h=%d w=%d asc=%d lf=%d cell=%dx%d base=%d maxw=%d", xf_system(), fi->height, fi->width, fi->ascent, fi->lineFeed,
            fi->tglp->cellWidth, fi->tglp->cellHeight, fi->tglp->baselinePos, fi->tglp->maxCharWidth);
    }

    dbg("linear heap at physical %08lx", osConvertVirtToPhys((void *)__ctru_linear_heap));

    open_messages();
    LArc a;
    if (larc_open(&a, "romfs:/swkbd_common_LZ.bin")) {
        lyt_load(&L_bg, &a, "BG.bclyt");
        boxed = st.fixed_width && st.max_text_len >= 1 && st.max_text_len <= 32 && lyt_load(&L_text, &a, "TextArea_02.bclyt");
        if (boxed) boxes = ui_boxes(st.max_text_len);
        else {
            lyt_load(&L_text, &a, "TextArea_01.bclyt");
            lanim_load(&A_text_in, &a, "TextArea_01_i0.bclan");
        }
        const char *stem = larc_pick(&a, MODE_NAME);
        char mn[48];
        snprintf(mn, sizeof mn, "%s.bclyt", stem);
        u32 ph, kana;
        M("cell_input_alpha", &ph);
        M("cell_input_hira", &kana);
        tabs4 = !strcmp(stem, "KeytopModeSelect") && ph && !kana;   /* not on Japanese consoles: kana and ケータイ are languages */
        if (tabs4) {   /* stock in every language: "abc" on the second key */
            const u16 *kl = msg_line("cell_keytop_alpha", 1, &ph);
            phone_own = ph < 3 || kl[0] != 'a' || kl[1] != 'b' || kl[2] != 'c';
        }
        if (lyt_load(&L_mode, &a, mn) && !tabs4) lyt_unify(&L_mode, stem);
        snprintf(mn, sizeof mn, "%s_n0s1.bclan", stem);
        if (lanim_load(&A_mode, &a, mn) && !tabs4) lanim_unify(&A_mode, stem);
        snprintf(mn, sizeof mn, "%s_i0.bclan", stem);
        if (tabs4) lanim_load(&A_mode_in, &a, mn);
        static const char *btn[3] = {"Btm1Btn.bclyt", "Btm2Btn.bclyt", "Btm3Btn.bclyt"};
        lyt_load(&L_btn, &a, btn[nbuttons - 1]);
        lanim_load(&A_btn, &a, "Btm3Btn_n0s1.bclan");
        have_arw = lyt_load(&L_arw, &a, "LncArw_00.bclyt");
    }
    larc_close(&a);
    if (larc_open(&a, "romfs:/swkbd_conv_LZ.bin")) { have_trans = lyt_load(&L_trans, &a, "TranslationArea.bclyt"); lanim_load(&A_trans_in, &a, "TranslationArea_i0.bclan"); }
    larc_close(&a);
    dbg("ukbd: romfs=%lx msg=%d bg=%d text=%d mode=%d btn=%d trans=%d", rr, msg.buf != NULL, L_bg.npanes, L_text.npanes,
        L_mode.npanes, L_btn.npanes, have_trans);

    if (heap_waited_ms) dbg("heap: waited %lu ms for the previous keyboard", (unsigned long)heap_waited_ms);
#ifdef UKBD_WAITLOG
    {   /* test build: what the console really had in use when we started, and how long we waited */
        FILE *wf = fopen("sdmc:/3ds/ukbd/wait.log", "a");
        s32 pr = 0;
        svcGetThreadPriority(&pr, CUR_THREAD_HANDLE);
        if (wf) { fprintf(wf, "pos=%d prio=%lx caller=%lx home=%d power=%d used=%lx max=%lx waited=%lu ms\n", caller_pos, (unsigned long)pr, (unsigned long)caller, st.allow_home, st.allow_power, (unsigned long)heap_used0, (unsigned long)heap_max0, (unsigned long)heap_waited_ms); fclose(wf); }
    }
#endif
    load_config();
    build_pages(tabs4);
    if (st.type == SWKBD_TYPE_WESTERN || (st.type == SWKBD_TYPE_QWERTY && IMS[im].kind != KT_QWERTY)) im = IM_EN;
    ime_init(&ime, im_engine(im));
    attach_dicts(im);
    load_keytop(cur_kind());
    build_keys();
    set_texts(nbuttons);
    snd_init(dbg);   /* last: the visible keyboard gets memory first; silent on any failure */

#ifndef UKBD_NO_FADE
    APT_UnlockTransition(0x01);   /* as the stock applet does once it is ready to draw */
    APT_SleepIfShellClosed();
    int open_f = fade_load() ? 0 : FADE_FRAMES;   /* no picture of the caller: no animation */
#endif
    int frames = 0;
    (void)frames;
#ifdef UKBD_WAITLOG
    u32 lin_min = 0xFFFFFFFF;
#endif
    bool closing_home = false;
    while (result_button < 0) {
        if (poll_cancel()) break;
        if (poll_apt_signal() == 1) { closing_home = true; break; }
        hidScanInput();
        u32 down = hidKeysDown(), held = hidKeysHeld();
        touchPosition tp;
        hidTouchRead(&tp);
#ifndef UKBD_NO_FADE
        /* opening: the keyboard is drawn up to FADE_DY px below where it is hit-tested, so take no touch / button until
         * it is in place (APT, HOME and cancel above still work). A touch begun meanwhile never becomes a "down". */
        if (open_f < FADE_FRAMES) down = held = 0;
#endif

        if (banned) {   /* the caller's message stays for dlg_frames or until a touch / button; no more typing */
            if (dlg_frames <= 0 || !dlg_len || down) result_button = 0;
            down = held = 0;
        }

        { static int fc; ++fc;
#ifdef UKBD_DEBUGLOG
          static int autoseq = -1;
          if (autoseq < 0) { FILE *af = fopen("sdmc:/ukbd_autoseq", "r"); autoseq = af != NULL; if (af) fclose(af); }
          if (autoseq && fc > 20 && (fc % 20) == 0 && fc < 20 * 14) {
              dbg("autoseq: switch from im=%d kind=%d", im, cur_kind());
              handle_key_pane(cur_kind() == KT_CELL ? "B_key_L04" : "B_romanKey_01");
              reload();
              dbg("autoseq: now im=%d kind=%d", im, cur_kind());
          }
#endif
        }
        if (down & KEY_TOUCH) {
            int bi;
            dbg("touch %d,%d", tp.px, tp.py);
            pressed_lyt = NULL;
            pressed_pane = -1;
            snd_up = SND_COUNT;
            snd_touching = true;
            if ((bi = lyt_hit(&L_btn, "B_btn", tp.px, tp.py)) >= 0) {
                const char *h = L_btn.panes[bi].name;
                int b = h[strlen(h) - 1] - '0';
                int idx = nbuttons == 1 ? 0 : nbuttons == 2 ? (b == 0 ? 0 : 1) : b;
                char pn[24];
                snprintf(pn, sizeof pn, "P_btn_%02d", b);
                pressed_lyt = &L_btn;
                pressed_pane = btn_pic = lyt_find(&L_btn, pn);
                if (btn_pic >= 0 && L_btn.panes[btn_pic].parent >= 0)   /* P_btnL/C/R_0n: base, shade and both texts */
                    pressed_pane = btn_pic = L_btn.panes[btn_pic].parent;
                btn_wait = idx;
                btn_hit = bi;
                snd_play(SND_TOUCH);
            } else if (st.type != SWKBD_TYPE_NUMPAD && (bi = lyt_hit(&L_mode, "B_ktpMode", tp.px, tp.py)) >= 0) {
                const char *h = L_mode.panes[bi].name;
                int want = h[strlen(h) - 1] - '0';
                if (!tabs4) want = want == 1 ? TAB_SYM : TAB_ABC;
                else if (st.type == SWKBD_TYPE_QWERTY) want = TAB_ABC;
                if (want != tab) { key_snd(SND_TAB); flush_ime(); refresh_cands(); set_tab(want); reload(); }
            } else if (kt >= 0 && (bi = lyt_hit(&L_key, "B_", tp.px, tp.py)) >= 0) {
                char np[24];
                const char *bn = kt == KT_PHONE ? phone_pane(L_key.panes[bi].name) : L_key.panes[bi].name;
                if (bn && kt == KT_PHONE && !strncasecmp(bn, "B_keyUSEU_L", 11))   /* a modified title has both areas over the whole column */
                    bn = tp.py < 134 ? "B_keyUSEU_L01" : "B_keyUSEU_L02";
                snprintf(np, sizeof np, "N_%s", bn ? bn + 2 : "");
                pressed_lyt = &L_key;
                if (cur_kind() == KT_CELL && im == IM_KO_CJI && !strcasecmp(np, "N_key_Ret")) strcpy(np, "N_key_11");   /* wide Space */
                pressed_pane = find_ci(&L_key, np);
                if (cji_digit_key(L_key.panes[bi].name) >= 0) {   /* decided on release / after CJI_LONG_MS */
                    key_snd(SND_KEY);                              /* feedback now, not at release */
                    snprintf(lp_name, sizeof lp_name, "%s", L_key.panes[bi].name);
                    lp_t0 = osGetTime();
                } else if (bn) handle_key_pane(bn);
            } else if (have_arw && cur_kind() == KT_GRID && (bi = lyt_hit(&L_arw, "B_arw", tp.px, tp.py)) >= 0) {
                key_snd(SND_TAB);
                page_step(L_arw.panes[bi].name[5] == 'R' ? 1 : -1);
                build_keys();
            } else if (have_trans && st.type != SWKBD_TYPE_NUMPAD && !sym_tab && tp.py >= 58 && tp.py < 80 && tp.px < 50) {
                key_snd(pred_on ? SND_TOGGLE_OFF : SND_TOGGLE_ON);
                pred_on = !pred_on;   /* dictionary tab: prediction on/off */
                dbg("pred %d", pred_on);
                refresh_cands();
            } else if ((bi = lang_bar_hit(tp.px, tp.py)) >= 0) {
                dbg("lang bar -> %s", IMS[bi].id);
                if (bi != im) { key_snd(SND_TAB); set_im(bi); reload(); }
            } else if (have_trans && ncand && st.type != SWKBD_TYPE_NUMPAD && !sym_tab && tp.py >= 58 && tp.py < 80
                       && (bi = cand_arrow_hit(tp.px, tp.py))) {
                key_snd(SND_TAB);
                cand_first = ui_cand_page(cand_first, ncand, bi, cand_fit, NULL);   /* P_transL/R: page the candidates */
            } else if (have_trans && ncand && tp.py >= 58 && tp.py < 80) {
                float x = cand_x0(), a, end;
                lang_bar_span(&a, &end);
                size_t nshow = cand_fit(cand_first, NULL);
                for (size_t i = cand_first; i < cand_first + nshow; i++) {
                    u16 b[64];
                    size_t n = ime_cand_get(&cands, i, b, 64);
                    float w = text_cb(0, 0, 15, 18, b, n, 0, true);
                    if (tp.px >= x - 5 && tp.px < x + w + 5) { snd_play(SND_CANDIDATE); ime_cand_select(&ime, &cands, i); take_commit(); refresh_cands(); break; }
                    x += w + 10;
                }
            }
            snd_touching = false;
        }
        if (lp_name[0]) {
            int dg = cji_digit_key(lp_name);
            if (dg < 0) lp_name[0] = 0;                      /* board changed meanwhile */
            else if (!(held & KEY_TOUCH)) {                  /* short press: the jamo */
                key_snd_mute = true;                         /* its sound played at touch-down */
                handle_key_pane(lp_name);
                key_snd_mute = false;
                lp_name[0] = 0;
            } else if (osGetTime() - lp_t0 >= CJI_LONG_MS) { /* long press: the digit, syllable in progress committed */
                dbg("cji long press %s -> %c", lp_name, dg);
                punct_i = -1;
                type_direct((u16)dg);
                build_keys();
                lp_name[0] = 0;
            }
        }
        if (btn_wait >= 0 && (held & KEY_TOUCH)) {   /* slid off the button: not pressed while it is outside */
            bool on = lyt_hit(&L_btn, "B_btn", tp.px, tp.py) == btn_hit;
            pressed_lyt = on ? &L_btn : NULL;
            pressed_pane = on ? btn_pic : -1;
        }
        if (!(held & KEY_TOUCH)) {
            bool fire = btn_wait >= 0 && pressed_lyt == &L_btn;
            int b = btn_wait;
            btn_wait = -1;
            if (fire) press_button(b);
            if (!fire || result_button < 0) { pressed_lyt = NULL; pressed_pane = -1; }   /* stays down while closing, as in stock */
            snd_play(snd_up);   /* SND_COUNT = nothing */
            snd_up = SND_COUNT;
        }

        if (st.type != SWKBD_TYPE_NUMPAD) {
            if (down & (KEY_R | KEY_L)) snd_play(SND_TAB);
            if (down & (KEY_R | KEY_L)) {
                int d = down & KEY_R ? 1 : -1;
                if (tab == TAB_PHONE) handle_key(mt_num ? "keyUSEU_L01" : "keyUSEU_L02");
                else if (sym_tab) { page_step(d); build_keys(); }
                else { cycle_lang(d); reload(); }
            }
        }
        if (down & (KEY_B | KEY_DLEFT | KEY_DRIGHT)) punct_i = -1;   /* the mark is gone or no longer before the cursor */
        if (down & KEY_B) { snd_play(SND_BACKSPACE); do_backspace(); }
        if ((down & KEY_Y) && st.type != SWKBD_TYPE_NUMPAD) handle_key("key_Spc");   /* the numpad has no Space */
        if (down & (KEY_DLEFT | KEY_DRIGHT)) snd_play(SND_CURSOR);
        if (down & KEY_DLEFT) { flush_ime(); refresh_cands(); cursor -= u16_before(text, cursor); }
        if (down & KEY_DRIGHT) { flush_ime(); refresh_cands(); cursor += u16_after(text, text_len, cursor); }
        if (down & KEY_START) press_button(nbuttons - 1);
        if ((down & KEY_SELECT) && nbuttons > 1) press_button(0);

        /* re-evaluate layout states only when something visible changed (animations are costly) */
        static int last_sig[12] = {-9};
        int sig[12] = {im, im_lang, caps, shift, tab | mt_num << 4, page, kt, pressed_pane, pressed_lyt == &L_btn, (int)ncand, pred_on,
                       run_len || (ime_composing && ime_composing(&ime))};
        if (relayout || memcmp(sig, last_sig, sizeof sig)) {   /* L and R in one frame: same sig, but a reloaded board */
            relayout = false;
            memcpy(last_sig, sig, sizeof sig);
            prepare_common();
            if (kt >= 0) prepare_keytop();
        }
        for (int i = 0; i < 64 && kt >= 0; i++)
            if (key_tidx[i] >= 0) { L_key.otext[key_tidx[i]] = klab[i]; L_key.olen[key_tidx[i]] = klen[i]; }

        { static int fr; if (fr < 3) dbg("frame %d draw", fr); fr++; }
        float fade = 1.0f;
#ifndef UKBD_NO_FADE
        if (open_f < FADE_FRAMES) fade = fade_curve(open_f++);
#endif
        /* Nothing to show that is not on the screen already: no drawing.  The caller goes on working behind us (System
         * Settings plays its music), and on an old 3DS redrawing 60 times a second left it little processor time.  After the
         * last input everything is still drawn for a while (timed commits), then only when the cursor blinks. */
        static unsigned last_input;
        if (down || held || hidKeysUp() || fade < 1.0f || pressed_lyt || dlg_frames > 0) last_input = ui_tick;
        bool draw = ui_must_draw(ui_tick, last_input);
        if (draw) draw_frame(bot, fade); else gspWaitForVBlank();
        ui_tick++;
#ifdef UKBD_WAITLOG
        n_loops++; n_drawn += draw;
        { u32 lf = linearSpaceFree(); if (lf < lin_min) lin_min = lf; }
#endif
#ifndef UKBD_NO_FADE
        /* opening done: give the texture's linear memory back. This frame did not use it, and its C3D_FrameBegin
         * (SYNCDRAW) waited until the GPU had finished the previous frame, the last one that did. */
        if (open_f >= FADE_FRAMES && fade_ok) fade_free();
#endif
        { static int fe; if (fe < 3) dbg("frame %d end", fe); fe++; }
        frames++;
#ifdef UKBD_SELFTEST
        if (frames == 120) {
            char d[200];
            snprintf(d, sizeof d, "SELFTEST xKR=%d xSTD=%d xCN=%d xTW=%d lin=%lu sdmc=%lx cfg=%d dictfp=%d dict=%s region=%d romfs=%lx msg=%d kt=%d keys=%d bg=%d text=%d mode=%d btn=%d trans=%d ext=%d pages=%d ",
                     xf_state(XF_KR), xf_state(XF_STD), xf_state(XF_CN), xf_state(XF_TW), (unsigned long)linearSpaceFree(), sdmc_rc, cfg_found, dict_fp[0] != NULL, dict_name[0] ? dict_name[0] : "-", region, rr, msg.buf != NULL, kt, L_key.npanes, L_bg.npanes, L_text.npanes, L_mode.npanes, L_btn.npanes,
                     have_trans, ext_ok(), npages);
            u16 du[200];
            size_t dn = u8_to_u16(d, du, 200);
            cursor = 0;
            insert_u16(du, dn);
            cursor = text_len;
            result_button = nbuttons - 1;
        }
#endif
    }

#ifdef UKBD_WAITLOG
    {   /* test build: how much of the two heaps was really needed */
        struct mallinfo mi = mallinfo();
        FILE *wf = fopen("sdmc:/3ds/ukbd/wait.log", "a");
        if (wf) { fprintf(wf, "drawn %lu of %lu frames, cpu per drawn frame avg %lu max %lu us\npeak heap=%x now=%x linear free min=%lx of %lx\n", (unsigned long)n_drawn, (unsigned long)n_loops, (unsigned long)(draw_ticks / (n_drawn ? n_drawn : 1) / 268), (unsigned long)(draw_max / 268), mi.arena, mi.uordblks, (unsigned long)lin_min, (unsigned long)__ctru_linear_heap_size); fclose(wf); }
    }
#endif
#ifndef UKBD_NO_FADE
    /* a button closed us: stock SceneOut (HOME / cancel close at once). fade_load rebuilds the texture freed after the
     * opening; without the memory for it, no animation. HOME / POWER / sleep / cancel during it end it at once, handled
     * as in the main loop. */
    if (!cancelled && !closing_home && fade_load()) {
        if (pressed_lyt != &L_btn) { pressed_lyt = NULL; pressed_pane = -1; }
        prepare_common();
        if (kt >= 0) prepare_keytop();
        for (int f = 0; f < FADE_FRAMES; f++) {
            if (poll_cancel()) break;
            int sg = poll_apt_signal();
            if (sg == 1) closing_home = true;
            if (sg) break;
            draw_frame(bot, 1.0f - fade_curve(f));
        }
    }
    fade_free();
#endif
    if (cancelled) {   /* the caller cancelled us: close at once, no button result */
        dbg("apt: cancelled while open");
        set_result(SWKBD_NONE);
        closing_home = true;
    }
    /* Close only after the stylus and START / SELECT are let go (bottom buttons act on release, START and SELECT do not): otherwise the caller wakes up with the
     * touch or button still held and takes it as its own (Azahar: the HOME Menu opened the folder under [OK] = its [열기]). */
#ifndef UKBD_LATE_RELEASE
    if (!closing_home)
        for (int i = 0; i < 180; i++) { hidScanInput(); if (!(hidKeysHeld() & (KEY_TOUCH | KEY_START | KEY_SELECT))) break; gspWaitForVBlank(); }
#endif
    for (int i = 0; i < UKBD_CLOSE_FRAMES; i++) gspWaitForVBlank();   /* let the release age out of the HID history */
    snd_exit(!closing_home);   /* csnd off and sample buffers freed before the linear heap goes (OK/cancel sound may finish) */

    if (shmem) {
        st.text_offset = 0;
        st.text_length = put_text(shmem, st.shared_memory_size);
        if (!closing_home && !banned && result_button >= 0 && !button_submits(result_button)) {
            st.text_offset = -1;   /* [취소]: no text comes back, as from the stock keyboard (state compared in Azahar) */
            st.text_length = 0;
        }
        svcUnmapMemoryBlock(shm, (u32)shmem);
        mappableFree(shmem);
    }
    if (shm) svcCloseHandle(shm);
    /* The stock keyboard hands back its dictionary-tab state here (0x112 = 1 with the tab on, even when the caller passed
     * 0: the only byte that differed from stock). */
    st.predictive_input = pred_on;
    if (!closing_home) {
        static const SwkbdResult res3[3] = {SWKBD_D2_CLICK0, SWKBD_D2_CLICK1, SWKBD_D2_CLICK2};
        if (banned) set_result(SWKBD_BANNED_INPUT);
        else if (nbuttons == 1) set_result(SWKBD_D0_CLICK);
        else if (nbuttons == 2) set_result(result_button == 0 ? SWKBD_D1_CLICK0 : SWKBD_D1_CLICK1);
        else set_result(res3[result_button]);
    }

    lyt_tex_free_all();
    xf_exit();
    C2D_TextBufDelete(tbuf);
    C2D_Fini();
    C3D_Fini();
#ifndef UKBD_NO_TOP
    leave_picture();
#endif
    romfsExit();
#ifdef UKBD_LATE_RELEASE
    /* tear everything slow down first and wait for the stylus lift only now, so that the release is
     * still in the HID ring (8 samples, ~34 ms) when the HOME Menu wakes up. */
    for (size_t i = 0; i < sizeof dict_fp / sizeof *dict_fp; i++)
        if (dict_fp[i]) { fclose(dict_fp[i]); dict_fp[i] = NULL; }
    archiveUnmountAll();
    if (!closing_home)
        for (int i = 0; i < 3000; i++) { hidScanInput(); if (!(hidKeysHeld() & KEY_TOUCH)) break; svcSleepThread(1000000LL); }
#endif
#ifndef UKBD_NO_HIDEXIT
    hidExit();
#else
    /* libctru's hidExit disables the accelerometer/gyroscope again (Azahar then unschedules
     * the shared update events when the count reaches 0). Leave HID alone on the way out. */
#endif
    gsp_leave_like_stock();
#ifdef UKBD_GFXEXIT
    gfxExit();
#endif
    /* Otherwise like the stock applet: no explicit ReleaseRight — the GPU right goes when the GSP session closes at exit. */

    if (capblk) svcCloseHandle(capblk);
    if (capmem) free(capmem);
    for (size_t i = 0; i < sizeof dict_fp / sizeof *dict_fp; i++)   /* before the SD device goes away (newlib */
        if (dict_fp[i]) { fclose(dict_fp[i]); dict_fp[i] = NULL; }  /* would close them at exit through a NULL devoptab) */
    archiveUnmountAll();
    APT_ReplySleepQuery(APPID_SOFTWARE_KEYBOARD, APTREPLY_REJECT);   /* as the stock applet does right before closing */
    apt_prepare_close_wait(closing_home && st.result == SWKBD_POWERPRESSED, closing_home && st.result == SWKBD_HOMEPRESSED);
    leave_memory();
    /* No handle goes back (stock: 0). The HOME Menu and System Settings do not close one they get; their text block then
     * stayed shared memory, and creating it again for the next keyboard failed (0xE0A01BF5, crash at the second opening). */
    apt_close_library_applet(&st, sizeof st, 0);
#ifdef UKBD_TEST_LINGER_MS
    svcSleepThread((s64)UKBD_TEST_LINGER_MS * 1000000LL);   /* test: the old keyboard is still there when the next one starts */
#endif
    /* Exit at once like the stock applet (Azahar: stock is gone ~0.3-0.7 ms after CloseLibraryApplet, ours took ~9 ms with
     * the libctru teardown): until then our memory counts against a keyboard the caller opens next. Files and the SD are
     * closed above; the kernel frees the handles and the heap. No APT_Finalize: the stock applet does not either, and
     * finalizing here (Azahar: before the HOME Menu had received the close parameter) froze the HOME Menu. */
    svcExitProcess();
}
