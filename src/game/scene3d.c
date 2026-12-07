/* Phase 2 viewer: 3D field + stadium + 22 players + cameras + animation test. Not gameplay yet. */
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <stdio.h>
#include <string.h>
#include "../core/cfd.h"
#include "../gfx/gfx3d.h"
#include "player.h"
#include "stadium.h"

typedef struct { Role r; float back, z; } FSlot;
static const FSlot OFF[5][11]={
 /*SHOTGUN*/{{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_WR,.6f,-17},{R_WR,1.6f,-11},{R_WR,.6f,12},{R_QB,5,0},{R_RB,5.5f,1.8f}},
 /*I-FORM*/ {{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_WR,.6f,-17},{R_WR,.6f,16},{R_QB,1.4f,0},{R_FB,4.5f,0},{R_RB,7.5f,0}},
 /*SINGLEBACK*/{{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_TE,.6f,-3.6f},{R_WR,.6f,-16},{R_WR,.6f,16},{R_QB,1.4f,0},{R_RB,6,0}},
 /*PISTOL*/ {{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_WR,.6f,-17},{R_WR,.6f,17},{R_WR,1.6f,10},{R_QB,3.8f,0},{R_RB,6.5f,0}},
 /*SPREAD*/ {{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_WR,.6f,-18},{R_WR,1.6f,-10},{R_WR,1.6f,10},{R_WR,.6f,18},{R_QB,5,0},{R_RB,5.5f,-1.8f}},
};
static const char *OFF_NAME[5]={"SHOTGUN","I-FORM","SINGLEBACK","PISTOL","SPREAD"};
static const FSlot DEF[4][11]={
 /*4-3*/   {{R_DL,.6f,-3.4f},{R_DL,.6f,-1.1f},{R_DL,.6f,1.1f},{R_DL,.6f,3.4f},{R_LB,4,-5.5f},{R_LB,4,0},{R_LB,4,5.5f},{R_CB,6,-17},{R_CB,6,17},{R_S,12,-6},{R_S,12,6}},
 /*3-4*/   {{R_DL,.6f,-2.8f},{R_DL,.6f,0},{R_DL,.6f,2.8f},{R_LB,3.8f,-8},{R_LB,3.8f,-3},{R_LB,3.8f,3},{R_LB,3.8f,8},{R_CB,6,-17},{R_CB,6,17},{R_S,12,-6},{R_S,12,6}},
 /*NICKEL*/ {{R_DL,.6f,-3.4f},{R_DL,.6f,-1.1f},{R_DL,.6f,1.1f},{R_DL,.6f,3.4f},{R_LB,4,-3.5f},{R_LB,4,3.5f},{R_CB,6,-17},{R_CB,6,17},{R_CB,5,10},{R_S,12,-6},{R_S,12,6}},
 /*DIME*/   {{R_DL,.6f,-3.4f},{R_DL,.6f,-1.1f},{R_DL,.6f,1.1f},{R_DL,.6f,3.4f},{R_LB,4,0},{R_CB,6,-17},{R_CB,6,17},{R_CB,5,-10},{R_CB,5,10},{R_S,12,-7},{R_S,12,7}},
};
static const char *DEF_NAME[4]={"4-3","3-4","NICKEL","DIME"};
static const Kit KITS[6]={
 {RGBA(150,20,30,255),RGBA(170,25,35,255),RGBA(235,235,235,255),RGBA(255,255,255,255),RGBA(255,255,255,255),RGBA(235,235,235,255),RGBA(240,240,240,255),RGBA(210,210,210,255),"CRIMSON/WHITE"},
 {RGBA(20,30,80,255),RGBA(25,40,105,255),RGBA(225,175,40,255),RGBA(235,185,40,255),RGBA(235,185,40,255),RGBA(25,40,105,255),RGBA(235,185,40,255),RGBA(210,210,210,255),"NAVY/GOLD"},
 {RGBA(240,110,20,255),RGBA(240,110,20,255),RGBA(20,60,150,255),RGBA(20,60,150,255),RGBA(255,255,255,255),RGBA(240,110,20,255),RGBA(20,60,150,255),RGBA(210,210,210,255),"ORANGE/BLUE"},
 {RGBA(20,90,50,255),RGBA(25,105,55,255),RGBA(235,235,235,255),RGBA(255,255,255,255),RGBA(255,255,255,255),RGBA(235,235,235,255),RGBA(240,240,240,255),RGBA(210,210,210,255),"FOREST/WHITE"},
 {RGBA(25,25,28,255),RGBA(235,235,235,255),RGBA(30,30,34,255),RGBA(200,170,60,255),RGBA(20,20,24,255),RGBA(30,30,34,255),RGBA(200,170,60,255),RGBA(200,170,60,255),"WHITE/BLACK"},
 {RGBA(90,30,130,255),RGBA(100,35,145,255),RGBA(235,190,50,255),RGBA(235,190,50,255),RGBA(235,190,50,255),RGBA(100,35,145,255),RGBA(235,190,50,255),RGBA(210,210,210,255),"PURPLE/GOLD"},
};
static const char *CAM_NAME[5]={"BROADCAST","GAMEPLAY","PASSING","DEFENSIVE","REPLAY"};
static const char *ABBR[6]={"CRM","NVY","ORG","FOR","BLK","PUR"};

static Player P[22]; static int off_f, def_f, kitO=0, kitD=1, sel, camMode, forcedClip, tmpl, night, weather, help=1;
static StadiumCfg cfg; static Cam cam; static float focusX, focusZ, camT, tsim; static int cam_init;
static float ballx=0;

static void apply_cfg(void){
  cfg.tmpl=tmpl; cfg.night=night; cfg.weather=weather;
  cfg.colA=KITS[kitO].helmet; cfg.colB=KITS[kitD].helmet; cfg.scoreA=0; cfg.scoreB=0;
  strcpy(cfg.abbrA,ABBR[kitO]); strcpy(cfg.abbrB,ABBR[kitD]);
  stadium_configure(&cfg);
}
static void line_up(void){
  static const int num[R_COUNT]={12,22,44,81,86,62,91,54,24,31,3};
  int n=0, qb=0;
  for(int i=0;i<11;i++){ const FSlot*s=&OFF[off_f][i]; player_init(&P[n],s->r,num[s->r]+i%3*(s->r==R_OL?1:0)+ (s->r==R_WR?i%3*4:0),0,ballx-s->back,s->z,1.5708f,n*7+off_f); if(s->r==R_QB) qb=n;
    if(s->r==R_OL) player_set_clip(&P[n],A_STANCE3); n++; }
  for(int i=0;i<11;i++){ const FSlot*s=&DEF[def_f][i]; player_init(&P[n],s->r,num[s->r]+i%4*(s->r==R_DL?3:1),1,ballx+s->back,s->z,-1.5708f,n*7+def_f+50);
    if(s->r==R_DL) player_set_clip(&P[n],A_STANCE3); n++; }
  sel=qb; forcedClip=0;
}
void scene_init(void){ off_f=def_f=0; kitO=0; kitD=1; tmpl=0; night=0; weather=0; camMode=0; cam_init=0; line_up(); apply_cfg(); }

int scene_update(const Pad *p){
  const float dt=1.f/30; tsim+=dt;
  if(p->pressed&PSP_CTRL_START) return 1;
  if(p->pressed&PSP_CTRL_LTRIGGER) camMode=(camMode+4)%5;
  if(p->pressed&PSP_CTRL_RTRIGGER) camMode=(camMode+1)%5;
  if(p->pressed&PSP_CTRL_CROSS) { sel=(sel+1)%22; forcedClip=0; audio_play(SFX_BLIP); }
  if(p->pressed&PSP_CTRL_CIRCLE){ forcedClip=(forcedClip+1)%(A_COUNT+1); P[sel].clipT=0; }
  if(p->pressed&PSP_CTRL_SQUARE){ off_f=(off_f+1)%5; def_f=(def_f+ (off_f==0))%4; line_up(); audio_play(SFX_BLIP); }
  if(p->pressed&PSP_CTRL_TRIANGLE){ tmpl=(tmpl+1)%4; apply_cfg(); }
  if(p->pressed&PSP_CTRL_UP){ night^=1; apply_cfg(); }
  if(p->pressed&PSP_CTRL_DOWN){ weather=(weather+1)%WX_COUNT; apply_cfg(); }
  if(p->pressed&PSP_CTRL_RIGHT){ kitO=(kitO+1)%6; apply_cfg(); }
  if(p->pressed&PSP_CTRL_LEFT){ kitD=(kitD+1)%6; apply_cfg(); }
  if(p->pressed&PSP_CTRL_SELECT) help^=1;
  /* controlled player: analog relative to camera ground direction */
  Player *c=&P[sel];
  float fx=cam.target[0]-cam.eye[0], fz=cam.target[2]-cam.eye[2]; float fl=sqrtf(fx*fx+fz*fz); if(fl<0.01f){fx=1;fz=0;fl=1;} fx/=fl; fz/=fl;
  float rx=-fz, rz=fx;
  float ix=p->lx/127.f, iy=-p->ly/127.f; float mag=sqrtf(ix*ix+iy*iy); if(mag>1) mag=1;
  float dx=fx*iy+rx*ix, dz=fz*iy+rz*ix;
  float spd = mag<0.12f?0: mag<0.45f?2.2f : mag<0.85f?6.4f : 9.0f;
  if(mag>0.12f){ float inv=1.f/sqrtf(dx*dx+dz*dz); dx*=inv; dz*=inv; }
  float tvx=dx*spd, tvz=dz*spd; float k=1.f-expf(-8.f*dt);
  c->vx+=(tvx-c->vx)*k; c->vz+=(tvz-c->vz)*k;
  float cs=sqrtf(c->vx*c->vx+c->vz*c->vz);
  if(cs>0.4f){ float want=atan2f(c->vx,c->vz); float df=want-c->face; while(df>3.14159f)df-=6.2832f; while(df<-3.14159f)df+=6.2832f; c->face+=df*(1.f-expf(-10.f*dt)); }
  if(forcedClip>0){ player_set_clip(c,(AnimId)(forcedClip-1)); if(anim_duration(c->clip)>0 && c->clipT>anim_duration(c->clip)+0.8f) c->clipT=0; }
  else {
    AnimId a; if(cs>7.5f) a=A_SPRINT; else if(cs>4.0f) a=A_RUN; else if(cs>0.8f) a=A_WALK; else a=(c->role==R_OL||c->role==R_DL)?A_STANCE3:A_STAND;
    player_set_clip(c,a);
  }
  if(c->x>59) c->x=59; if(c->x<-59) c->x=-59; if(c->z>26) c->z=26; if(c->z<-26) c->z=-26;
  for(int i=0;i<22;i++){ if(i!=sel){ Player*o=&P[i]; if(o->clip==A_STANCE3||o->clip==A_STAND){} else player_set_clip(o,A_STAND); } player_update(&P[i],dt); }
  /* camera */
  focusX+=(c->x-focusX)*0.12f; focusZ+=(c->z-focusZ)*0.12f; if(!cam_init){ focusX=c->x; focusZ=c->z; }
  Cam t; float px=focusX, pz=focusZ;
  switch(camMode){
    case 0: t=(Cam){{px*0.85f,25,53},{px*0.85f,0,1},30}; break;
    case 1: t=(Cam){{px-11,7.5f,pz*0.9f},{px+10,0.6f,pz*0.9f},55}; break;
    case 2: t=(Cam){{px-6,3.0f,pz},{px+14,1.6f,pz},62}; break;
    case 3: t=(Cam){{px+12,6,pz},{px-9,0.8f,pz},55}; break;
    default: camT+=dt*0.7f; t=(Cam){{px+cosf(camT)*11,4.5f,pz+sinf(camT)*11},{px,1.2f,pz},50}; break;
  }
  if(!cam_init){ cam=t; cam_init=1; } else { float kk=0.14f; for(int i=0;i<3;i++){ cam.eye[i]+=(t.eye[i]-cam.eye[i])*kk; cam.target[i]+=(t.target[i]-cam.target[i])*kk; } cam.fov+=(t.fov-cam.fov)*kk; }
  return 0;
}
static void draw_ball(const M4 *h){
  M4 b=*h; g3_box(&b,0,0,0.12f,0.17f,0.17f,0.34f,RGBA(120,62,28,255)); g3_box(&b,0,0,0.30f,0.12f,0.12f,0.12f,RGBA(110,56,24,255)); g3_box(&b,0,0,-0.06f,0.12f,0.12f,0.12f,RGBA(110,56,24,255)); g3_box(&b,0,0.09f,0.12f,0.03f,0.02f,0.2f,RGBA(240,240,240,255));
}
void scene_draw(void){
  stadium_draw_sky();
  g3_begin(&cam);
  stadium_draw(&cam,tsim);
  float sa=cfg.night?0.45f:(cfg.weather?0.25f:0.5f);
  for(int i=0;i<22;i++) player_draw_shadow(&P[i],sa);
  for(int i=0;i<22;i++) player_draw(&P[i],P[i].team==0?&KITS[kitO]:&KITS[kitD]);
  draw_ball(&P[sel].handR);
  stadium_draw_weather(&cam,tsim);
  int tris=g3_tris; if((g_frame%60)==0) printf("[CFD] scene tris=%d\n",tris);
  g3_end(); sceGuEnable(GU_BLEND);
  /* HUD */
  gfx_rect(0,0,480,18,RGBA(0,0,0,170));
  char b[96]; snprintf(b,sizeof b,"%s CAM  |  %s  |  %s %s",CAM_NAME[camMode],stadium_tmpl_name[tmpl],cfg.night?"NIGHT":"DAY",weather_name[weather]);
  gfx_text(6,1,RGBA(255,255,255,255),b);
  gfx_rect(0,254,480,18,RGBA(0,0,0,170));
  snprintf(b,sizeof b,"#%d %s  %s  | OFF %s %s  DEF %s %s | %dk tris",P[sel].number,role_name[P[sel].role],forcedClip?anim_name[forcedClip-1]:"AUTO",OFF_NAME[off_f],KITS[kitO].name,DEF_NAME[def_f],KITS[kitD].name,tris/1000);
  gfx_text(6,255,RGBA(255,196,0,255),b);
  if(help){ gfx_rect(250,22,226,92,RGBA(0,0,0,170));
    const char*h[]={"ANALOG move  X next player","L/R camera  O animation","SQ formation  TRI stadium","UP day/night  DOWN weather","LEFT/RIGHT kits  SEL help","START menu"};
    for(int i=0;i<6;i++) gfx_text(256,24+i*14,RGBA(230,230,230,255),h[i]); }
}
