#pragma once
#include <stdint.h>
#include "mat.h"
typedef struct { float eye[3], target[3], fov; } Cam;
typedef struct { float L[3]; float amb, dif; float tr,tg,tb; } LightEnv;  /* L = unit vector TOWARD light; t* = tint 0..1 */
extern LightEnv g_light;

void g3_begin(const Cam *c);       /* perspective + view, depth setup */
void g3_end(void);                 /* back to 2D ortho */
void g3_depth(int test, int write);
void g3_box(const M4 *parent, float cx,float cy,float cz, float sx,float sy,float sz, uint32_t abgr);   /* lit box */
void g3_box_flat(const M4 *parent, float cx,float cy,float cz, float sx,float sy,float sz, uint32_t abgr); /* unlit (emissive) */
void g3_tri_strip_col(const void *verts, int n);   /* verts: {uint32 c; float x,y,z} */
typedef struct { uint32_t c; float x,y,z; } G3V;
typedef struct { float u,v; uint32_t c; float x,y,z; } G3TV;
void g3_prim(int prim, const G3V *v, int n);
void g3_prim_tex(int prim, const G3TV *v, int n, int tex_id);
void g3_text_world(const float o[3], const float r[3], const float d[3], float scale, uint32_t abgr, const char *s);
void g3_text_local(const M4 *m, float x, float y, float scale, uint32_t abgr, const char *s); /* glyphs in model space (x right, y down) */
uint32_t g3_shade(uint32_t abgr, float f);
extern int g3_tris;                /* triangles submitted this frame (stats) */
/* textures: 0 = crowd (64x64, generated) */
void g3_crowd_generate(uint32_t a, uint32_t b);

int g3_project(float x,float y,float z,float *sx,float *sy);   /* world -> 480x272 screen, returns 0 if behind camera */
