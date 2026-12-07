/* Save slots: three slots, each a folder ms0:/PSP/SAVEDATA/CFDSLOT<n>/ holding CUSTOM.DAT, DYNASTY.DAT, RTG.DAT, TOURN.DAT. Last slot kept in CFDSETT/SETTINGS.DAT. */
#include <stdio.h>
#include <string.h>
#include <pspctrl.h>
#include <pspiofilemgr.h>
#include "cfd.h"
#include "../data/teams.h"
#include "../data/custom.h"
int g_slot;
#define NSLOTS 3
const char *save_path(const char *file){ static char p[96]; snprintf(p,sizeof p,"ms0:/PSP/SAVEDATA/CFDSLOT%d/%s",g_slot+1,file); return p; }
static void mk(int slot){ char d[80]; sceIoMkdir("ms0:/PSP",0777); sceIoMkdir("ms0:/PSP/SAVEDATA",0777); snprintf(d,sizeof d,"ms0:/PSP/SAVEDATA/CFDSLOT%d",slot+1); sceIoMkdir(d,0777); }
void save_mkdir(void){ mk(g_slot); }
static int has(int slot,const char *f){ char p[96]; snprintf(p,sizeof p,"ms0:/PSP/SAVEDATA/CFDSLOT%d/%s",slot+1,f); SceIoStat st; return sceIoGetstat(p,&st)>=0; }
static int fsize(int slot,const char *f){ char p[96]; snprintf(p,sizeof p,"ms0:/PSP/SAVEDATA/CFDSLOT%d/%s",slot+1,f); SceIoStat st; return sceIoGetstat(p,&st)>=0?(int)st.st_size:0; }
static void del(int slot){ static const char *fs[4]={"CUSTOM.DAT","DYNASTY.DAT","RTG.DAT","TOURN.DAT"}; for(int i=0;i<4;i++){ char p[96]; snprintf(p,sizeof p,"ms0:/PSP/SAVEDATA/CFDSLOT%d/%s",slot+1,fs[i]); sceIoRemove(p); } }
#define SETFILE "ms0:/PSP/SAVEDATA/CFDSETT/SETTINGS.DAT"
void settings_save(void){ sceIoMkdir("ms0:/PSP",0777); sceIoMkdir("ms0:/PSP/SAVEDATA",0777); sceIoMkdir("ms0:/PSP/SAVEDATA/CFDSETT",0777); FILE *f=fopen(SETFILE,"wb"); if(!f) return; uint32_t h[3]={0x43464753,1,(uint32_t)g_slot}; fwrite(h,sizeof h,1,f); fclose(f); }
void settings_load(void){ FILE *f=fopen(SETFILE,"rb"); if(!f) return; uint32_t h[3]; if(fread(h,sizeof h,1,f)==1&&h[0]==0x43464753&&h[1]==1&&h[2]<NSLOTS) g_slot=(int)h[2]; fclose(f); }
void slot_activate(int s){ g_slot=s; settings_save(); teams_load(); custom_init(); printf("[SAVE] active slot %d\n",g_slot+1); }

static int sel, confirmDel; static char msg[64]; static int msgT;
void slots_open(void){ sel=g_slot; confirmDel=0; msg[0]=0; }
int slots_update(const Pad *p){
  if(msgT>0) msgT--;
  if(p->pressed&PSP_CTRL_CIRCLE) return 1;
  if(p->pressed&PSP_CTRL_DOWN){ sel=(sel+1)%NSLOTS; confirmDel=0; audio_play(SFX_BLIP); } if(p->pressed&PSP_CTRL_UP){ sel=(sel+NSLOTS-1)%NSLOTS; confirmDel=0; audio_play(SFX_BLIP); }
  if(p->pressed&PSP_CTRL_CROSS){ if(sel!=g_slot){ slot_activate(sel); snprintf(msg,sizeof msg,"SLOT %d ACTIVE (data reloaded)",sel+1); } else snprintf(msg,sizeof msg,"SLOT %d IS ALREADY ACTIVE",sel+1); msgT=90; confirmDel=0; }
  if(p->pressed&PSP_CTRL_TRIANGLE){ if(!confirmDel){ confirmDel=1; snprintf(msg,sizeof msg,"PRESS TRIANGLE AGAIN TO ERASE SLOT %d",sel+1); msgT=120; } else { del(sel); confirmDel=0; if(sel==g_slot){ teams_load(); custom_init(); } snprintf(msg,sizeof msg,"SLOT %d ERASED",sel+1); msgT=90; } }
  return 0;
}
void slots_draw(void){
  gfx_rect_grad(0,0,480,272,RGBA(10,16,36,255),RGBA(4,6,16,255)); gfx_rect(0,0,480,24,RGBA(0,0,0,200)); gfx_rect(0,24,480,2,RGBA(255,196,0,255)); gfx_text(8,5,RGBA(255,214,0,255),"SAVE SLOTS");
  static const char *fn[4]={"CUSTOM.DAT","DYNASTY.DAT","RTG.DAT","TOURN.DAT"}, *ln[4]={"CUSTOM","DYNASTY","RTG","TOURNEY"};
  for(int s=0;s<NSLOTS;s++){ float y=36+s*66; int on=(s==sel); gfx_rect(8,y,464,60,on?RGBA(255,196,0,60):RGBA(255,255,255,18)); if(on) gfx_rect(8,y,4,60,RGBA(255,196,0,255));
    char b[64]; snprintf(b,sizeof b,"SLOT %d%s",s+1,s==g_slot?"  (ACTIVE)":""); gfx_text(20,y+4,s==g_slot?RGBA(120,255,150,255):RGBA(255,255,255,255),b);
    int any=0; for(int i=0;i<4;i++){ int h=has(s,fn[i]); any|=h; float x=20+i*112; gfx_rect(x,y+26,106,28,h?RGBA(40,110,60,230):RGBA(40,40,50,200)); gfx_text(x+4,y+28,h?RGBA(255,255,255,255):RGBA(120,120,130,255),ln[i]); if(h){ snprintf(b,sizeof b,"%d KB",(fsize(s,fn[i])+1023)/1024); gfx_text(x+4,y+41,RGBA(190,220,200,255),b); } else gfx_text(x+4,y+41,RGBA(110,110,120,255),"empty"); }
    if(!any) gfx_text(300,y+4,RGBA(150,160,180,255),"EMPTY SLOT"); }
  gfx_rect(0,250,480,22,RGBA(0,0,0,190)); gfx_text(6,254,RGBA(210,210,210,255),"X activate  TRI erase  O back"); if(msgT>0){ gfx_rect(0,232,480,16,RGBA(0,50,20,230)); gfx_text(8,233,RGBA(120,255,150,255),msg); }
}
