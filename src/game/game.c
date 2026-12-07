/* Phase 1 shell: modern main menu on a stadium-backdrop, input + audio test. Gameplay modes are NOT implemented yet. */
#include <pspctrl.h>
#include <stdio.h>
#include "../core/cfd.h"

static const char *items[]={"PLAY NOW","DYNASTY","ROAD TO GLORY","TOURNAMENT","TEAM CREATOR","PLAYER CREATOR","ROSTER EDITOR","UNIFORM CREATOR","REALIGNMENT","SAVE SLOTS","3D VIEWER (DEV)"};
#define NI 11
static int sel, in3d; static char status[64]="";
void scene_init(void); int scene_update(const Pad*); void scene_draw(void);
void gamescene_init(void); int gamescene_update(const Pad*); void gamescene_draw(void);
static int ingame, ined, indyn, inrtg, intn, inslot;
void slots_open(void); int slots_update(const Pad*); void slots_draw(void); void settings_load(void);
void tourney_open(void); int tourney_update(const Pad*); void tourney_draw(void);
void rtg_open(void); int rtg_update(const Pad*); void rtg_draw(void);
void dynasty_open(void); int dynasty_update(const Pad*); void dynasty_draw(void);
void editors_open(int m); int editors_update(const Pad*); void editors_draw(void);

void teams_load(void);
void custom_init(void);
void game_init(void){ settings_load(); teams_load(); custom_init(); }
void game_update(const Pad *p){
  if(ingame){ if(gamescene_update(p)) ingame=0; return; }
  if(inslot){ if(slots_update(p)) inslot=0; return; }
  if(intn){ if(tourney_update(p)) intn=0; return; }
  if(inrtg){ if(rtg_update(p)) inrtg=0; return; }
  if(indyn){ if(dynasty_update(p)) indyn=0; return; }
  if(ined){ if(editors_update(p)) ined=0; return; }
  if(in3d){ if(scene_update(p)) in3d=0; return; }
  if(p->pressed&PSP_CTRL_DOWN){ sel=(sel+1)%NI; audio_play(SFX_BLIP); }
  if(p->pressed&PSP_CTRL_UP){ sel=(sel+NI-1)%NI; audio_play(SFX_BLIP); }
  if(p->pressed&PSP_CTRL_CROSS && sel==0){ gamescene_init(); ingame=1; audio_play(SFX_WHISTLE); }
  else if(p->pressed&PSP_CTRL_CROSS && sel==9){ slots_open(); inslot=1; audio_play(SFX_BLIP); }
  else if(p->pressed&PSP_CTRL_CROSS && sel==3){ tourney_open(); intn=1; audio_play(SFX_BLIP); }
  else if(p->pressed&PSP_CTRL_CROSS && sel==2){ rtg_open(); inrtg=1; audio_play(SFX_BLIP); }
  else if(p->pressed&PSP_CTRL_CROSS && sel==1){ dynasty_open(); indyn=1; audio_play(SFX_BLIP); }
  else if(p->pressed&PSP_CTRL_CROSS && sel>=4 && sel<=8){ editors_open(sel-4); ined=1; }
  else if(p->pressed&PSP_CTRL_CROSS && sel==10){ scene_init(); in3d=1; }
  else if(p->pressed&PSP_CTRL_CROSS){ snprintf(status,sizeof status,"%s: not implemented yet",items[sel]); audio_play(SFX_WHISTLE); }
  if(p->pressed&PSP_CTRL_CIRCLE){ audio_play(SFX_THUD); }
  if(p->pressed&PSP_CTRL_TRIANGLE){ audio_play(SFX_CROWD); }
}
void game_draw(void){
  if(ingame){ gamescene_draw(); return; }
  if(inslot){ slots_draw(); return; }
  if(intn){ tourney_draw(); return; }
  if(inrtg){ rtg_draw(); return; }
  if(indyn){ dynasty_draw(); return; }
  if(ined){ editors_draw(); return; }
  if(in3d){ scene_draw(); return; }
  /* backdrop: night sky -> field green with yard lines */
  gfx_rect_grad(0,0,480,150,RGBA(8,12,28,255),RGBA(30,40,80,255));
  gfx_rect_grad(0,150,480,122,RGBA(18,80,34,255),RGBA(8,40,16,255));
  for(int i=0;i<10;i++) gfx_rect(20+i*46,150+i*2,2,122-i*2,RGBA(255,255,255,40));
  /* title */
  gfx_rect(0,0,480,44,RGBA(0,0,0,170)); gfx_rect(0,44,480,2,RGBA(255,196,0,255));
  gfx_text(14,6,RGBA(255,255,255,255),"COLLEGE FOOTBALL");
  gfx_text(14,22,RGBA(255,196,0,255),"DYNASTY");
  /* menu panel */
  gfx_rect(250,48,222,200,RGBA(0,0,0,175));
  for(int i=0;i<NI;i++){
    float y=52+i*17.5f;
    if(i==sel){ gfx_rect_grad(254,y,214,16,RGBA(255,196,0,255),RGBA(200,140,0,255)); gfx_text(262,y+1,RGBA(10,10,10,255),items[i]); }
    else gfx_text(262,y+1,RGBA(230,230,230,255),items[i]);
  }
  char b[64]; snprintf(b,sizeof b,"v1.0 RC  frame %u",(unsigned)g_frame);
  gfx_text(8,254,RGBA(200,200,200,255),b);
  if(status[0]) gfx_text(8,236,RGBA(255,120,120,255),status);
}
