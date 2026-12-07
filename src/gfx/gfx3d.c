#include <pspkernel.h>
#include <pspgu.h>
#include <pspgum.h>
#include <malloc.h>
#include <string.h>
#include "../core/cfd.h"
#include "gfx3d.h"

LightEnv g_light={{0.3f,0.8f,-0.5f},0.55f,0.6f,1,1,1};
int g3_tris;
static unsigned int *crowd_tex;
#define GV (GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D)
#define GTV (GU_TEXTURE_32BITF|GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D)

void g3_depth(int test,int write){
  if(test) sceGuEnable(GU_DEPTH_TEST); else sceGuDisable(GU_DEPTH_TEST);
  sceGuDepthMask(write?GU_FALSE:GU_TRUE);
}
static Cam pc;
int g3_project(float x,float y,float z,float *sx,float *sy){
  float f[3]={pc.target[0]-pc.eye[0],pc.target[1]-pc.eye[1],pc.target[2]-pc.eye[2]}; float l=sqrtf(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]); for(int i=0;i<3;i++) f[i]/=l;
  float r[3]={-f[2],0,f[0]}; float rl=sqrtf(r[0]*r[0]+r[2]*r[2]); if(rl<1e-5f) return 0; r[0]/=rl; r[2]/=rl;
  float u[3]={r[1]*f[2]-r[2]*f[1], r[2]*f[0]-r[0]*f[2], r[0]*f[1]-r[1]*f[0]};
  float d[3]={x-pc.eye[0],y-pc.eye[1],z-pc.eye[2]};
  float zc=d[0]*f[0]+d[1]*f[1]+d[2]*f[2]; if(zc<0.5f) return 0;
  float xc=d[0]*r[0]+d[1]*r[1]+d[2]*r[2], yc=d[0]*u[0]+d[1]*u[1]+d[2]*u[2];
  float th=tanf(pc.fov*0.5f*3.14159265f/180.f);
  *sx=240+(xc/zc)/(th*(480.f/272.f))*240; *sy=136-(yc/zc)/th*136; return 1; }
void g3_begin(const Cam *c){
  pc=*c; g3_tris=0;
  sceGuDepthFunc(GU_GEQUAL); sceGuDisable(GU_CULL_FACE); sceGuDisable(GU_TEXTURE_2D);
  sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity(); sceGumPerspective(c->fov,(float)SCR_W/SCR_H,0.6f,500.0f);
  ScePspFVector3 e={c->eye[0],c->eye[1],c->eye[2]}, t={c->target[0],c->target[1],c->target[2]}, up={0,1,0};
  sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity(); sceGumLookAt(&e,&t,&up);
  sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
  g3_depth(1,1);
}
void g3_end(void){ gfx_2d_begin(); }

uint32_t g3_shade(uint32_t c,float f){
  float r=(c&255)*f*g_light.tr, g=((c>>8)&255)*f*g_light.tg, b=((c>>16)&255)*f*g_light.tb;
  if(r>255)r=255; if(g>255)g=255; if(b>255)b=255;
  return (uint32_t)r|((uint32_t)g<<8)|((uint32_t)b<<16)|(c&0xff000000u);
}
static void box_emit(const M4 *parent,float cx,float cy,float cz,float sx,float sy,float sz,uint32_t col,int lit){
  M4 t=m4_t(cx,cy,cz), s=m4_s(sx,sy,sz); M4 w=m4_mul(parent,&t); w=m4_mul(&w,&s);
  /* face normals = parent's rotation columns (parent is rigid) */
  const float *p=parent->m;
  static const float N[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
  G3V *v=sceGuGetMemory(36*sizeof(G3V));
  int k=0;
  for(int f=0;f<6;f++){
    float shade=1.f;
    if(lit){
      float nx=p[0]*N[f][0]+p[4]*N[f][1]+p[8]*N[f][2];
      float ny=p[1]*N[f][0]+p[5]*N[f][1]+p[9]*N[f][2];
      float nz=p[2]*N[f][0]+p[6]*N[f][1]+p[10]*N[f][2];
      float d=nx*g_light.L[0]+ny*g_light.L[1]+nz*g_light.L[2]; if(d<0)d=0;
      shade=g_light.amb+g_light.dif*d;
    }
    uint32_t c=lit?g3_shade(col,shade):col;
    /* build face quad from two tangent axes */
    int a=(f/2), u=(a+1)%3, w2=(a+2)%3; float sg=(f&1)?-0.5f:0.5f;
    float q[4][3]; static const int cu[4]={-1,1,1,-1}, cv[4]={-1,-1,1,1};
    for(int i=0;i<4;i++){ q[i][a]=sg; q[i][u]=cu[i]*0.5f; q[i][w2]=cv[i]*0.5f; }
    int ord[6]={0,1,2,0,2,3};
    for(int i=0;i<6;i++){ v[k++]=(G3V){c,q[ord[i]][0],q[ord[i]][1],q[ord[i]][2]}; }
  }
  sceGumMatrixMode(GU_MODEL); sceGumLoadMatrix((const ScePspFMatrix4*)&w);
  sceGumDrawArray(GU_TRIANGLES,GV,36,0,v);
  g3_tris+=12;
}
void g3_box(const M4*p,float cx,float cy,float cz,float sx,float sy,float sz,uint32_t c){ box_emit(p,cx,cy,cz,sx,sy,sz,c,1); }
void g3_box_flat(const M4*p,float cx,float cy,float cz,float sx,float sy,float sz,uint32_t c){ box_emit(p,cx,cy,cz,sx,sy,sz,c,0); }

static void model_identity(void){ M4 i=m4_id(); sceGumMatrixMode(GU_MODEL); sceGumLoadMatrix((const ScePspFMatrix4*)&i); }
void g3_prim(int prim,const G3V *src,int n){
  G3V *v=sceGuGetMemory(n*sizeof(G3V)); memcpy(v,src,n*sizeof(G3V));
  sceGuDisable(GU_TEXTURE_2D); model_identity();
  sceGumDrawArray(prim,GV,n,0,v);
  g3_tris+= (prim==GU_TRIANGLES)?n/3:(n>2?n-2:0);
}
void g3_prim_tex(int prim,const G3TV *src,int n,int tex){
  G3TV *v=sceGuGetMemory(n*sizeof(G3TV)); memcpy(v,src,n*sizeof(G3TV));
  sceGuEnable(GU_TEXTURE_2D); sceGuTexMode(GU_PSM_8888,0,0,0); sceGuTexImage(0,64,64,64,crowd_tex);
  sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGBA); sceGuTexFilter(GU_LINEAR,GU_LINEAR); sceGuTexWrap(GU_REPEAT,GU_REPEAT);
  model_identity();
  sceGumDrawArray(prim,GTV,n,0,v);
  sceGuDisable(GU_TEXTURE_2D);
  g3_tris+= (prim==GU_TRIANGLES)?n/3:(n>2?n-2:0);
}
static void text_quads(const float o[3],const float r[3],const float d[3],float sc,uint32_t col,const char*s,const M4 *m){
  int n=0; for(const char*p=s;*p;p++) n++; if(!n) return;
  G3TV *v=sceGuGetMemory(n*6*sizeof(G3TV)); int k=0; float x=0;
  for(;*s;s++){
    unsigned char c=*s; if(c<32||c>127) c='?'; int i=c-32;
    float u0=(i%16)*16/256.f, v0=(i/16)*16/128.f, u1=u0+16/256.f, v1=v0+16/128.f;
    float x0=x*sc, x1=(x+16)*sc, y0=0, y1=16*sc;
    float P[4][3]; float xs[4]={x0,x1,x1,x0}, ys[4]={y0,y0,y1,y1};
    float us[4]={u0,u1,u1,u0}, vs[4]={v0,v0,v1,v1};
    for(int q=0;q<4;q++) for(int a=0;a<3;a++) P[q][a]=o[a]+r[a]*xs[q]+d[a]*ys[q];
    int ord[6]={0,1,2,0,2,3};
    for(int q=0;q<6;q++){ int j=ord[q]; v[k++]=(G3TV){us[j],vs[j],col,P[j][0],P[j][1],P[j][2]}; }
    x+=gfx_glyph_adv(c);
  }
  gfx_font_bind();
  if(m){ sceGumMatrixMode(GU_MODEL); sceGumLoadMatrix((const ScePspFMatrix4*)m); } else model_identity();
  sceGumDrawArray(GU_TRIANGLES,GTV,k,0,v);
  sceGuDisable(GU_TEXTURE_2D);
  g3_tris+=n*2;
}
void g3_text_world(const float o[3],const float r[3],const float d[3],float sc,uint32_t col,const char*s){ text_quads(o,r,d,sc,col,s,NULL); }
void g3_text_local(const M4 *m,float x,float y,float sc,uint32_t col,const char*s){
  float o[3]={x,y,0}, r[3]={1,0,0}, d[3]={0,-1,0}; text_quads(o,r,d,sc,col,s,m);
}
void g3_crowd_generate(uint32_t a,uint32_t b){
  if(!crowd_tex) crowd_tex=memalign(16,64*64*4);
  unsigned s=777;
  for(int i=0;i<64*64;i++){
    s=s*1664525u+1013904223u; unsigned r=(s>>16)&255; unsigned pick=(s>>8)&7;
    uint32_t base = pick<2? a : pick<4? b : pick<5? 0xffe0e0e0u : pick<6? 0xff7a8aa0u : 0xff303030u;
    float f=0.45f+r/255.f*0.65f;
    uint32_t cr=(base&255)*f, cg=((base>>8)&255)*f, cb=((base>>16)&255)*f;
    if(cr>255)cr=255; if(cg>255)cg=255; if(cb>255)cb=255;
    crowd_tex[i]=0xff000000u|cr|(cg<<8)|(cb<<16);
  }
  sceKernelDcacheWritebackAll();
}
