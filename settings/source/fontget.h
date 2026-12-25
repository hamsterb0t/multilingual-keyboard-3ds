/* Gets a system font that this console does not have from Nintendo's update server and installs it, unchanged and signed.
 * A font that is there is never replaced or removed, except a Korean font that is not the original one, when the user asks for it. */
#pragma once
#include <3ds.h>

typedef enum { FG_OK, FG_NET, FG_SERVER, FG_INSTALL, FG_SPACE, FG_POWER, FG_LOST } FgResult;
bool fontget_missing(int f);        /* XF_*: the list of titles was read and this font is not in it */
u32 fontget_size(int f);            /* bytes to download */
/* mask: 1 << XF_*. step(percent) is called while it works. *code: what the console or the server answered */
FgResult fontget_install(u32 mask, void (*step)(int percent), Result *code);
bool fontget_kr_replaced(void);     /* the console has the Korean font title, and what was read from it is surely not the original font */
/* Puts the original Korean font over the one that is there. All of it is downloaded and checked first, and the system replaces the
 * title itself: the app never deletes it. FG_OK only when the original can be read afterwards. FG_LOST: the Korean font of the
 * console is missing or damaged now: it must stay on and this be called again (nothing is downloaded then). */
FgResult fontget_restore_kr(void (*step)(int percent), Result *code);
