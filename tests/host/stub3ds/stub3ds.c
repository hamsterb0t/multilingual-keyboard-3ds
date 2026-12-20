/* No-op definitions for the stub3ds headers so applet/source/lyt.c links on a PC. Texture storage is real heap memory so
 * ASan checks lyt.c's texture copies and catches use of a deleted texture. */
#include "citro2d.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

int stub3ds_quads, stub3ds_attribs, stub3ds_live_tex;
const u8 lyt_shbin[4];
const u32 lyt_shbin_size = sizeof lyt_shbin;

static const u8 BPP[] = {[GPU_RGBA8] = 32, [GPU_RGB8] = 24, [GPU_RGBA5551] = 16, [GPU_RGB565] = 16, [GPU_RGBA4] = 16,
                         [GPU_LA8] = 16, [GPU_HILO8] = 16, [GPU_L8] = 8, [GPU_A8] = 8, [GPU_LA4] = 8, [GPU_L4] = 4,
                         [GPU_A4] = 4, [GPU_ETC1] = 4, [GPU_ETC1A4] = 8};
bool C3D_TexInit(C3D_Tex *t, u16 w, u16 h, GPU_TEXCOLOR fmt) {
    if ((unsigned)fmt >= sizeof BPP || w < 8 || h < 8 || w > 1024 || h > 1024 || (w & (w - 1)) || (h & (h - 1))) return false;
    t->size = (u32)w * h * BPP[fmt] / 8;
    t->data = malloc(t->size);
    if (!t->data) return false;
    t->width = w; t->height = h; t->fmt = fmt;
    stub3ds_live_tex++;
    return true;
}
void C3D_TexDelete(C3D_Tex *t) { free(t->data); stub3ds_live_tex--; }   /* like citro3d: the pointer is left as is */
static void touch(const C3D_Tex *t) { volatile u8 x = ((const u8 *)t->data)[t->size - 1]; (void)x; }
void C3D_TexFlush(C3D_Tex *t) { touch(t); }
void C3D_TexSetFilter(C3D_Tex *t, GPU_TEXTURE_FILTER_PARAM mag, GPU_TEXTURE_FILTER_PARAM min) { (void)mag; (void)min; touch(t); }
void C3D_TexSetWrap(C3D_Tex *t, GPU_TEXTURE_WRAP_PARAM s, GPU_TEXTURE_WRAP_PARAM w) { (void)s; (void)w; touch(t); }
void C3D_TexBind(int unit, C3D_Tex *t) { (void)unit; if (t) touch(t); }

static DVLE_s dvle;
static DVLB_s dvlb = {&dvle};
static shaderInstance_s vsh;
DVLB_s *DVLB_ParseFile(u32 *code, u32 size) { (void)code; (void)size; return &dvlb; }
void shaderProgramInit(shaderProgram_s *p) { p->vertexShader = NULL; }
void shaderProgramSetVsh(shaderProgram_s *p, DVLE_s *e) { (void)e; p->vertexShader = &vsh; }
s8 shaderInstanceGetUniformLocation(shaderInstance_s *s, const char *name) { (void)s; (void)name; return 0; }
void Mtx_OrthoTilt(C3D_Mtx *m, float l, float r, float b, float t, float n, float f, bool lh) {
    (void)l; (void)r; (void)b; (void)t; (void)n; (void)f; (void)lh;
    memset(m, 0, sizeof *m);
}
void C3D_BindProgram(shaderProgram_s *p) { (void)p; }
static C3D_AttrInfo ai;
C3D_AttrInfo *C3D_GetAttrInfo(void) { return &ai; }
void AttrInfo_Init(C3D_AttrInfo *a) { (void)a; }
int AttrInfo_AddLoader(C3D_AttrInfo *a, int reg, GPU_FORMATS fmt, int count) { (void)a; (void)fmt; (void)count; return reg; }
void C3D_FVUnifMtx4x4(GPU_SHADER_TYPE t, int id, const C3D_Mtx *m) { (void)t; (void)id; (void)m; }
void C3D_DepthTest(bool e, GPU_TESTFUNC f, GPU_WRITEMASK w) { (void)e; (void)f; (void)w; }
void C3D_CullFace(GPU_CULLMODE m) { (void)m; }
void C3D_AlphaBlend(GPU_BLENDEQUATION c, GPU_BLENDEQUATION a, GPU_BLENDFACTOR s1, GPU_BLENDFACTOR d1, GPU_BLENDFACTOR s2,
                    GPU_BLENDFACTOR d2) { (void)c; (void)a; (void)s1; (void)d1; (void)s2; (void)d2; }
static C3D_TexEnv envs[6];
C3D_TexEnv *C3D_GetTexEnv(int id) { return id >= 0 && id < 6 ? &envs[id] : NULL; }
void C3D_TexEnvInit(C3D_TexEnv *e) { e->dummy = 0; }   /* NULL from a bad stage id faults here */
void C3D_TexEnvSrc(C3D_TexEnv *e, int mode, GPU_TEVSRC a, GPU_TEVSRC b, GPU_TEVSRC c) { (void)mode; (void)a; (void)b; (void)c; e->dummy++; }
void C3D_TexEnvFunc(C3D_TexEnv *e, int mode, GPU_COMBINEFUNC f) { (void)mode; (void)f; e->dummy++; }
void C3D_TexEnvColor(C3D_TexEnv *e, u32 c) { (void)c; e->dummy++; }
void C3D_TexEnvBufColor(u32 c) { (void)c; }
void C3D_TexEnvBufUpdate(int mode, int mask) { (void)mode; (void)mask; }
static int in_quad;
void C3D_ImmDrawBegin(GPU_Primitive_t p) { (void)p; in_quad = 1; }
void C3D_ImmSendAttrib(float x, float y, float z, float w) { (void)x; (void)y; (void)z; (void)w; if (in_quad) stub3ds_attribs++; }
void C3D_ImmDrawEnd(void) { in_quad = 0; stub3ds_quads++; }
void C2D_Flush(void) {}
void C2D_Prepare(void) {}
