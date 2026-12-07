#include <math.h>
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <malloc.h>
#include <string.h>
#include <stdio.h>
#include "../core/cfd.h"
#include "font_data.h"

static unsigned int __attribute__((aligned(16))) list[262144];  /* 1 MB display list */
static unsigned int *font_tex;
typedef struct { float u,v; uint32_t c; float x,y,z; } V;  /* GU_TEXTURE_32BITF|GU_COLOR_8888|GU_VERTEX_32BITF */
typedef struct { uint32_t c; float x,y,z; } VC;
#define FB0 0
#define FB1 (BUF_W*SCR_H*4)
#define ZB  (BUF_W*SCR_H*8)

void gfx_init(void){
  font_tex = memalign(16, sizeof font_px);
  memcpy(font_tex, font_px, sizeof font_px);
  sceKernelDcacheWritebackAll();
  sceGuInit();
  sceGuStart(GU_DIRECT, list);
  sceGuDrawBuffer(GU_PSM_8888,(void*)FB0,BUF_W);
  sceGuDispBuffer(SCR_W,SCR_H,(void*)FB1,BUF_W);
  sceGuDepthBuffer((void*)ZB,BUF_W);
  sceGuOffset(2048-(SCR_W/2),2048-(SCR_H/2));
  sceGuViewport(2048,2048,SCR_W,SCR_H);
  sceGuDepthRange(65535,0);
  sceGuScissor(0,0,SCR_W,SCR_H);
  sceGuEnable(GU_SCISSOR_TEST); sceGuEnable(GU_CLIP_PLANES);
  sceGuDisable(GU_DEPTH_TEST);
  sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
  sceGuEnable(GU_BLEND);
  sceGuFrontFace(GU_CW);
  sceGuShadeModel(GU_SMOOTH);
  sceGuFinish(); sceGuSync(0,0);
  sceDisplayWaitVblankStart();
  sceGuDisplay(GU_TRUE);
}
void gfx_begin(void){
  sceGuStart(GU_DIRECT, list);
  sceGuDepthMask(GU_FALSE); sceGuDisable(GU_DEPTH_TEST); sceGuClearDepth(0);
  sceGuClearColor(0xff140c08); sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
  sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
  sceGumOrtho(0,SCR_W,SCR_H,0,-1,1);
  sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
  sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
}
void gfx_end(void){
  static unsigned lastV;
  sceGuFinish(); sceGuSync(0,0);
  /* hard 30 fps cap (game logic assumes dt=1/30): present no sooner than 2 vblanks after the previous frame */
  while((unsigned)(sceDisplayGetVcount()-lastV)<2) sceDisplayWaitVblankStart();
  sceGuSwapBuffers(); lastV=sceDisplayGetVcount();
}
void gfx_rect_grad(float x,float y,float w,float h,uint32_t top,uint32_t bot){
  VC *v = sceGuGetMemory(4*sizeof(VC));
  v[0]=(VC){top,x,y,0}; v[1]=(VC){top,x+w,y,0}; v[2]=(VC){bot,x,y+h,0}; v[3]=(VC){bot,x+w,y+h,0};
  sceGuDisable(GU_TEXTURE_2D);
  sceGumDrawArray(GU_TRIANGLE_STRIP,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,4,0,v);
}
void gfx_rect(float x,float y,float w,float h,uint32_t c){ gfx_rect_grad(x,y,w,h,c,c); }
void gfx_line(float x0,float y0,float x1,float y1,float w,uint32_t c){
  float dx=x1-x0, dy=y1-y0, l=sqrtf(dx*dx+dy*dy); if(l<0.01f) return; float nx=-dy/l*w*0.5f, ny=dx/l*w*0.5f;
  VC *v = sceGuGetMemory(4*sizeof(VC));
  v[0]=(VC){c,x0+nx,y0+ny,0}; v[1]=(VC){c,x0-nx,y0-ny,0}; v[2]=(VC){c,x1+nx,y1+ny,0}; v[3]=(VC){c,x1-nx,y1-ny,0};
  sceGuDisable(GU_TEXTURE_2D);
  sceGumDrawArray(GU_TRIANGLE_STRIP,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,4,0,v);
}
void gfx_tri(float x0,float y0,float x1,float y1,float x2,float y2,uint32_t c){
  VC *v = sceGuGetMemory(3*sizeof(VC));
  v[0]=(VC){c,x0,y0,0}; v[1]=(VC){c,x1,y1,0}; v[2]=(VC){c,x2,y2,0};
  sceGuDisable(GU_TEXTURE_2D); sceGuDisable(GU_CULL_FACE);
  sceGumDrawArray(GU_TRIANGLES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,3,0,v);
}
int gfx_text_width(const char *s){ int w=0; for(;*s;s++){ unsigned char c=*s; if(c>=32&&c<128) w+=font_adv[c-32]; } return w; }
void gfx_text(float x,float y,uint32_t col,const char *s){
  int n=0; for(const char*p=s;*p;p++) n++;
  if(!n) return;
  V *v = sceGuGetMemory(n*2*sizeof(V));
  int k=0;
  for(;*s;s++){
    unsigned char c=*s; if(c<32||c>127) c='?';
    int i=c-32, tx=(i%16)*16, ty=(i/16)*16;
    float u0=tx/256.f,v0=ty/128.f,u1=(tx+16)/256.f,v1=(ty+16)/128.f;
    v[k++]=(V){u0,v0,col,x,y,0}; v[k++]=(V){u1,v1,col,x+16,y+16,0};
    x+=font_adv[i];
  }
  sceGuEnable(GU_TEXTURE_2D);
  sceGuTexMode(GU_PSM_8888,0,0,0);
  sceGuTexImage(0,256,128,256,font_tex);
  sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGBA);
  sceGuTexFilter(GU_NEAREST,GU_NEAREST);
  sceGumDrawArray(GU_SPRITES,GU_TEXTURE_32BITF|GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_3D,k,0,v);
}

void gfx_font_bind(void){
  sceGuEnable(GU_TEXTURE_2D); sceGuTexMode(GU_PSM_8888,0,0,0); sceGuTexImage(0,256,128,256,font_tex);
  sceGuTexFunc(GU_TFX_MODULATE,GU_TCC_RGBA); sceGuTexFilter(GU_NEAREST,GU_NEAREST); sceGuTexWrap(GU_CLAMP,GU_CLAMP);
}
int gfx_glyph_adv(int c){ return (c>=32&&c<128)?font_adv[c-32]:8; }
void gfx_2d_begin(void){
  sceGuDisable(GU_DEPTH_TEST); sceGuDepthMask(GU_TRUE); sceGuEnable(GU_BLEND); sceGuDisable(GU_FOG);
  sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity(); sceGumOrtho(0,SCR_W,SCR_H,0,-1,1);
  sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity(); sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
}
