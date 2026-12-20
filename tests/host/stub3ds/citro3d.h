/* Host-test stand-in for <citro3d.h>: the names applet/source/lyt.c uses, with GPU calls as no-ops (stub3ds.c).
 * Texture init / delete really allocate and free, so ASan sees texture uploads and use after delete. */
#pragma once
#include "3ds.h"

typedef enum { GPU_RGBA8, GPU_RGB8, GPU_RGBA5551, GPU_RGB565, GPU_RGBA4, GPU_LA8, GPU_HILO8, GPU_L8, GPU_A8, GPU_LA4,
               GPU_L4, GPU_A4, GPU_ETC1, GPU_ETC1A4 } GPU_TEXCOLOR;
typedef enum { GPU_NEAREST, GPU_LINEAR } GPU_TEXTURE_FILTER_PARAM;
typedef enum { GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_BORDER, GPU_REPEAT, GPU_MIRRORED_REPEAT } GPU_TEXTURE_WRAP_PARAM;
typedef enum { GPU_BYTE, GPU_UNSIGNED_BYTE, GPU_SHORT, GPU_FLOAT } GPU_FORMATS;
typedef enum { GPU_VERTEX_SHADER, GPU_GEOMETRY_SHADER } GPU_SHADER_TYPE;
typedef enum { GPU_NEVER, GPU_ALWAYS } GPU_TESTFUNC;
typedef enum { GPU_WRITE_RED = 1, GPU_WRITE_COLOR = 0xF } GPU_WRITEMASK;
typedef enum { GPU_CULL_NONE } GPU_CULLMODE;
typedef enum { GPU_BLEND_ADD } GPU_BLENDEQUATION;
typedef enum { GPU_ZERO, GPU_ONE, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA } GPU_BLENDFACTOR;
typedef enum { GPU_PRIMARY_COLOR, GPU_TEXTURE0, GPU_CONSTANT, GPU_PREVIOUS, GPU_PREVIOUS_BUFFER } GPU_TEVSRC;
typedef enum { GPU_REPLACE, GPU_MODULATE, GPU_INTERPOLATE } GPU_COMBINEFUNC;
typedef enum { GPU_TRIANGLES, GPU_TRIANGLE_STRIP } GPU_Primitive_t;
enum { C3D_RGB = 1, C3D_Alpha = 2, C3D_Both = 3 };

typedef struct { void *data; u32 fmt, size; u16 width, height; } C3D_Tex;
typedef struct { float m[16]; } C3D_Mtx;
typedef struct { int dummy; } C3D_AttrInfo;
typedef struct { int dummy; } C3D_TexEnv;
typedef struct { int dummy; } DVLE_s;
typedef struct { DVLE_s *DVLE; } DVLB_s;
typedef struct { int dummy; } shaderInstance_s;
typedef struct { shaderInstance_s *vertexShader; } shaderProgram_s;

bool C3D_TexInit(C3D_Tex *t, u16 w, u16 h, GPU_TEXCOLOR fmt);
void C3D_TexDelete(C3D_Tex *t);
void C3D_TexFlush(C3D_Tex *t);
void C3D_TexSetFilter(C3D_Tex *t, GPU_TEXTURE_FILTER_PARAM mag, GPU_TEXTURE_FILTER_PARAM min);
void C3D_TexSetWrap(C3D_Tex *t, GPU_TEXTURE_WRAP_PARAM s, GPU_TEXTURE_WRAP_PARAM w);
void C3D_TexBind(int unit, C3D_Tex *t);

DVLB_s *DVLB_ParseFile(u32 *code, u32 size);
void shaderProgramInit(shaderProgram_s *p);
void shaderProgramSetVsh(shaderProgram_s *p, DVLE_s *e);
s8 shaderInstanceGetUniformLocation(shaderInstance_s *s, const char *name);
void Mtx_OrthoTilt(C3D_Mtx *m, float l, float r, float b, float t, float n, float f, bool lh);

void C3D_BindProgram(shaderProgram_s *p);
C3D_AttrInfo *C3D_GetAttrInfo(void);
void AttrInfo_Init(C3D_AttrInfo *ai);
int AttrInfo_AddLoader(C3D_AttrInfo *ai, int reg, GPU_FORMATS fmt, int count);
void C3D_FVUnifMtx4x4(GPU_SHADER_TYPE t, int id, const C3D_Mtx *m);
void C3D_DepthTest(bool enable, GPU_TESTFUNC f, GPU_WRITEMASK w);
void C3D_CullFace(GPU_CULLMODE m);
void C3D_AlphaBlend(GPU_BLENDEQUATION c, GPU_BLENDEQUATION a, GPU_BLENDFACTOR s1, GPU_BLENDFACTOR d1, GPU_BLENDFACTOR s2,
                    GPU_BLENDFACTOR d2);
C3D_TexEnv *C3D_GetTexEnv(int id);
void C3D_TexEnvInit(C3D_TexEnv *e);
void C3D_TexEnvSrc(C3D_TexEnv *e, int mode, GPU_TEVSRC a, GPU_TEVSRC b, GPU_TEVSRC c);
void C3D_TexEnvFunc(C3D_TexEnv *e, int mode, GPU_COMBINEFUNC f);
void C3D_TexEnvColor(C3D_TexEnv *e, u32 c);
void C3D_TexEnvBufColor(u32 c);
void C3D_TexEnvBufUpdate(int mode, int mask);
void C3D_ImmDrawBegin(GPU_Primitive_t p);
void C3D_ImmSendAttrib(float x, float y, float z, float w);
void C3D_ImmDrawEnd(void);

/* host-test counters (stub3ds.c) */
extern int stub3ds_quads, stub3ds_attribs, stub3ds_live_tex;
