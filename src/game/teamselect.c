/* Team select screen: conference tabs + scrolling school list + info panel. Original generated emblems (no real logos). */
#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "../core/cfd.h"
#include "../data/teams.h"
#include "stadium.h"
#include "fb.h"

static int conf_i;            /* g_nconf = ALL */
static int idx[MAX_UNIV], nidx, cur, top;
static int stage;             /* 0 = pick your team, 1 = pick opponent */
static int pick0;
static const char *title_[3]={"SELECT YOUR TEAM","SELECT OPPONENT","SELECT TEAM TO EDIT"};

static void rebuild(int keep){
  nidx=0; for(int i=0;i<g_nuniv;i++) if(conf_i==g_nconf||g_univ[i].conf==conf_i) idx[nidx++]=i;
  cur=0; for(int k=0;k<nidx;k++) if(idx[k]==keep) cur=k; top=cur>5?cur-5:0;
}
void teamselect_open(int st,int first,int current){ stage=st; pick0=first; conf_i=g_univ[current].conf; rebuild(current); }
static uint32_t lum(uint32_t c){ return ((c&255)*30+((c>>8)&255)*59+((c>>16)&255)*11)/100; }
void emblem_draw(float x,float y,float s,const Univ *u){
  uint32_t a=u->c1,b=u->c2; gfx_rect(x,y,s,s*1.1f,b); gfx_rect(x+s*.08f,y+s*.08f,s*.84f,s*.94f,a);
  gfx_rect(x+s*.08f,y+s*.52f,s*.84f,s*.1f,b);
  uint32_t t=lum(a)>140?RGBA(10,10,10,255):RGBA(255,255,255,255); int w=gfx_text_width(u->abbr); gfx_text(x+s/2-w/2,y+s*.2f,t,u->abbr);
}
/* returns 0 = running, 1 = confirmed (out = chosen index), -1 = cancelled */
int teamselect_update(const Pad *p,int *out){
  if(p->pressed&PSP_CTRL_CIRCLE) return -1;
  int ch=0; if(p->pressed&PSP_CTRL_LTRIGGER){ conf_i=(conf_i+g_nconf)%(g_nconf+1); ch=1; } if(p->pressed&PSP_CTRL_RTRIGGER){ conf_i=(conf_i+1)%(g_nconf+1); ch=1; }
  if(ch){ rebuild(-1); audio_play(SFX_BLIP); }
  if(p->pressed&PSP_CTRL_DOWN){ cur=(cur+1)%nidx; audio_play(SFX_BLIP); } if(p->pressed&PSP_CTRL_UP){ cur=(cur+nidx-1)%nidx; audio_play(SFX_BLIP); }
  if(p->pressed&PSP_CTRL_RIGHT){ cur=cur+8<nidx?cur+8:nidx-1; audio_play(SFX_BLIP); } if(p->pressed&PSP_CTRL_LEFT){ cur=cur>=8?cur-8:0; audio_play(SFX_BLIP); }
  if(p->pressed&PSP_CTRL_SQUARE){ cur=(g_frame*7+cur*13)%nidx; audio_play(SFX_BLIP); }
  if(cur<top) top=cur; if(cur>top+10) top=cur-10;
  if((p->pressed&PSP_CTRL_CROSS)&&nidx){ if(stage==1&&idx[cur]==pick0){ audio_play(SFX_WHISTLE); return 0; } *out=idx[cur]; audio_play(SFX_WHISTLE); return 1; }
  return 0;
}
void teamselect_draw(void){
  gfx_rect_grad(0,0,480,272,RGBA(10,16,36,255),RGBA(4,6,16,255));
  gfx_rect(0,0,480,24,RGBA(0,0,0,200)); gfx_rect(0,24,480,2,RGBA(255,196,0,255)); gfx_text(8,5,RGBA(255,214,0,255),title_[stage]);
  char b[64]; const char *cn=conf_i==g_nconf?"ALL FBS":g_conf[conf_i]; snprintf(b,sizeof b,"< %s >  (%d)",cn,nidx); gfx_text(472-gfx_text_width(b),5,RGBA(255,255,255,255),b);
  for(int r=0;r<11;r++){ int k=top+r; if(k>=nidx) break; const Univ *u=&g_univ[idx[k]]; float y=30+r*19;
    int dis=(stage==1&&idx[k]==pick0);
    if(k==cur){ gfx_rect_grad(6,y,236,18,RGBA(255,196,0,255),RGBA(205,145,0,255)); } else gfx_rect(6,y,236,18,RGBA(255,255,255,k&1?10:22));
    gfx_rect(8,y+2,6,14,u->c1); gfx_rect(14,y+2,3,14,u->c2);
    uint32_t tc=k==cur?RGBA(10,10,10,255):dis?RGBA(120,120,120,255):RGBA(235,235,235,255);
    gfx_text(22,y+2,tc,u->name); snprintf(b,sizeof b,"%d",u->ovr); gfx_text(236-gfx_text_width(b),y+2,tc,b); }
  if(nidx>11){ float h=206.f*11/nidx; float yy=30+(206.f-h)*top/(float)(nidx-11>0?nidx-11:1); gfx_rect(244,30,3,209,RGBA(255,255,255,30)); gfx_rect(244,yy,3,h,RGBA(255,196,0,255)); }
  const Univ *u=&g_univ[idx[cur]];
  gfx_rect(256,30,218,209,RGBA(0,0,0,160)); gfx_rect(256,30,218,4,u->c1); gfx_rect(256,34,218,2,u->c2);
  emblem_draw(266,44,64,u);
  gfx_text(340,46,RGBA(255,255,255,255),u->name); gfx_text(340,62,RGBA(255,214,0,255),u->mascot); gfx_text(340,78,RGBA(170,180,200,255),g_conf[u->conf]);
  gfx_text(340,94,RGBA(170,180,200,255),u->abbr);
  gfx_text(266,124,RGBA(220,220,220,255),"OVERALL"); gfx_rect(340,126,120,8,RGBA(255,255,255,30)); float w=120.f*(u->ovr-40)/60.f; if(w<2) w=2; gfx_rect(340,126,w,8,u->ovr>=80?RGBA(80,220,110,255):u->ovr>=65?RGBA(240,200,60,255):RGBA(230,100,80,255));
  snprintf(b,sizeof b,"%d",u->ovr); gfx_text(466-gfx_text_width(b),136,RGBA(255,255,255,255),b);
  gfx_text(266,152,RGBA(220,220,220,255),"STADIUM"); gfx_text(266,166,RGBA(255,255,255,255),stadium_tmpl_name[u->stad]);
  gfx_text(266,188,RGBA(220,220,220,255),"COLORS"); gfx_rect(340,188,40,12,u->c1); gfx_rect(384,188,40,12,u->c2);
  if(stage==1){ const Univ *y=&g_univ[pick0]; snprintf(b,sizeof b,"YOU: %s (%d)",y->name,y->ovr); gfx_text(266,214,RGBA(120,200,255,255),b); }
  gfx_text(8,248,RGBA(200,200,200,255),"UP/DN scroll  L/R conference  </> page  SQ random");
  gfx_text(8,260,RGBA(200,200,200,255),"X select   O back");
}
