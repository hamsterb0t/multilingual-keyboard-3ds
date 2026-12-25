/* Gets a system font that this console does not have from Nintendo's update server and installs it, unchanged and signed.
 * A font that is there is never replaced or removed. */
#pragma once
#include <3ds.h>

typedef enum { FG_OK, FG_NET, FG_SERVER, FG_INSTALL, FG_SPACE } FgResult;
bool fontget_missing(int f);        /* XF_*: the list of titles was read and this font is not in it */
u32 fontget_size(int f);            /* bytes to download */
/* mask: 1 << XF_*. step(percent) is called while it works. *code: what the console or the server answered */
FgResult fontget_install(u32 mask, void (*step)(int percent), Result *code);
