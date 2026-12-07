/* Dynasty mode UI: start/continue, hub, schedule, standings, top 25, scores, roster, recruiting, history, settings. */
#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include "../core/cfd.h"
#include "../data/teams.h"
#include "dynasty.h"

void teamselect_open(int st,int first,int current); int teamselect_update(const Pad*,int*); void teamselect_draw(void); void emblem_draw(float,float,float,const Univ*);
void gamescene_dynasty(int home,int away,int host,int qi,int diff,int autop); int gamescene_update(const Pad*); void gamescene_draw(void); int gamescene_result(int *a,int *b);
enum { DS_START,DS_PICK,DS_HUB,DS_SCHED,DS_STAND,DS_TOP,DS_SCORES,DS_ROSTER,DS_RECRUIT,DS_HIST,DS_SET,DS_PLAY,DS_RESULT };
static int ds, sel, top, confv, scoreStage, hasSave; static char msg[64]; static int msgT; static char resline[2][96];
static int pend_opp, pend_home, pend_pg;
static const int QL[]={1,2,3,5,7,10};
static int rep(const Pad *p,uint32_t m){ static int hold[16]; int b=0; while(!((m>>b)&1)) b++; int id=b&15; if(p->pressed&m){ hold[id]=0; return 1; } if(p->held&m){ hold[id]++; return hold[id]>14&&(hold[id]%3)==0; } return 0; }
static void say(const char *s){ snprintf(msg,sizeof msg,"%s",s); msgT=90; }
static int ranks[MAX_UNIV];
static int rank_of(int u){ for(int i=0;i<D.nuniv;i++) if(ranks[i]==u) return i+1; return 99; }
static void refresh_ranks(void){ dyn_rank(ranks,D.nuniv); }

void dynasty_open(void){ ds=DS_START; sel=0; hasSave=dyn_exists(); msg[0]=0; }

/* hub items */
enum { H_PLAY,H_SIM,H_SEASON,H_SCHED,H_STAND,H_TOP,H_SCORES,H_ROSTER,H_HIST,H_SET,H_SAVE,H_SUMM,H_REC,H_FIN,H_RECV };
typedef struct { const char *l; int id; } HItem; static HItem hub[16]; static int nhub;
static void build_hub(void){
  nhub=0; int o,h,p; int ug=(D.stage<=18)&&dyn_user_game(&o,&h,&p);
  if(D.stage<=18){ hub[nhub++]=(HItem){ug?"PLAY GAME (3D)":"BYE WEEK - ADVANCE",H_PLAY}; hub[nhub++]=(HItem){ug?"SIM THIS GAME":"SIM THIS WEEK",H_SIM}; hub[nhub++]=(HItem){"SIM TO END OF SEASON",H_SEASON}; }
  else if(D.stage==19) hub[nhub++]=(HItem){"GO TO RECRUITING",H_REC};
  else { hub[nhub++]=(HItem){"RECRUITING BOARD",H_RECV}; hub[nhub++]=(HItem){"FINISH RECRUITING > NEW SEASON",H_FIN}; }
  hub[nhub++]=(HItem){"SCHEDULE",H_SCHED}; hub[nhub++]=(HItem){"STANDINGS",H_STAND}; hub[nhub++]=(HItem){"TOP 25 RANKINGS",H_TOP}; hub[nhub++]=(HItem){"SCORES",H_SCORES};
  hub[nhub++]=(HItem){"MY ROSTER",H_ROSTER}; hub[nhub++]=(HItem){"HISTORY",H_HIST}; hub[nhub++]=(HItem){"SETTINGS",H_SET}; hub[nhub++]=(HItem){"SAVE & EXIT",H_SAVE};
}
static void to_hub(void){ ds=DS_HUB; sel=0; top=0; refresh_ranks(); build_hub(); }
static void after_stage(void){ dyn_save(); to_hub(); }
static int playing_started;
static void launch_game(void){
  int o,h,p; if(!dyn_user_game(&o,&h,&p)) return; pend_opp=o; pend_home=h; pend_pg=p;
  int host=h?D.user:o; gamescene_dynasty(D.user,o,host,D.qlen_i,D.diff,D.autop); ds=DS_PLAY; playing_started=1;
}
static void hub_action(int id){
  switch(id){
    case H_PLAY: { int o,h,p; if(D.stage<=18&&dyn_user_game(&o,&h,&p)) launch_game(); else { dyn_finish_stage(); scoreStage=D.stage-1; after_stage(); } break; }
    case H_SIM: dyn_sim_stage(); scoreStage=D.stage-1; after_stage(); say("GAME SIMULATED"); break;
    case H_SEASON: dyn_sim_season(); after_stage(); say("SEASON SIMULATED"); break;
    case H_SCHED: ds=DS_SCHED; sel=0; top=0; break; case H_STAND: ds=DS_STAND; confv=g_univ[D.user].conf; sel=0; top=0; break;
    case H_TOP: ds=DS_TOP; sel=0; top=0; break; case H_SCORES: ds=DS_SCORES; scoreStage=D.stage>0?(D.stage>18?18:D.stage-1):0; sel=0; top=0; break;
    case H_ROSTER: ds=DS_ROSTER; sel=0; top=0; break; case H_HIST: ds=DS_HIST; sel=0; top=0; break; case H_SET: ds=DS_SET; sel=0; break;
    case H_REC: D.stage=20; dyn_make_prospects(); dyn_save(); to_hub(); break;
    case H_RECV: ds=DS_RECRUIT; sel=0; top=0; break;
    case H_FIN: dyn_finish_recruiting(); to_hub(); say("NEW SEASON"); break;
    case H_SAVE: dyn_save(); break;
  }
}
/* returns 1 to leave dynasty mode */
int dynasty_update(const Pad *p){
  if(msgT>0) msgT--;
  if(ds==DS_PLAY){
    if(gamescene_update(p)){ int a,b; if(gamescene_result(&a,&b)){ dyn_record_user(a,b); int us=a,os=b; snprintf(resline[0],96,"%s %d - %s %d",g_univ[D.user].abbr,us,g_univ[pend_opp].abbr,os); snprintf(resline[1],96,"%s",us>os?"VICTORY!":"DEFEAT"); printf("[DYN] user game final: %s\n",resline[0]); scoreStage=D.stage; dyn_finish_stage(); dyn_save(); ds=DS_RESULT; } else to_hub(); }
    return 0; }
  if(ds==DS_RESULT){ if(p->pressed&(PSP_CTRL_CROSS|PSP_CTRL_CIRCLE)){ to_hub(); } return 0; }
  if(ds==DS_START){
    int n=hasSave?3:2; if(p->pressed&PSP_CTRL_DOWN) sel=(sel+1)%n; if(p->pressed&PSP_CTRL_UP) sel=(sel+n-1)%n;
    if(p->pressed&PSP_CTRL_CIRCLE) return 1;
    if(p->pressed&PSP_CTRL_CROSS){ int act=hasSave?sel:sel+1; /* 0 continue, 1 new, 2 back */
      if(act==0){ if(dyn_load()){ dyn_enter(); to_hub(); } else say("LOAD FAILED"); }
      else if(act==1){ ds=DS_PICK; teamselect_open(0,0,0); } else return 1; }
    return 0; }
  if(ds==DS_PICK){ int o; int r=teamselect_update(p,&o); if(r<0) ds=DS_START; else if(r>0){ dyn_new(o,2025); dyn_enter(); dyn_save(); to_hub(); } return 0; }
  if(p->pressed&PSP_CTRL_CIRCLE&&ds!=DS_HUB){ to_hub(); return 0; }
  if(ds==DS_HUB){
    if(p->pressed&PSP_CTRL_DOWN) sel=(sel+1)%nhub; if(p->pressed&PSP_CTRL_UP) sel=(sel+nhub-1)%nhub;
    if(p->pressed&PSP_CTRL_SELECT){ D.autop^=1; if(D.autop) D.qlen_i=0; say(D.autop?"AUTO-PLAY ON (CPU plays your games, 1 min qtrs)":"AUTO-PLAY OFF"); }
    if(p->pressed&PSP_CTRL_CROSS) hub_action(hub[sel].id);
    if(hub[sel].id==H_SAVE&&(p->pressed&PSP_CTRL_CROSS)){ dyn_save(); dyn_exit(); return 1; }
    if(p->pressed&PSP_CTRL_CIRCLE){ dyn_save(); dyn_exit(); return 1; }
    return 0; }
  int n=0;
  switch(ds){
    case DS_STAND: { if(p->pressed&PSP_CTRL_RTRIGGER) confv=(confv+1)%D.nconf; if(p->pressed&PSP_CTRL_LTRIGGER) confv=(confv+D.nconf-1)%D.nconf; n=24; break; }
    case DS_TOP: n=25; break; case DS_ROSTER: n=NSLOT; break; case DS_RECRUIT: n=NPROS; break; case DS_HIST: n=D.nh?D.nh:1; break; case DS_SCHED: n=NWK+8; break;
    case DS_SCORES: { if(p->pressed&PSP_CTRL_RTRIGGER&&scoreStage<18){ scoreStage++; top=0; } if(p->pressed&PSP_CTRL_LTRIGGER&&scoreStage>0){ scoreStage--; top=0; } n=80; break; }
    case DS_SET: { if(rep(p,PSP_CTRL_DOWN)) sel=(sel+1)%3; if(rep(p,PSP_CTRL_UP)) sel=(sel+2)%3; int d=0; if(p->pressed&PSP_CTRL_RIGHT) d=1; if(p->pressed&PSP_CTRL_LEFT) d=-1;
      if(d){ if(sel==0) D.qlen_i=(D.qlen_i+6+d)%6; else if(sel==1) D.diff=(D.diff+3+d)%3; else D.autop^=1; } return 0; }
  }
  if(ds==DS_RECRUIT&&(p->pressed&PSP_CTRL_CROSS)){ dyn_sign_toggle(sel); }
  if(rep(p,PSP_CTRL_DOWN)&&n) sel=(sel+1)%n; if(rep(p,PSP_CTRL_UP)&&n) sel=(sel+n-1)%n;
  if(sel<top) top=sel; if(sel>top+10) top=sel-10;
  return 0;
}

/* ---------- drawing ---------- */
static const uint32_t WHITE=RGBA(255,255,255,255), GOLD=RGBA(255,214,0,255), GREY=RGBA(170,180,200,255), BLK=RGBA(10,10,10,255);
static void bg(const char *t){ gfx_rect_grad(0,0,480,272,RGBA(10,16,36,255),RGBA(4,6,16,255)); gfx_rect(0,0,480,24,RGBA(0,0,0,200)); gfx_rect(0,24,480,2,RGBA(255,196,0,255)); gfx_text(8,5,GOLD,t); char b[48]; snprintf(b,sizeof b,"%d  %s",D.year,dyn_stage_name(D.stage)); if(ds>=DS_HUB){ gfx_text(472-gfx_text_width(b),5,WHITE,b); } }
static void footer(const char *a){ gfx_rect(0,250,480,22,RGBA(0,0,0,190)); gfx_text(6,254,RGBA(210,210,210,255),a); if(msgT>0){ gfx_rect(0,232,480,16,RGBA(0,50,20,230)); gfx_text(8,233,RGBA(120,255,150,255),msg); } }
static void row(int r,int sel_,uint32_t c1,uint32_t c2){ float y=30+r*19; if(sel_) gfx_rect_grad(4,y,472,18,RGBA(255,196,0,255),RGBA(205,145,0,255)); else gfx_rect(4,y,472,18,RGBA(255,255,255,r&1?10:20)); gfx_rect(8,y+2,6,14,c1); gfx_rect(14,y+2,3,14,c2); }
static void tx(int r,float x,int sel_,const char *s){ gfx_text(x,30+r*19+2,sel_?BLK:WHITE,s); }
static void txr(int r,float xr,int sel_,const char *s){ gfx_text(xr-gfx_text_width(s),30+r*19+2,sel_?BLK:WHITE,s); }
static const char *CLS[4]={"FR","SO","JR","SR"};
static void rec_str(char *b,int n,int u){ snprintf(b,n,"%d-%d",D.w[u],D.l[u]); }
void dynasty_draw(void){
  if(ds==DS_PLAY){ gamescene_draw(); return; }
  if(ds==DS_PICK){ teamselect_draw(); return; }
  char b[96];
  if(ds==DS_START){ gfx_rect_grad(0,0,480,272,RGBA(10,16,36,255),RGBA(4,6,16,255)); gfx_rect(0,0,480,24,RGBA(0,0,0,200)); gfx_rect(0,24,480,2,RGBA(255,196,0,255)); gfx_text(8,5,GOLD,"DYNASTY");
    const char *it[3]; int n=0; if(hasSave) it[n++]="CONTINUE DYNASTY"; it[n++]="NEW DYNASTY"; it[n++]="BACK";
    for(int i=0;i<n;i++){ float y=70+i*32; if(i==sel) gfx_rect_grad(100,y,280,28,RGBA(255,196,0,255),RGBA(205,145,0,255)); gfx_text(240-gfx_text_width(it[i])/2,y+7,i==sel?BLK:WHITE,it[i]); }
    gfx_text(60,190,GREY,"Single save slot (multi-slot saves arrive in Phase 8)"); footer("UP/DOWN select  X choose  O back"); return; }
  if(ds==DS_RESULT){ bg("FINAL"); gfx_rect(60,70,360,110,RGBA(0,0,0,170)); gfx_text(240-gfx_text_width(resline[0])/2,95,WHITE,resline[0]); gfx_text(240-gfx_text_width(resline[1])/2,125,GOLD,resline[1]);
    int a=0; (void)a; footer("X continue"); return; }
  bg("DYNASTY");
  const Univ *U=&g_univ[D.user];
  if(ds==DS_HUB){
    gfx_rect(4,30,236,216,RGBA(0,0,0,170)); emblem_draw(12,38,56,U);
    gfx_text(76,38,WHITE,U->name); gfx_text(76,54,GOLD,U->mascot); snprintf(b,sizeof b,"%d-%d  (%d-%d conf)",D.w[D.user],D.l[D.user],D.cw[D.user],D.cl[D.user]); gfx_text(76,70,WHITE,b);
    snprintf(b,sizeof b,"RANK #%d  OVR %d  PRESTIGE %d",rank_of(D.user),D.ovr[D.user],D.prest[D.user]); gfx_text(12,106,GREY,b);
    int o,h,pg; if(D.stage<=18&&dyn_user_game(&o,&h,&pg)){ snprintf(b,sizeof b,"%s %s%s",h?"vs":"at",g_univ[o].name,pg>=0?"":""); gfx_text(12,126,GOLD,"NEXT GAME"); gfx_text(12,142,WHITE,b); snprintf(b,sizeof b,"#%d  %d-%d  OVR %d",rank_of(o),D.w[o],D.l[o],D.ovr[o]); gfx_text(12,158,GREY,b); if(pg>=0) gfx_text(12,174,GOLD,dyn_round_name(D.ps[pg].round)); }
    else if(D.stage<=18) gfx_text(12,126,GREY,"No game this week.");
    else if(D.stage==19){ Hist *hh=&D.hist[D.nh-1]; gfx_text(12,126,GOLD,"SEASON COMPLETE"); snprintf(b,sizeof b,"CHAMPION: %s",hh->champ>=0?g_univ[hh->champ].name:"-"); gfx_text(12,142,WHITE,b); snprintf(b,sizeof b,"YOU: %d-%d",hh->uw,hh->ul); gfx_text(12,158,WHITE,b); gfx_text(12,174,GREY,hh->res); }
    else { snprintf(b,sizeof b,"RECRUITING POINTS: %d",D.points); gfx_text(12,126,GOLD,b); gfx_text(12,142,GREY,"Offer scholarships, then finish"); gfx_text(12,158,GREY,"to graduate seniors & start year"); }
    for(int i=0;i<nhub;i++){ float y=30+i*16.5f; if(i==sel) gfx_rect_grad(246,y,226,15,RGBA(255,196,0,255),RGBA(205,145,0,255)); gfx_text(252,y,i==sel?BLK:WHITE,hub[i].l); }
    footer("UP/DOWN select  X choose  SELECT auto-play  O save & exit"); return; }
  if(ds==DS_SET){ const char *rn[3]={"QUARTER LENGTH","DIFFICULTY","YOUR GAMES"}; char v[3][32]; snprintf(v[0],32,"%d MIN",QL[D.qlen_i]); snprintf(v[1],32,"%s",D.diff==0?"ROOKIE":D.diff==1?"VARSITY":"ALL-AMERICAN"); snprintf(v[2],32,"%s",D.autop?"AUTO-PLAY (CPU)":"YOU PLAY");
    for(int i=0;i<3;i++){ float y=60+i*30; if(i==sel) gfx_rect_grad(60,y,360,26,RGBA(255,196,0,255),RGBA(205,145,0,255)); gfx_text(76,y+6,i==sel?BLK:WHITE,rn[i]); gfx_text(410-gfx_text_width(v[i]),y+6,i==sel?BLK:WHITE,v[i]); }
    footer("UP/DOWN select  LEFT/RIGHT change  O back"); return; }
  if(ds==DS_SCHED){
    gfx_text(8,30,GREY,"WK  OPPONENT                      RESULT");
    for(int r=0;r<10;r++){ int k=top+r; if(k>=NWK+8) break; float y=48+r*19; int s=k==sel; if(s) gfx_rect(4,y,472,18,RGBA(255,196,0,255)); else gfx_rect(4,y,472,18,RGBA(255,255,255,r&1?10:20)); uint32_t c=s?BLK:WHITE;
      if(k<NWK){ SG *g=&D.sch[D.user][k]; snprintf(b,sizeof b,"%d",k+1); gfx_text(10,y+2,c,b); if(g->opp<0) gfx_text(46,y+2,c,"BYE"); else { snprintf(b,sizeof b,"%s%s (#%d)",g->home?"vs ":"at ",g_univ[g->opp].name,rank_of(g->opp)); gfx_text(46,y+2,c,b);
          if(g->played){ snprintf(b,sizeof b,"%s %d-%d",g->pf>g->pa?"W":"L",g->pf,g->pa); gfx_text(466-gfx_text_width(b),y+2,s?BLK:(g->pf>g->pa?RGBA(120,255,150,255):RGBA(255,130,120,255)),b); } } }
      else { int idx=k-NWK,m=0; for(int i=0;i<D.nps;i++){ PG *q=&D.ps[i]; if(q->a!=D.user&&q->b!=D.user) continue; if(m++==idx){ int o=q->a==D.user?q->b:q->a; snprintf(b,sizeof b,"%s vs %s",dyn_round_name(q->round),g_univ[o].name); gfx_text(10,y+2,c,b); if(q->played){ int us=q->a==D.user?q->sa:q->sb, os=q->a==D.user?q->sb:q->sa; snprintf(b,sizeof b,"%s %d-%d",us>os?"W":"L",us,os); gfx_text(466-gfx_text_width(b),y+2,c,b); } break; } } } }
    footer("UP/DOWN scroll  O back"); return; }
  if(ds==DS_STAND){
    int o[MAX_UNIV],n; dyn_standings(confv,o,&n); snprintf(b,sizeof b,"< %s >",D.confname[confv]); gfx_text(8,30,GOLD,b); gfx_text(260,30,GREY,"CONF   ALL    PF-PA");
    for(int r=0;r<10;r++){ int k=top+r; if(k>=n) break; int u=o[k]; float y=48+r*19; int s=u==D.user; if(s) gfx_rect(4,y,472,18,RGBA(255,196,0,255)); else gfx_rect(4,y,472,18,RGBA(255,255,255,r&1?10:20)); gfx_rect(8,y+2,6,14,g_univ[u].c1); gfx_rect(14,y+2,3,14,g_univ[u].c2); uint32_t c=s?BLK:WHITE;
      gfx_text(22,y+2,c,g_univ[u].name); snprintf(b,sizeof b,"%d-%d",D.cw[u],D.cl[u]); gfx_text(260,y+2,c,b); rec_str(b,sizeof b,u); gfx_text(310,y+2,c,b); snprintf(b,sizeof b,"%d-%d",D.pf[u],D.pa[u]); gfx_text(374,y+2,c,b); }
    footer("UP/DOWN scroll  L/R conference  O back"); return; }
  if(ds==DS_TOP){ for(int r=0;r<11;r++){ int k=top+r; if(k>=25) break; int u=ranks[k]; row(r,u==D.user,g_univ[u].c1,g_univ[u].c2); snprintf(b,sizeof b,"%d",k+1); tx(r,22,u==D.user,b); tx(r,50,u==D.user,g_univ[u].name); rec_str(b,sizeof b,u); txr(r,380,u==D.user,b); snprintf(b,sizeof b,"OVR %d",D.ovr[u]); txr(r,468,u==D.user,b); }
    footer("UP/DOWN scroll  O back"); return; }
  if(ds==DS_SCORES){ PG g[100]; int n=dyn_games(scoreStage,g,100); snprintf(b,sizeof b,"< %s >",dyn_stage_name(scoreStage)); gfx_text(8,30,GOLD,b);
    for(int r=0;r<10;r++){ int k=top+r; if(k>=n) break; float y=48+r*19; PG *q=&g[k]; int s=(q->a==D.user||q->b==D.user); if(s) gfx_rect(4,y,472,18,RGBA(255,196,0,255)); else gfx_rect(4,y,472,18,RGBA(255,255,255,r&1?10:20)); uint32_t c=s?BLK:WHITE;
      snprintf(b,sizeof b,"%s",g_univ[q->a].name); gfx_text(10,y+2,c,b); snprintf(b,sizeof b,"%s",g_univ[q->b].name); gfx_text(250,y+2,c,b); if(q->played){ snprintf(b,sizeof b,"%d",q->sa); gfx_text(228-gfx_text_width(b),y+2,c,b); snprintf(b,sizeof b,"%d",q->sb); gfx_text(466-gfx_text_width(b),y+2,c,b); } else gfx_text(200,y+2,GREY,"-"); }
    if(!n) gfx_text(10,60,GREY,"No games."); footer("UP/DOWN scroll  L/R week  O back"); return; }
  if(ds==DS_ROSTER){ for(int r=0;r<11;r++){ int k=top+r; if(k>=NSLOT) break; RPlayer *pl=&g_roster[D.user][k]; int s=k==sel; row(r,s,U->c1,U->c2); tx(r,22,s,role_name[SLOT_ROLE[k]]); snprintf(b,sizeof b,"#%d",pl->num); tx(r,56,s,b); tx(r,96,s,pl->name); tx(r,250,s,CLS[pl->cls&3]); snprintf(b,sizeof b,"%d",pl->ovr); txr(r,380,s,b); snprintf(b,sizeof b,"POT %d",pl->pot); txr(r,468,s,b); }
    footer("UP/DOWN scroll  O back   (class, overall, potential)"); return; }
  if(ds==DS_RECRUIT){ snprintf(b,sizeof b,"POINTS LEFT: %d   (5*=8  4*=5  3*=3  else 1)",D.points); gfx_text(8,28,GOLD,b);
    for(int r=0;r<10;r++){ int k=top+r; if(k>=NPROS) break; Prospect *pr=&D.pros[k]; float y=44+r*19; int s=k==sel; if(s) gfx_rect(4,y,472,18,RGBA(255,196,0,255)); else gfx_rect(4,y,472,18,RGBA(255,255,255,r&1?10:20)); uint32_t c=s?BLK:WHITE;
      char st[8]; int i; for(i=0;i<pr->stars;i++) st[i]='*'; st[i]=0; gfx_text(10,y+2,c,st); gfx_text(60,y+2,c,role_name[pr->role]); gfx_text(96,y+2,c,pr->name); snprintf(b,sizeof b,"%d/%d",pr->ovr,pr->pot); gfx_text(250,y+2,c,b);
      gfx_text(330,y+2,pr->offered?(s?BLK:RGBA(120,255,150,255)):(s?BLK:GREY),pr->offered?"OFFERED":"-"); }
    footer("UP/DOWN scroll  X offer / withdraw  O back"); return; }
  if(ds==DS_HIST){ gfx_text(8,30,GREY,"YEAR  CHAMPION               YOU     RESULT");
    if(!D.nh) gfx_text(10,60,GREY,"No completed seasons yet."); for(int r=0;r<10;r++){ int k=top+r; if(k>=D.nh) break; Hist *h=&D.hist[k]; float y=48+r*19; gfx_rect(4,y,472,18,RGBA(255,255,255,r&1?10:20)); snprintf(b,sizeof b,"%d",h->year); gfx_text(10,y+2,WHITE,b); gfx_text(60,y+2,GOLD,h->champ>=0?g_univ[h->champ].name:"-"); snprintf(b,sizeof b,"%d-%d",h->uw,h->ul); gfx_text(230,y+2,WHITE,b); gfx_text(290,y+2,GREY,h->res); }
    footer("UP/DOWN scroll  O back"); return; }
}
