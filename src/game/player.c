#include <pspgu.h>
#include <pspgum.h>
#include <stdio.h>
#include <string.h>
#include "player.h"
#include "../gfx/gfx3d.h"
#include "../core/cfd.h"

const char *role_name[R_COUNT]={"QB","RB","FB","WR","TE","OL","DL","LB","CB","S","K"};
/* body type per role: height, width, depth scale */
static const float BT[R_COUNT][3]={{1.03f,0.95f,0.95f},{0.95f,1.0f,1.0f},{1.0f,1.1f,1.1f},{1.04f,0.88f,0.9f},{1.08f,1.1f,1.05f},
  {1.08f,1.32f,1.3f},{1.06f,1.26f,1.2f},{1.02f,1.12f,1.1f},{0.97f,0.9f,0.92f},{1.0f,0.95f,0.96f},{0.97f,0.9f,0.9f}};
static const uint32_t SKIN[6]={0xff8cb8e8,0xff6f9ad0,0xff4f7ab0,0xff3a5c8c,0xff2a4468,0xff1d2f4a}; /* ABGR */

static unsigned rs;
static float rf(void){ rs=rs*1664525u+1013904223u; return ((rs>>16)&0x7fff)/32767.f; }
void player_init(Player *p,Role r,int num,int team,float x,float z,float face,unsigned seed){
  memset(p,0,sizeof *p); rs=seed*2654435761u+17; 
  p->role=r; p->number=num; p->team=team; p->x=x; p->z=z; p->face=face;
  p->hs=BT[r][0]*(0.97f+0.06f*rf()); p->ws=BT[r][1]*(0.96f+0.08f*rf()); p->ds=BT[r][2]*(0.96f+0.08f*rf());
  p->skin=SKIN[(int)(rf()*5.99f)];
  p->clip=A_STAND; anim_eval(A_STAND,0,&p->pose);
}
void player_set_clip(Player *p,AnimId a){ if(p->clip!=a){ p->clip=a; p->clipT=0; } }
void player_update(Player *p,float dt){
  p->clipT+=dt; Pose tgt; float t=p->clipT;
  if(!anim_looping(p->clip) && anim_duration(p->clip)>0 && t>anim_duration(p->clip)) t=anim_duration(p->clip);
  anim_eval(p->clip,t,&tgt);
  pose_blend(&p->pose,&tgt,1.f-expf(-14.f*dt));
  if(p->clip!=A_SPIN) p->pose.v[P_YAW]=0;
  p->x+=p->vx*dt; p->z+=p->vz*dt;
}
void player_draw_shadow(const Player *p,float a){
  G3V v[10]; int n=0; uint32_t c=RGBA(0,0,0,(int)(a*255)), c0=RGBA(0,0,0,0);
  float rx=0.75f*p->ws, rz=0.6f*p->ds;
  v[n++]=(G3V){c,p->x,0.03f,p->z};
  for(int i=0;i<=8;i++){ float an=i*6.2832f/8; v[n++]=(G3V){c0,p->x+cosf(an)*rx,0.03f,p->z+sinf(an)*rz}; }
  g3_prim(GU_TRIANGLE_FAN,v,n);
}
static inline M4 J(const M4*p,float tx,float ty,float tz,float rx,float ry,float rz){ return m4_joint(p,tx,ty,tz,rx,ry,rz); }

void player_draw(Player *p,const Kit *k){
  const float *q=p->pose.v; float H=p->hs, W=p->ws, D=p->ds;
  /* leg length for auto grounding */
  float legLen=0.97f*H;
  float hipY;
  if(q[P_ROOTLIFT]>=0) hipY=q[P_ROOTLIFT]; else {
    float y0=0.46f*H*cosf(q[P_LLHIP])+0.44f*H*cosf(q[P_LLHIP]-q[P_LLKN]);
    float y1=0.46f*H*cosf(q[P_LRHIP])+0.44f*H*cosf(q[P_LRHIP]-q[P_LRKN]);
    hipY=(y0>y1?y0:y1)+0.07f*H; if(hipY>legLen+0.3f) hipY=legLen;
  }
  hipY+=q[P_JUMP];
  M4 base=m4_id();
  M4 root=J(&base,p->x,hipY,p->z, 0,p->face+q[P_YAW],0);
  root=J(&root,0,0,0, -q[P_ROOTPITCH],0,q[P_ROOTROLL]);
  /* pelvis + legs */
  g3_box(&root,0,0,0, 0.38f*W,0.22f,0.26f*D, k->pants);
  for(int s=0;s<2;s++){
    float sg=s?-1:1; float hip=s?q[P_LRHIP]:q[P_LLHIP], kn=s?q[P_LRKN]:q[P_LLKN];
    M4 h=J(&root, sg*0.11f*W,-0.06f,0, -hip,0, sg*q[P_LEGSPLIT]*-1.f);
    g3_box(&h,0,-0.23f*H,0, 0.18f*W,0.47f*H,0.19f*D, k->pants);
    M4 kj=J(&h,0,-0.46f*H,0, kn,0,0);
    g3_box(&kj,0,-0.22f*H,0, 0.14f*W,0.44f*H,0.15f*D, k->sock);
    g3_box(&kj,0,-0.45f*H,0.05f, 0.15f*W,0.07f*H,0.28f, 0xff202020);
  }
  /* torso */
  M4 tor=J(&root,0,0.10f,0, -q[P_LEAN],q[P_TWIST],0);
  g3_box(&tor,0,0.25f*H,0, 0.42f*W,0.50f*H,0.27f*D, k->jersey);
  g3_box(&tor,0,0.47f*H,0, 0.62f*W,0.17f*H,0.36f*D, k->jersey);       /* shoulder pads */
  g3_box(&tor,0,0.40f*H,-0.14f*D, 0.40f*W,0.04f,0.02f, k->accent);    /* back stripe */
  /* number on back */
  { char nb[4]; snprintf(nb,sizeof nb,"%d",p->number); float sc=0.026f; M4 nm=J(&tor,0,0,0,0,0,0);
    int w=0; for(char*c=nb;*c;c++) w+=gfx_glyph_adv(*c);
    /* back faces -Z; mirror x so it reads correctly from behind */
    M4 r=m4_ry(3.14159f); nm=m4_mul(&nm,&r); nm.m[14]-=0.0f;
    M4 tr=m4_t(0,0,0.145f*D+0.005f); nm=m4_mul(&nm,&tr);
    g3_text_local(&nm,-w*sc*0.5f,0.46f*H,sc,k->number,nb); }
  /* neck + head */
  M4 hd=J(&tor,0,0.58f*H,0, -q[P_HEADPITCH],q[P_HEADYAW],0);
  g3_box(&hd,0,0.0f,0, 0.12f,0.10f,0.12f, p->skin);
  g3_box(&hd,0,0.17f,0, 0.27f,0.27f,0.31f, k->helmet);
  g3_box(&hd,0,0.30f,0, 0.04f,0.01f,0.30f, k->accent);                 /* helmet stripe */
  g3_box(&hd,0,0.12f,0.17f, 0.22f,0.12f,0.03f, k->mask);               /* face mask */
  g3_box(&hd,0,0.05f,0.12f, 0.20f,0.03f,0.10f, k->mask);
  /* arms */
  for(int s=0;s<2;s++){
    float sg=s?-1:1; float sh=s?q[P_ARSH]:q[P_ALSH], el=s?q[P_AREL]:q[P_ALEL], ab=s?q[P_ARAB]:q[P_ALAB];
    M4 a=J(&tor, sg*0.36f*W,0.47f*H,0, -sh,0, sg*ab*-1.f);
    g3_box(&a,0,-0.14f,0, 0.13f*W,0.29f,0.13f*D, k->jersey);
    M4 e=J(&a,0,-0.28f,0, -el,0,0);
    g3_box(&e,0,-0.13f,0, 0.10f*W,0.26f,0.10f*D, k->jersey==k->helmet?p->skin:p->skin);
    g3_box(&e,0,-0.29f,0, 0.12f,0.10f,0.12f, k->glove);
    if(s==1){ p->handR=J(&e,0,-0.32f,0.05f,0,0,0); }
  }
}
