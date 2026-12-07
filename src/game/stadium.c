#include <pspgu.h>
#include <pspgum.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "stadium.h"
#include "../core/cfd.h"

const char *stadium_tmpl_name[4]={"CLASSIC BOWL","DOUBLE-DECK COLISEUM","OPEN-END HORSESHOE","COMPACT STEEP OVAL"};
const char *weather_name[WX_COUNT]={"CLEAR","CLOUDY","LIGHT RAIN"};
static StadiumCfg C;
static float SKYTOP[3], SKYBOT[3];

/* template parameters: ring half-extents, corner radius, profile (d,h) points, flags */
typedef struct { float Ax,Bz,R; int np; float prof[8][3]; /* d,h,kind: 0 wall,1 crowd,2 concourse/plain */ int open; float towerH; } Tmpl;
static const Tmpl T[4]={
 {68,35,16, 4,{{0,0,0},{0,1.6f,0},{16,17,1},{16,18.6f,0}}, 0, 40},
 {68,35,16, 7,{{0,0,0},{0,1.6f,0},{12,10,1},{15,10,2},{15,12,0},{33,31,1},{33,33,0}}, 0, 55},
 {68,35,12, 4,{{0,0,0},{0,1.6f,0},{18,21,1},{18,22.8f,0}}, 1, 46},
 {64,32,24, 4,{{0,0,0},{0,1.4f,0},{11,15,1},{11,16.6f,0}}, 0, 38},
};
#define CORNER_PTS 6
#define NP (4*(CORNER_PTS+1))
static void ring_pt(const Tmpl*t,int i,float d,float*x,float*z){
  int corner=i/(CORNER_PTS+1), k=i%(CORNER_PTS+1);
  /* corner order: +x+z, -x+z, -x-z, +x-z ; arcs sweep 90deg each */
  static const float sx[4]={1,-1,-1,1}, sz[4]={1,1,-1,-1}; static const float a0[4]={0,1.5708f,3.14159f,4.7124f};
  float a=a0[corner]+k*(1.5708f/CORNER_PTS);
  float cx=sx[corner]*(t->Ax-t->R), cz=sz[corner]*(t->Bz-t->R), r=t->R+d;
  *x=cx+cosf(a)*r; *z=cz+sinf(a)*r;
}
static int seg_open(const Tmpl*t,int i){
  if(!t->open) return 0; float x0,z0,x1,z1; ring_pt(t,i,0,&x0,&z0); ring_pt(t,(i+1)%NP,0,&x1,&z1);
  return (x0+x1)*0.5f < -(t->Ax-t->R)-1.0f;
}
static float cl(float x){return x<0?0:x>1?1:x;}

void stadium_configure(const StadiumCfg *c){
  C=*c; g3_crowd_generate(c->colA,c->colB);
  int w=C.weather, n=C.night;
  if(n){ g_light=(LightEnv){{0.15f,0.95f,-0.2f},0.42f,0.62f,1.0f,0.97f,0.9f}; SKYTOP[0]=0.02f;SKYTOP[1]=0.03f;SKYTOP[2]=0.10f; SKYBOT[0]=0.10f;SKYBOT[1]=0.12f;SKYBOT[2]=0.25f; }
  else { g_light=(LightEnv){{0.35f,0.85f,-0.45f},0.58f,0.55f,1,1,1}; SKYTOP[0]=0.25f;SKYTOP[1]=0.50f;SKYTOP[2]=0.85f; SKYBOT[0]=0.65f;SKYBOT[1]=0.80f;SKYBOT[2]=0.95f; }
  if(w>=WX_CLOUDY){ float g=n?0.12f:0.62f; for(int i=0;i<3;i++){ SKYTOP[i]=SKYTOP[i]*0.3f+g*0.7f; SKYBOT[i]=SKYBOT[i]*0.3f+(g+0.08f)*0.7f; } g_light.dif*=0.55f; g_light.amb+=0.08f; }
  if(w==WX_RAIN){ for(int i=0;i<3;i++){ SKYTOP[i]*=0.8f; SKYBOT[i]*=0.8f; } g_light.dif*=0.8f; }
}
static uint32_t col3(float r,float g,float b,int a){ r=cl(r);g=cl(g);b=cl(b); return RGBA((int)(r*255),(int)(g*255),(int)(b*255),a); }
void stadium_draw_sky(void){
  gfx_2d_begin(); sceGuDisable(GU_BLEND);
  gfx_rect_grad(0,0,480,272,col3(SKYTOP[0],SKYTOP[1],SKYTOP[2],255),col3(SKYBOT[0],SKYBOT[1],SKYBOT[2],255));
  sceGuEnable(GU_BLEND);
}
/* -------- field -------- */
static float pool(float x,float z){ /* night floodlight pool brightness */
  if(!C.night) return 1.0f; float d=sqrtf((x/75.f)*(x/75.f)+(z/45.f)*(z/45.f)); return 0.38f+0.62f*cl(1.45f-d);
}
static uint32_t shadeC(uint32_t c,float f){ return g3_shade(c,f); }
static void field(void){
  float wet=(C.weather==WX_RAIN)?0.88f:1.0f;
  uint32_t g1=shadeC(RGBA(46,128,52,255),wet), g2=shadeC(RGBA(38,112,44,255),wet);
  /* surround: grid of small cells (huge polys get dropped by the GE when close to camera) */
  { uint32_t c=shadeC(RGBA(30,60,30,255),0.85f*(C.night?0.5f:1.f));
    for(int i=-6;i<6;i++) for(int j=-5;j<5;j++){ float x0=i*20.f,z0=j*20.f; G3V v[4]={{c,x0,-0.1f,z0},{c,x0+20,-0.1f,z0},{c,x0,-0.1f,z0+20},{c,x0+20,-0.1f,z0+20}}; g3_prim(GU_TRIANGLE_STRIP,v,4); } }
  g3_depth(0,0);
  const float FL=60, FW=26.67f+3;            /* incl end zones; +3yd border */
  /* mow stripes subdivided across z for light pool */
  for(int s=0;s<24;s++){
    float x0=-50+s*(100.f/24), x1=x0+100.f/24; uint32_t base=(s&1)?g1:g2;
    G3V v[24]; int n=0;
    for(int j=0;j<=10;j++){ float z=-FW+j*(2*FW/10); float p0=pool(x0,z),p1=pool(x1,z);
      v[n++]=(G3V){shadeC(base,p0),x0,0.0f,z}; v[n++]=(G3V){shadeC(base,p1),x1,0.0f,z}; }
    g3_prim(GU_TRIANGLE_STRIP,v,n);
  }
  /* end zones */
  for(int e=0;e<2;e++){
    float xa=e?50:-60, xb=e?60:-50; uint32_t base=shadeC(e?C.colB:C.colA,0.75f);
    G3V v[4]; float z0=-FW,z1=FW; float p=pool(e?55:-55,0);
    v[0]=(G3V){shadeC(base,p),xa,0.0f,z0}; v[1]=(G3V){shadeC(base,p),xb,0.0f,z0}; v[2]=(G3V){shadeC(base,p),xa,0.0f,z1}; v[3]=(G3V){shadeC(base,p),xb,0.0f,z1};
    g3_prim(GU_TRIANGLE_STRIP,v,4);
  }
  /* lines */
  uint32_t wl=shadeC(RGBA(235,235,235,255),C.night?0.95f:1.0f);
  const float HW=26.67f;
  #define QUAD(x0,z0,x1,z1,col) do{ G3V q[4]={{col,x0,0.01f,z0},{col,x1,0.01f,z0},{col,x0,0.01f,z1},{col,x1,0.01f,z1}}; g3_prim(GU_TRIANGLE_STRIP,q,4);}while(0)
  for(int i=-10;i<=10;i++){ float x=i*5.f; QUAD(x-0.12f,-HW,x+0.12f,HW,wl); }       /* yard lines (every 5) */
  QUAD(-60.f,-HW-0.2f,60.f,-HW+0.2f,wl); QUAD(-60.f,HW-0.2f,60.f,HW+0.2f,wl);          /* sidelines */
  QUAD(-60.2f,-HW,-59.8f,HW,wl); QUAD(59.8f,-HW,60.2f,HW,wl);                           /* end lines */
  for(int i=-49;i<=49;i++){ if(i%5==0) continue; float x=i; QUAD(x-0.04f,-6.67f-0.6f,x+0.04f,-6.67f+0.6f,wl); QUAD(x-0.04f,6.67f-0.6f,x+0.04f,6.67f+0.6f,wl); }   /* hashes */
  /* yard numbers */
  for(int i=-4;i<=4;i++){ if(i==0) continue; int yd=50-abs(i)*10; if(yd<10) continue; char b[4]; snprintf(b,sizeof b,"%d",yd); float x=i*10.f;
    float sc=0.17f; int w=0; for(char*c=b;*c;c++) w+=gfx_glyph_adv(*c); float tw=w*sc;
    /* far side (z<0): reads +x, tops toward -z ; near side (z>0): reads -x, tops toward +z */
    { float o[3]={x-tw*0.5f,0.02f,-HW+4.2f}, r[3]={1,0,0}, d[3]={0,0,1}; g3_text_world(o,r,d,sc,wl,b); }
    { float o[3]={x+tw*0.5f,0.02f, HW-4.2f}, r[3]={-1,0,0}, d[3]={0,0,-1}; g3_text_world(o,r,d,sc,wl,b); }
  }
  /* end zone names (flat along z) */
  { float sc=0.42f; int w=0; for(char*c=C.abbrA;*c;c++) w+=gfx_glyph_adv(*c); float tw=w*sc;
    float o[3]={-55.f-3.4f, 0.02f, tw*0.5f}, r[3]={0,0,-1}, d[3]={1,0,0}; /* reads along -z ... */
    o[0]=-55.f-3.2f; o[2]=tw*0.5f; g3_text_world(o,r,d,sc,RGBA(255,255,255,255),C.abbrA);
    w=0; for(char*c=C.abbrB;*c;c++) w+=gfx_glyph_adv(*c); tw=w*sc;
    float o2[3]={55.f+3.2f,0.02f,-tw*0.5f}, r2[3]={0,0,1}, d2[3]={-1,0,0}; g3_text_world(o2,r2,d2,sc,RGBA(255,255,255,255),C.abbrB); }
  /* midfield logo: ring + inner disc (flat colours) */
  for(int ring=0;ring<2;ring++){ G3V v[18]; int n=0; uint32_t c=shadeC(ring?C.colA:C.colB,0.95f); float r=ring?3.2f:4.6f, y=0.012f+ring*0.004f;
    v[n++]=(G3V){c,0,y,0}; for(int i=0;i<=16;i++){ float a=i*6.2832f/16; v[n++]=(G3V){c,cosf(a)*r,y,sinf(a)*r}; } g3_prim(GU_TRIANGLE_FAN,v,n); }
  g3_depth(1,1);
}
/* -------- stands -------- */
static void ring_strip(const Tmpl*t,float d0,float h0,float d1,float h1,int kind,uint32_t base,int alt){
  float sl=sqrtf((d1-d0)*(d1-d0)+(h1-h0)*(h1-h0));
  float u=0; 
  for(int i=0;i<NP;i++){
    int j=(i+1)%NP; if(seg_open(t,i)) continue;
    float x0,z0,x1,z1,X0,Z0,X1,Z1; ring_pt(t,i,d0,&x0,&z0); ring_pt(t,j,d0,&x1,&z1); ring_pt(t,i,d1,&X0,&Z0); ring_pt(t,j,d1,&X1,&Z1);
    float len=sqrtf((x1-x0)*(x1-x0)+(z1-z0)*(z1-z0)); float u0=u, u1=u+len/3.f; u=u1; 
    float f=C.night?0.75f:1.0f; if(C.weather>=1) f*=0.9f;
    /* slight facing shade by ring position */
    float shade=0.8f+0.2f*(x0>0?1:0.6f)*0.0f+0.2f*cl(0.5f+0.4f*(z0/40.f));
    uint32_t c0, c1;
    if(kind==1){ c0=shadeC(RGBA(255,255,255,255),f*(0.55f+0.15f*(h0/20)*0)); c1=shadeC(RGBA(255,255,255,255),f*1.0f); }
    else { uint32_t b=base; if(kind==0 && alt) b=(i&1)?C.colA:C.colB; c0=c1=shadeC(b,shade*f*0.9f); }
    if(kind==1){
      G3TV v[6]={{u0,0,c0,x0,h0,z0},{u1,0,c0,x1,h0,z1},{u1,sl/3.f,c1,X1,h1,Z1},{u0,0,c0,x0,h0,z0},{u1,sl/3.f,c1,X1,h1,Z1},{u0,sl/3.f,c1,X0,h1,Z0}};
      g3_prim_tex(GU_TRIANGLES,v,6,0);
    } else {
      G3V v[6]={{c0,x0,h0,z0},{c0,x1,h0,z1},{c1,X1,h1,Z1},{c0,x0,h0,z0},{c1,X1,h1,Z1},{c1,X0,h1,Z0}}; g3_prim(GU_TRIANGLES,v,6);
    }
  }
}
static void stands(void){
  const Tmpl*t=&T[C.tmpl]; float dd=0,hh=0;
  uint32_t concrete=RGBA(120,122,130,255);
  for(int p=1;p<t->np;p++){
    float d=t->prof[p][0], h=t->prof[p][1]; int kind=(int)t->prof[p][2];
    ring_strip(t,dd,hh,d,h,kind,kind==2?RGBA(90,92,100,255):concrete,(kind==0&&p==1)||(kind==0&&p==t->np-1)||(kind==0&&p==4));
    dd=d; hh=h;
  }
  /* tunnel: dark opening in lower wall on -z side near -x */
  { M4 b=m4_id(); float x=-28.f; float z=-(t->Bz)+0.2f; g3_box_flat(&b,x,1.4f,z-0.6f,6.f,2.8f,2.f,RGBA(10,10,14,255)); g3_box_flat(&b,x,3.0f,z-0.6f,7.f,0.5f,2.2f,shadeC(C.colA,0.8f)); }
}
/* -------- props -------- */
static void props(float time){
  const Tmpl*t=&T[C.tmpl]; M4 b=m4_id();
  uint32_t yel=RGBA(255,214,20,255);
  /* goalposts (back of end zone), pylons */
  for(int e=0;e<2;e++){ float x=e?60.f:-60.f; float sg=e?-1:1;
    g3_box(&b,x,1.7f,0,0.18f,3.4f,0.18f,yel);
    g3_box(&b,x+sg*0.15f,3.4f,0,0.12f,0.12f,6.2f,yel);
    g3_box(&b,x+sg*0.15f,5.6f,-3.1f,0.1f,4.4f,0.1f,yel); g3_box(&b,x+sg*0.15f,5.6f,3.1f,0.1f,4.4f,0.1f,yel);
    for(int s=0;s<2;s++) for(int c=0;c<2;c++){ float px=c?(e?60:-60):(e?50:-50); float pz=s?26.67f:-26.67f; g3_box_flat(&b,px,0.3f,pz,0.35f,0.6f,0.35f,RGBA(255,110,0,255)); }
  }
  /* benches / team areas */
  for(int s=0;s<2;s++){ float z=s?-31.2f:31.2f; g3_box(&b,-10,0.45f,z,32,0.5f,1.2f,s?shadeC(C.colB,0.8f):shadeC(C.colA,0.8f)); g3_box(&b,-10,1.2f,z+(s?-0.7f:0.7f),32,1.4f,0.2f,RGBA(60,60,70,255)); }
  /* scoreboard above +x end (or open end) */
  { float x=t->open?-(t->Ax+10):(t->Ax+t->R*0+ (t->prof[t->np-1][0])*0.9f); (void)x;
    float sx=t->Ax+t->prof[t->np-1][0]*0.7f; float sy=t->prof[t->np-1][1]+4.5f;
    g3_box(&b,sx,sy,0,1.2f,9.f,26.f,RGBA(26,28,36,255));
    char s1[40]; snprintf(s1,sizeof s1,"%s %02d",C.abbrA,C.scoreA); char s2[40]; snprintf(s2,sizeof s2,"%s %02d",C.abbrB,C.scoreB);
    float sc=0.15f; float o[3]={sx-0.7f,sy+2.6f,9.5f}, r[3]={0,0,-1}, d[3]={0,-1,0}; g3_text_world(o,r,d,sc,RGBA(255,214,0,255),s1);
    float o2[3]={sx-0.7f,sy-0.5f,9.5f}; g3_text_world(o2,r,d,sc,RGBA(255,214,0,255),s2); }
  /* light towers */
  for(int i=0;i<4;i++){ float sx=(i&1)?-1:1, sz=(i&2)?-1:1; float px=sx*(t->Ax+t->prof[t->np-1][0]*0.75f-4), pz=sz*(t->Bz+t->prof[t->np-1][0]*0.75f-2); float H=t->towerH;
    if(t->open && sx<0 && 0){ }
    g3_box(&b,px,H*0.5f,pz,0.9f,H,0.9f,RGBA(100,102,110,255));
    M4 hd=m4_joint(&b,px,H,pz,0,atan2f(-px,-pz),0);
    g3_box(&hd,0,0,0,9,5,0.7f,RGBA(50,52,60,255));
    for(int r=0;r<3;r++) for(int c=0;c<5;c++) g3_box_flat(&hd,-3.2f+c*1.6f,-1.6f+r*1.6f,0.5f,1.2f,1.2f,0.4f,C.night?RGBA(255,250,225,255):RGBA(185,185,170,255));
  }
  /* sideline photographers / cameras: crowd-front dressing */
  (void)time;
}
void stadium_draw(const Cam *cam,float time){
  (void)cam;
  field();
  stands();
  props(time);
}
void stadium_draw_weather(const Cam *cam,float time){
  if(C.weather!=WX_RAIN) return;
  static float seed[140][3]; static int inited; if(!inited){ unsigned s=99; for(int i=0;i<140;i++) for(int k=0;k<3;k++){ s=s*1664525u+1013904223u; seed[i][k]=((s>>16)&0x7fff)/32767.f; } inited=1; }
  G3V v[280]; int n=0; uint32_t c=RGBA(200,210,230,110), c2=RGBA(200,210,230,30);
  for(int i=0;i<140;i++){
    float x=cam->target[0]+(seed[i][0]-0.5f)*60, z=cam->target[2]+(seed[i][1]-0.5f)*60;
    float y=18.f-fmodf(seed[i][2]*18.f+time*22.f,18.f);
    v[n++]=(G3V){c2,x,y+1.2f,z}; v[n++]=(G3V){c,x,y,z};
  }
  g3_depth(1,0); g3_prim(GU_LINES,v,n); g3_depth(1,1);
}
void stadium_set_score(int a,int b){ C.scoreA=a; C.scoreB=b; }
