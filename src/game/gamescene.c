/* Game flow: options -> kickoff -> (call, snap, live play, result)* -> halftime -> ... -> final. */
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../core/cfd.h"
#include "../gfx/gfx3d.h"
#include "play.h"
#include "stadium.h"
#include "../data/teams.h"
#include "../data/custom.h"
#include "../rtg/rtg.h"
void teamselect_open(int st,int first,int current); int teamselect_update(const Pad*,int*); void teamselect_draw(void); void emblem_draw(float x,float y,float sz,const Univ*u);

enum { GS_OPTIONS,GS_PRESNAP,GS_LIVE,GS_RESULT,GS_HALFTIME,GS_FINAL,GS_PAUSE,GS_TEAMSEL };
static int u0=-1,u1=-1,selFor; static int rtg_role=-1,rtg_nth,rtgOff,rtgDef; static RtgGame rg;
enum { K_SCRIM,K_KICKOFF,K_XP,K_2PT };
static int gs, kind, auto_mode, diff_lvl=1, qlen_i=2, kickopt=0, stad_i=0, night_i=0, wx_i=0, kit0=0, kit1=1, optSel;
static const int QLENS[]={1,2,3,5,7,10};
static Game G; static Next pend; static PlayType curPT; static OCall curOC; static DCall curDC; static int offForm,defForm;
int play_kick_meter(float *m,int *pressed,float *aim); extern int g_qa_kick;
static int userOff,userDef; static float playClock, snapTimer, resultT, bannerT; static char banner[64], banner2[64], flag[64];
static int menuSel,menuForm,menuActive; static int camMode; static Cam cam; static int camInit; static float focusX,focusZ,tAnim;
static int clockZero,pausedSel,halfShown; static StadiumCfg cfg; static float losBefore,ytgBefore; static int posBefore,downBefore;
static const char *CAM_NAMES[3]={"BEHIND OFFENSE","BROADCAST","SIDELINE"};
static char log_[8][64]; static int nlog;
static int st_pass,st_comp,st_inc,st_int,st_sack,st_rush,st_rushyds,st_fum,st_passyds,st_pen,st_punts,st_fga,st_fgm,st_tdpass,st_tdrush;

static void configure_stadium(void){
  cfg.tmpl=stad_i; cfg.night=night_i; cfg.weather=wx_i; cfg.colA=g_team[0].kit.helmet; cfg.colB=g_team[1].kit.helmet;
  strcpy(cfg.abbrA,g_team[0].abbr); strcpy(cfg.abbrB,g_team[1].abbr); cfg.scoreA=cfg.scoreB=0; stadium_configure(&cfg);
}
static uint32_t lumc(uint32_t c){ return ((c&255)*30+((c>>8)&255)*59+((c>>16)&255)*11)/100; }
static int cdist(uint32_t a,uint32_t b){ int d=0; for(int k=0;k<24;k+=8){ int x=((a>>k)&255)-((b>>k)&255); d+=x<0?-x:x; } return d; }
static Kit make_kit(const Univ *u,int away,uint32_t clash,const char *nm){
  uint32_t W=RGBA(240,240,240,255), K=RGBA(25,25,28,255), c1=u->c1, c2=u->c2;
  Kit k; k.helmet=c1; k.mask=lumc(c1)>150?RGBA(120,120,125,255):RGBA(215,215,215,255); k.name=nm; k.glove=c2; k.accent=c2;
  uint32_t jer,pan;
  if(!away){ jer=c1; pan=(cdist(c2,c1)>150)?c2:W; if(lumc(c1)>200){ jer=c1; pan=c2; } if(lumc(pan)<60&&lumc(c1)<60) pan=W; }
  else { jer=(lumc(c1)>200)?c2:W; pan=c1; if(lumc(c1)>200){ jer=c2; pan=c1; } if(clash&&cdist(jer,clash)<120) jer=(lumc(clash)>150)?c1:W; }
  k.jersey=jer; k.pants=pan; k.number=lumc(jer)>140?c1:W; if(lumc(jer)>140&&lumc(c1)>150) k.number=K; if(cdist(k.number,jer)<150) k.number=lumc(jer)>140?K:W;
  k.sock=away?c1:c2; if(cdist(k.sock,pan)<60) k.sock=W; return k;
}
static Kit kitStore[2]; static char kitName[2][40];
void kit_defaults(int u,int away,uint32_t col[7]){ static char nm[4]=""; Kit k=make_kit(&g_univ[u],away,0,nm); col[0]=k.helmet; col[1]=k.jersey; col[2]=k.pants; col[3]=k.number; col[4]=k.accent; col[5]=k.sock; col[6]=k.mask; }
static void setup_teams(void){
  if(u0<0){ u0=0; u1=1; for(int i=0;i<g_nuniv;i++){ if(!strcmp(g_univ[i].abbr,"OSU")) u0=i; if(!strcmp(g_univ[i].abbr,"MICH")) u1=i; } }
  const Univ *a=&g_univ[u0],*b=&g_univ[u1];
  snprintf(kitName[0],40,"%s",a->name); snprintf(kitName[1],40,"%s",b->name);
  kitStore[0]=make_kit(a,0,0,kitName[0]);
  g_team[0].u=u0; g_team[1].u=u1;
  int clash=(cdist(a->c1,b->c1)<140);   /* opponent wears away kit when colors clash */
  kitStore[1]=make_kit(b,clash,kitStore[0].jersey,kitName[1]);
  { const UniOvr *o0=&g_uni[u0][0]; if(o0->set){ Kit *k=&kitStore[0]; k->helmet=o0->col[0]; k->jersey=o0->col[1]; k->pants=o0->col[2]; k->number=o0->col[3]; k->accent=o0->col[4]; k->glove=o0->col[4]; k->sock=o0->col[5]; k->mask=o0->col[6]; }
    const UniOvr *o1=&g_uni[u1][clash]; if(o1->set){ Kit *k=&kitStore[1]; k->helmet=o1->col[0]; k->jersey=o1->col[1]; k->pants=o1->col[2]; k->number=o1->col[3]; k->accent=o1->col[4]; k->glove=o1->col[4]; k->sock=o1->col[5]; k->mask=o1->col[6]; } }
  g_team[0].kit=kitStore[0]; g_team[1].kit=kitStore[1];
  snprintf(g_team[0].abbr,8,"%s",a->abbr); snprintf(g_team[1].abbr,8,"%s",b->abbr);
  snprintf(g_team[0].name,24,"%s",a->name); snprintf(g_team[1].name,24,"%s",b->name); g_team[0].ovr=a->ovr; g_team[1].ovr=b->ovr;
}
static void logf_(const char *s){ printf("[PBP] %s\n",s); if(nlog<8) strcpy(log_[nlog++],s); else { memmove(log_[0],log_[1],7*64); strcpy(log_[7],s); } }
static void ptype_for(OCall oc){ curPT=OPLAYS[oc.play].type; }

static void prepare_field(void){ play_prepare(&G,curPT,offForm,defForm); }
static void start_presnap(void){
  gs=GS_PRESNAP; playClock=25; snapTimer=-1; menuSel=0; menuActive=1; clockZero=0; flag[0]=0; banner[0]=0;
  userOff=!auto_mode&&(G.poss==0); userDef=!auto_mode&&(G.poss!=0);
  rtgOff=rtgDef=0;
  if(rtg_role>=0){ int offRole=(rtg_role<=R_OL); int sc=(kind==K_SCRIM); rtgOff=sc&&offRole&&G.poss==0; rtgDef=sc&&!offRole&&G.poss!=0; userOff=rtgOff&&rtg_role==R_QB; userDef=0; }
  if(kind==K_KICKOFF){ curPT=ai_onside(&G,G.poss)?PT_ONSIDE:PT_KICKOFF; curOC=(OCall){0,0}; curDC=(DCall){0,0}; offForm=defForm=0; menuForm=0;
    if(userOff) { menuActive=1; } else { menuActive=0; snapTimer=1.2f; } if(userDef) { menuActive=0; snapTimer=1.2f; }
    if(auto_mode){ menuActive=0; snapTimer=0.01f; } prepare_field(); return; }
  if(kind==K_XP){ int two=ai_go_for_two(&G,G.poss); curDC=ai_call_defense(&G,G.poss^1); offForm=0; defForm=curDC.form;
    if(userOff&&!G.two_only){ menuActive=1; curPT=PT_XP; } else if(userOff&&G.two_only){ kind=K_2PT; two=1; menuActive=0; }
    else { menuActive=0; snapTimer=auto_mode?0.01f:1.2f; if(two) kind=K_2PT; }
    if(kind==K_XP){ curPT=PT_XP; G.los=yl_to_x(85,G.poss); } else { G.los=yl_to_x(97,G.poss); G.down=1; G.ytg=3; G.fdx=G.los+team_dir(G.poss)*3; curOC=ai_call_offense(&G,G.poss); if(OPLAYS[curOC.play].type!=PT_RUN&&OPLAYS[curOC.play].type!=PT_PASS) curOC=(OCall){0,0}; ptype_for(curOC); offForm=curOC.form; }
    if(kind==K_2PT&&userOff&&!G.two_only&&0){} prepare_field(); if(kind==K_2PT&&userOff) { menuActive=1; } return; }
  /* scrimmage */
  curOC=ai_call_offense(&G,G.poss); curDC=ai_call_defense(&G,G.poss^1); ptype_for(curOC); offForm=curOC.form; defForm=curDC.form;
  if(rtg_role>=0){ menuActive=0; snapTimer=1.6f; menuSel=0; prepare_field(); return; }
  if(userOff){ menuActive=1; menuForm=0; curPT=PT_PASS; offForm=0; } else menuActive=0;
  if(userDef&&!userOff){ menuActive=1; }
  if(!userOff&&!userDef) { menuActive=0; snapTimer=0.01f; }
  else if(!menuActive) snapTimer=1.3f;
  menuSel=0; prepare_field();
}
static void do_snap(void){
  if(G.clock_run&&kind==K_SCRIM&&!G.ot){ float ro=14.f*(15.f/G.qlen)/3.f; G.clock-=ro; if(G.clock<0) G.clock=0;
    if(G.clock<=0.01f&&G.quarter!=0){ Next n=rules_clock_expired(&G); if(n.quarter_ended){ snprintf(banner,sizeof banner,"END OF QUARTER"); pend=n; /* fall through to stage setup */ if(n.stage!=NS_SCRIM||G.over){ gs=GS_RESULT; resultT=auto_mode?0:1.5f; if(auto_mode) resultT=0; return; } } } }
  play_set_difficulty(diff_lvl);
  play_set_focus(rtg_role,rtg_nth);
  play_begin(&G,curPT,&curOC,&curDC,rtg_role>=0?rtgOff:userOff,rtg_role>=0?rtgDef:userDef);
  losBefore=G.los; posBefore=G.poss; downBefore=G.down; ytgBefore=G.ytg;
  play_snap(); gs=GS_LIVE; menuActive=0;
}
static void setup_stage(Next n){
  if(n.stage==NS_OVER||G.over){ gs=GS_FINAL; printf("[STATS] FINAL %s %d - %s %d OT=%d | pass %d/%d (%d yds, %d TD, %d inc) int %d sack %d | rush %d (%d yds, %d TD) fum %d | punts %d fg %d/%d pen %d\n",g_team[0].abbr,G.score[0],g_team[1].abbr,G.score[1],G.ot,st_comp,st_pass,st_passyds,st_tdpass,st_inc,st_int,st_sack,st_rush,st_rushyds,st_tdrush,st_fum,st_punts,st_fgm,st_fga,st_pen); return; }
  if(n.stage==NS_KICKOFF||n.stage==NS_FREEKICK){ G.poss=n.team; G.los=yl_to_x(n.stage==NS_FREEKICK?20:35,n.team); G.down=1; G.ytg=10; G.clock_run=0; kind=K_KICKOFF; }
  else if(n.stage==NS_XP){ G.poss=n.team; kind=K_XP; }
  else { kind=K_SCRIM; }
  start_presnap();
}
static void rtg_collect(const Outcome *o,PlayType pt){
  if(rtg_role<0) return; int fi=play_focus_index(); if(fi<0) return; int car,tk,ct,th,it; play_stat_info(&car,&tk,&ct,&th,&it); rg.plays++;
  int td=(o->kind==PO_TD&&o->td_team==0); int y=(int)(team_dir(posBefore)*(o->spotX-losBefore)); int isQB=(g_P[fi].role==R_QB);
  if(g_P[fi].team!=0) return;
  if(rtg_role<=R_OL){
    if(isQB&&pt==PT_PASS&&(o->kind==PO_SCRIM||o->kind==PO_INCOMPLETE||o->kind==PO_TD||o->kind==PO_TURNOVER_TD)&&th==fi){ rg.pAtt++; if(ct>=0&&it<0){ rg.pCmp++; rg.pY+=y; if(td) rg.pTD++; } if(it>=0) rg.pInt++; }
    if(ct==fi&&!isQB){ rg.rec++; rg.recY+=y; if(td) rg.recTD++; }
    if(car==fi&&pt==PT_RUN){ rg.rushA++; rg.rushY+=y; if(td) rg.rushTD++; }
  } else {
    if(tk==fi){ rg.tkl++; if(pt==PT_PASS&&car>=0&&g_P[car].role==R_QB) rg.sack++; }
    if(it==fi) rg.ints++;
  }
}
static void finalize_play(void){
  Outcome o=*play_outcome(); PlayType pt=curPT; rtg_collect(&o,pt);
  char tb[96]=""; int dir=team_dir(posBefore);
  if(kind==K_2PT){ int good=(o.kind==PO_TD&&o.td_team==posBefore); o.kind=good?PO_2PT_GOOD:PO_2PT_FAIL; }
  float gain=dir*(o.spotX-losBefore);
  if(pt==PT_PUNT||pt==PT_FG||pt==PT_XP||pt==PT_KICKOFF||pt==PT_ONSIDE) printf("[KL] %s t%d k%d g%d tb%d oob%d dist%d tov%d\n",(!auto_mode&&posBefore==0)?"u":(!auto_mode)?"d":"",(int)pt,(int)o.kind,(int)gain,o.touchback,o.oob,(int)(50-dir*losBefore+17),o.turnover);
  if(pt==PT_PASS||pt==PT_RUN){ int isp=(pt==PT_PASS); printf("[PL] %c%s k%d tov%d pass%d g%d gf%.2f\n",isp?'P':'R',(userOff&&posBefore==0)?"u":(userDef&&posBefore!=0)?"d":"",(int)o.kind,o.turnover,o.is_pass,(int)gain,gain); if(o.kind==PO_INCOMPLETE){ st_pass++; st_inc++; } else if(o.kind==PO_SCRIM||o.kind==PO_TD){ if(o.turnover){ if(isp) { st_pass++; st_int++; } else st_fum++; } else if(isp&&o.is_pass){ st_pass++; st_comp++; st_passyds+=(int)gain; if(o.kind==PO_TD) st_tdpass++; } else if(isp&&!o.is_pass){ st_sack++; st_rush++; st_rushyds+=(int)gain; } else { st_rush++; st_rushyds+=(int)gain; if(o.kind==PO_TD) st_tdrush++; } } else if(o.kind==PO_PENALTY) st_pen++; }
  if(pt==PT_PUNT) st_punts++; if(pt==PT_FG){ st_fga++; if(o.kind==PO_FG_GOOD) st_fgm++; }
  pend=rules_apply(&G,&o,pt);
  char sp[24]; { float yl=x_to_yl(losBefore,posBefore); int y=(int)(yl+0.5f); if(y==50) snprintf(sp,sizeof sp,"50"); else if(y<50) snprintf(sp,sizeof sp,"OWN %d",y); else snprintf(sp,sizeof sp,"OPP %d",100-y); }
  switch(o.kind){
    case PO_SCRIM: if(o.turnover) snprintf(banner,sizeof banner,"TURNOVER"); else if(pt==PT_KNEEL) snprintf(banner,sizeof banner,"KNEEL DOWN"); else snprintf(banner,sizeof banner,"%s",gain>0.5f?"GAIN":gain<-0.5f?"LOSS":"NO GAIN"); snprintf(tb,sizeof tb,"%s %d YDS",gain>=0?"GAIN OF":"LOSS OF",(int)(gain>=0?gain+0.5f:-gain+0.5f)); if(o.turnover) snprintf(tb,sizeof tb,"%s",pend.msg[0]?pend.msg:"TURNOVER"); if(!o.turnover&&G.down==1&&posBefore==G.poss&&pt!=PT_KNEEL) snprintf(banner,sizeof banner,"FIRST DOWN"); break;
    case PO_INCOMPLETE: snprintf(banner,sizeof banner,"INCOMPLETE"); snprintf(tb,sizeof tb,"INCOMPLETE PASS"); break;
    case PO_TD: snprintf(banner,sizeof banner,"TOUCHDOWN!"); snprintf(tb,sizeof tb,"TOUCHDOWN %s",g_team[o.td_team].abbr); break;
    case PO_SAFETY: snprintf(banner,sizeof banner,"SAFETY"); snprintf(tb,sizeof tb,"SAFETY"); break;
    case PO_FG_GOOD: snprintf(banner,sizeof banner,"FIELD GOAL GOOD"); snprintf(tb,sizeof tb,"FIELD GOAL GOOD"); break;
    case PO_FG_MISS: snprintf(banner,sizeof banner,"FIELD GOAL MISSED"); snprintf(tb,sizeof tb,"FIELD GOAL NO GOOD"); break;
    case PO_XP_GOOD: snprintf(banner,sizeof banner,"EXTRA POINT GOOD"); snprintf(tb,sizeof tb,"XP GOOD"); break;
    case PO_XP_MISS: snprintf(banner,sizeof banner,"EXTRA POINT MISSED"); snprintf(tb,sizeof tb,"XP MISSED"); break;
    case PO_2PT_GOOD: snprintf(banner,sizeof banner,"TWO-POINT GOOD"); snprintf(tb,sizeof tb,"2PT GOOD"); break;
    case PO_2PT_FAIL: snprintf(banner,sizeof banner,"TWO-POINT FAILED"); snprintf(tb,sizeof tb,"2PT FAILED"); break;
    case PO_PUNT: snprintf(banner,sizeof banner,"%s",o.desc[0]?o.desc:"PUNT"); snprintf(tb,sizeof tb,"PUNT %s",o.desc); break;
    case PO_KICKOFF: snprintf(banner,sizeof banner,"%s",o.desc[0]?o.desc:"KICKOFF"); snprintf(tb,sizeof tb,"KICKOFF %s",o.desc); break;
    case PO_PENALTY: snprintf(banner,sizeof banner,"FLAG!"); snprintf(flag,sizeof flag,"%s",o.desc); snprintf(tb,sizeof tb,"PENALTY: %s",o.desc); break;
    default: break; }
  banner2[0]=0; if(pend.msg[0]&&o.kind!=PO_PENALTY&&strcmp(pend.msg,banner)) snprintf(banner2,sizeof banner2,"%s",pend.msg);
  if(o.kind==PO_PENALTY) snprintf(banner2,sizeof banner2,"%s",o.desc);
  char line[160]; snprintf(line,sizeof line,"Q%d%s %02d:%02d %s %s&%d@%s | %s | %s %d - %s %d",G.quarter,G.ot?"(OT)":"",(int)(G.clock)/60,(int)(G.clock)%60,g_team[posBefore].abbr,ordinal(downBefore),(int)(ytgBefore+0.5f),sp,tb,g_team[0].abbr,G.score[0],g_team[1].abbr,G.score[1]);
  logf_(tb[0]?line:line);
  stadium_set_score(G.score[0],G.score[1]);
  gs=GS_RESULT; resultT=auto_mode?0.f:2.8f;
}
static void advance(void){
  if(pend.msg[0]&&!strcmp(pend.msg,"HALFTIME")&&!halfShown){ halfShown=1; gs=GS_HALFTIME; return; }
  if(pend.msg[0]&&!strcmp(pend.msg,"HALFTIME")) halfShown=0;
  setup_stage(pend);
}
/* ---------- scene lifecycle ---------- */
void gamescene_init(void){
  rtg_role=-1;
  gs=GS_OPTIONS; optSel=0; setup_teams(); stad_i=g_univ[u0].stad; camInit=0; camMode=0; nlog=0; halfShown=0; configure_stadium();
}
static void begin_game(void){
  setup_teams(); configure_stadium(); ai_seed(g_frame+1);
  int kickTeam=(kickopt==0)?0:1; rules_new(&G,QLENS[qlen_i],kickTeam); if(auto_mode) rules_new(&G,QLENS[qlen_i],0);
  G.kick0=G.poss; nlog=0; halfShown=0; stadium_set_score(0,0);
  pend=(Next){NS_KICKOFF,G.poss,"",0}; setup_stage(pend);
  for(int i=0;i<22;i++) if(g_P[i].role==R_K) printf("[ROSTER] %s K in play: #%d %s (roster slot K: #%d %s ovr %d)\n",g_team[g_P[i].team].abbr,g_P[i].number,g_P[i].nm,g_roster[g_team[g_P[i].team].u][24].num,g_roster[g_team[g_P[i].team].u][24].name,g_roster[g_team[g_P[i].team].u][24].ovr);
  printf("[PBP] GAME START q=%d min auto=%d diff=%d\n",QLENS[qlen_i],auto_mode,diff_lvl);
}
static int rtg_set_by_rtg;
void gamescene_dynasty(int home,int away,int host,int qi,int diff,int autop){
  u0=home; u1=away; auto_mode=autop; if(!rtg_set_by_rtg) rtg_role=-1; qlen_i=qi; diff_lvl=diff; kickopt=0; night_i=0; wx_i=0; gs=GS_OPTIONS; camInit=0; camMode=0; nlog=0; halfShown=0;
  setup_teams(); stad_i=g_univ[host].stad; configure_stadium(); begin_game();
}
int gamescene_result(int *a,int *b){ if(gs==GS_FINAL){ *a=G.score[0]; *b=G.score[1]; return 1; } return 0; }
void gamescene_rtg(int home,int away,int host,int qi,int diff,int role,int nth,int autop){
  play_set_focus_auto(autop);
  memset(&rg,0,sizeof rg); rtg_set_by_rtg=1; rtg_role=role; rtg_nth=nth; gamescene_dynasty(home,away,host,qi,diff,0); rtg_set_by_rtg=0;
}
void gamescene_rtg_end(void){ rtg_role=-1; }
int gamescene_rtg_result(int *a,int *b,RtgGame *out){ *out=rg; return gamescene_result(a,b); }
static void options_update(const Pad *p){
  const int N=10;
  if(p->pressed&PSP_CTRL_DOWN){ optSel=(optSel+1)%N; audio_play(SFX_BLIP); } if(p->pressed&PSP_CTRL_UP){ optSel=(optSel+N-1)%N; audio_play(SFX_BLIP); }
  int dl=0; if(p->pressed&PSP_CTRL_RIGHT) dl=1; if(p->pressed&PSP_CTRL_LEFT) dl=-1;
  if(dl){ audio_play(SFX_BLIP); switch(optSel){
    case 0: auto_mode^=1; break; case 1: diff_lvl=(diff_lvl+3+dl)%3; break; case 2: qlen_i=(qlen_i+6+dl)%6; break; case 3: kickopt^=1; break;
    case 4: stad_i=(stad_i+4+dl)%4; configure_stadium(); break; case 5: night_i^=1; configure_stadium(); break; case 6: wx_i=(wx_i+3+dl)%3; configure_stadium(); break;
    } }
  if((p->pressed&PSP_CTRL_CROSS)&&(optSel==7||optSel==8)){ selFor=optSel-7; gs=GS_TEAMSEL; teamselect_open(selFor,u0,selFor?u1:u0); audio_play(SFX_BLIP); return; }
  if((p->pressed&PSP_CTRL_CROSS)&&optSel==9) begin_game();
}
static int menu_count(void){ if(kind==K_KICKOFF) return 2; if(userOff) return NOPLAYS; return DS_COUNT; }
int gamescene_update(const Pad *p){
  const float dt=1.f/30; tAnim+=dt;
  if(gs==GS_TEAMSEL){ int o; int r=teamselect_update(p,&o); if(r<0) gs=GS_OPTIONS; else if(r>0){ if(selFor==0){ u0=o; if(u1==u0) u1=(u0+1)%g_nuniv; stad_i=g_univ[u0].stad; } else u1=o; setup_teams(); configure_stadium(); gs=GS_OPTIONS; } return 0; }
  if(gs==GS_OPTIONS){ if(p->pressed&PSP_CTRL_START) return 1; if(p->pressed&PSP_CTRL_CIRCLE) return 1; options_update(p); return 0; }
  if(p->pressed&PSP_CTRL_LEFT&&gs!=GS_PAUSE&&!menuActive) camMode=(camMode+2)%3;
  if(p->pressed&PSP_CTRL_RIGHT&&gs!=GS_PAUSE&&!menuActive) camMode=(camMode+1)%3;
  if(gs==GS_PAUSE){ if(p->pressed&(PSP_CTRL_UP|PSP_CTRL_DOWN)) pausedSel^=1; if(p->pressed&PSP_CTRL_CROSS){ if(pausedSel==0) gs=GS_PRESNAP+0*0+ (GS_LIVE-GS_PRESNAP); else return 1; } if(p->pressed&PSP_CTRL_START) gs=GS_LIVE; return 0; }
  if(gs==GS_HALFTIME){ if(p->pressed&PSP_CTRL_CROSS||auto_mode){ advance(); } return 0; }
  if(gs==GS_FINAL){ if(p->pressed&PSP_CTRL_CROSS||p->pressed&PSP_CTRL_START) return 1; return 0; }
  if(p->pressed&PSP_CTRL_START&&gs==GS_LIVE&&!auto_mode){ gs=GS_PAUSE; pausedSel=0; return 0; }
  /* camera basis */
  { float fx=cam.target[0]-cam.eye[0], fz=cam.target[2]-cam.eye[2]; float l=sqrtf(fx*fx+fz*fz)+1e-4f; play_set_input_basis(fx/l,fz/l); }
  if(gs==GS_PRESNAP){
    play_update(p,dt);
    if(menuActive){
      playClock-=dt;
      int cnt=menu_count();
      if(p->pressed&PSP_CTRL_DOWN){ menuSel=(menuSel+1)%cnt; audio_play(SFX_BLIP); } if(p->pressed&PSP_CTRL_UP){ menuSel=(menuSel+cnt-1)%cnt; audio_play(SFX_BLIP); }
      int nf=(kind==K_KICKOFF)?1:(userOff?5:4);
      if(p->pressed&PSP_CTRL_LTRIGGER) menuForm=(menuForm+nf-1)%nf; if(p->pressed&PSP_CTRL_RTRIGGER) menuForm=(menuForm+1)%nf;
      if(kind==K_KICKOFF){ curPT=(menuSel==1||(userOff&&g_qa_kick&4))?PT_ONSIDE:PT_KICKOFF; }
      else if(kind==K_XP&&userOff){ /* 0 = kick, 1 = go for two */ }
      else if(userOff){ curOC.play=menuSel; curOC.form=menuForm; PlayType t=OPLAYS[menuSel].type; if(t==PT_RUN||t==PT_PASS) curPT=t; else curPT=t; offForm=menuForm; if(G.ot||1){} }
      else if(userDef){ curDC.scheme=menuSel; curDC.form=menuForm; defForm=menuForm; }
      static int lastKey=-1; int key=menuSel*16+menuForm+(int)curPT*1000; if(key!=lastKey||p->pressed&(PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER)){ lastKey=key; prepare_field(); }
      if(kind==K_XP&&userOff){ /* menu items: KICK XP, GO FOR 2 */ }
      if(p->pressed&PSP_CTRL_CROSS){
        if(kind==K_XP&&userOff){ if(menuSel==1){ kind=K_2PT; G.los=yl_to_x(97,G.poss); G.down=1; G.ytg=3; G.fdx=G.los+team_dir(G.poss)*3; menuSel=0; menuForm=0; curPT=PT_PASS; curOC=(OCall){0,0}; offForm=0; prepare_field(); playClock=25; return 0; } curPT=PT_XP; }
        menuActive=0; snapTimer=0.8f; audio_play(SFX_WHISTLE); }
      if(playClock<=0&&kind==K_SCRIM){ Outcome o={0}; o.kind=PO_PENALTY; o.pen_team=G.poss; o.pen_yds=5; o.pen_type=5; snprintf(o.desc,sizeof o.desc,"DELAY OF GAME, OFFENSE"); 
        losBefore=G.los; posBefore=G.poss; downBefore=G.down; Outcome *po=(Outcome*)play_outcome(); (void)po; pend=rules_apply(&G,&o,PT_RUN); snprintf(banner,sizeof banner,"FLAG!"); snprintf(flag,sizeof flag,"DELAY OF GAME"); snprintf(banner2,sizeof banner2,"DELAY OF GAME, OFFENSE"); logf_("DELAY OF GAME"); gs=GS_RESULT; resultT=1.8f; return 0; }
      if(kind==K_2PT&&userOff&&menuActive){}
    } else if(snapTimer>=0){ snapTimer-=dt; if(snapTimer<=0) do_snap(); }
    return 0;
  }
  if(gs==GS_LIVE){
    int dead=play_update(p,dt);
    if(!dead){ if(curPT==PT_RUN||curPT==PT_PASS||curPT==PT_KNEEL){ if(kind==K_SCRIM&&!G.ot){ G.clock-=dt*(15.f/G.qlen); if(G.clock<=0){ G.clock=0; } } } }
    else finalize_play();
    return 0;
  }
  if(gs==GS_RESULT){
    play_update(p,dt); resultT-=dt; if(resultT<=0||(p->pressed&PSP_CTRL_CROSS)) advance();
    return 0;
  }
  return 0;
}
/* ---------- drawing ---------- */
static void clock_str(char *b,int n){ int c=(int)(G.clock+0.5f); snprintf(b,n,"%d:%02d",c/60,c%60); }
static void draw_scorebug(void){
  uint32_t c0=g_team[0].kit.helmet, c1=g_team[1].kit.helmet; char b[48];
  gfx_rect(4,4,140,34,RGBA(10,10,16,215)); gfx_rect(4,4,4,17,c0); gfx_rect(4,21,4,17,c1);
  snprintf(b,sizeof b,"%s",g_team[0].abbr); gfx_text(12,3,RGBA(255,255,255,255),b); snprintf(b,sizeof b,"%d",G.score[0]); gfx_text(78,3,RGBA(255,255,255,255),b);
  snprintf(b,sizeof b,"%s",g_team[1].abbr); gfx_text(12,20,RGBA(255,255,255,255),b); snprintf(b,sizeof b,"%d",G.score[1]); gfx_text(78,20,RGBA(255,255,255,255),b);
  if(G.poss==0) gfx_rect(70,10,5,5,RGBA(255,200,0,255)); else gfx_rect(70,27,5,5,RGBA(255,200,0,255));
  char ck[16]; clock_str(ck,sizeof ck); const char *q=G.ot?"OT":(G.quarter==1?"1ST":G.quarter==2?"2ND":G.quarter==3?"3RD":"4TH");
  gfx_rect(146,4,132,18,RGBA(10,10,16,215)); snprintf(b,sizeof b,"%s %s",q,ck); gfx_text(150,3,RGBA(255,214,0,255),b);
  if(kind==K_SCRIM){ char sp[24]; fmt_spot(&G,sp,sizeof sp); gfx_rect(146,22,132,16,RGBA(10,10,16,215)); snprintf(b,sizeof b,"%s&%d  %s",ordinal(G.down),(int)(G.ytg+0.5f),sp); gfx_text(150,20,RGBA(255,255,255,255),b); }
  else { gfx_rect(146,22,132,16,RGBA(10,10,16,215)); gfx_text(150,20,RGBA(255,255,255,255),kind==K_KICKOFF?"KICKOFF":kind==K_XP?"EXTRA POINT":"TWO-POINT TRY"); }
}
static void draw_targets(void){
  if(!userOff||curPT!=PT_PASS||!play_phase_is_pass()) return;
  int t[5]; play_targets(t); static const char *lb[4]={"X","O","S","T"}; static const uint32_t col[4]={RGBA(70,130,255,255),RGBA(255,70,70,255),RGBA(255,120,200,255),RGBA(60,200,120,255)};
  for(int k=0;k<4;k++){ if(t[k]<0) continue; float sx,sy; if(!g3_project(g_P[t[k]].x,2.9f,g_P[t[k]].z,&sx,&sy)) continue; gfx_rect(sx-7,sy-7,14,14,col[k]); gfx_text(sx-5,sy-9,RGBA(255,255,255,255),lb[k]); }
}
static void draw_routes(void){
  if(!userOff||(curPT!=PT_PASS&&curPT!=PT_RUN)) return;
  if(gs!=GS_PRESNAP&&gs!=GS_LIVE) return;
  PlayLine L[16]; int n=play_route_lines(&OPLAYS[curOC.play],L,16);
  static const uint32_t col[7]={RGBA(70,140,255,235),RGBA(255,70,70,235),RGBA(255,120,200,235),RGBA(60,210,110,235),RGBA(255,214,0,235),RGBA(255,150,30,235),RGBA(200,200,200,170)};
  for(int k=0;k<n;k++){ PlayLine *p=&L[k]; float sx[6],sy[6]; int ok=1; for(int j=0;j<p->n;j++) if(!g3_project(p->x[j],0.15f,p->z[j],&sx[j],&sy[j])) ok=0; if(!ok) continue;
    uint32_t c=col[p->btn]; float w=(p->kind==1)?2.f:3.f;
    for(int j=0;j+1<p->n;j++) gfx_line(sx[j],sy[j],sx[j+1],sy[j+1],w,c);
    int e=p->n-1; float dx=sx[e]-sx[e-1], dy=sy[e]-sy[e-1], l=sqrtf(dx*dx+dy*dy)+0.001f; dx/=l; dy/=l; float hs=(p->kind==1)?4.f:6.f;
    gfx_tri(sx[e]+dx*hs,sy[e]+dy*hs,sx[e]-dx*hs-dy*hs*0.8f,sy[e]-dy*hs+dx*hs*0.8f,sx[e]-dx*hs+dy*hs*0.8f,sy[e]-dy*hs-dx*hs*0.8f,c);
    if(p->kind==0&&p->btn<4&&gs==GS_PRESNAP){ static const char *lb[4]={"X","O","S","T"}; gfx_rect(sx[e]-6,sy[e]-17,12,12,c); gfx_text(sx[e]-4,sy[e]-16,RGBA(255,255,255,255),lb[p->btn]); } }
}
static void draw_menu(void){
  gfx_rect(268,40,208,208,RGBA(8,8,14,225)); gfx_rect(268,40,208,3,g_team[G.poss].kit.helmet);
  char b[64];
  if(kind==K_KICKOFF){ gfx_text(274,44,RGBA(255,214,0,255),"KICKOFF"); const char *it[2]={"KICK DEEP","ONSIDE KICK"}; for(int i=0;i<2;i++){ if(i==menuSel) gfx_rect(272,64+i*18,200,17,RGBA(255,196,0,255)); gfx_text(278,64+i*18,i==menuSel?RGBA(10,10,10,255):RGBA(230,230,230,255),it[i]); } return; }
  if(kind==K_XP&&userOff){ gfx_text(274,44,RGBA(255,214,0,255),"AFTER TOUCHDOWN"); const char *it[2]={"KICK EXTRA POINT","GO FOR TWO"}; for(int i=0;i<2;i++){ if(i==menuSel) gfx_rect(272,64+i*18,200,17,RGBA(255,196,0,255)); gfx_text(278,64+i*18,i==menuSel?RGBA(10,10,10,255):RGBA(230,230,230,255),it[i]); } return; }
  if(userOff){
    snprintf(b,sizeof b,"OFFENSE  L< %s >R",OFF_FORM_NAME[menuForm]); gfx_text(274,44,RGBA(255,214,0,255),b);
    int first=menuSel-6; if(first<0) first=0; if(first>NOPLAYS-9) first=NOPLAYS-9;
    for(int k=0;k<9;k++){ int i=first+k; float y=62+k*20; if(i==menuSel) gfx_rect(272,y,200,19,RGBA(255,196,0,255));
      char nm[40]; if(OPLAYS[i].type==PT_FG){ float yl=x_to_yl(G.los,G.poss); snprintf(nm,sizeof nm,"FIELD GOAL (%d YD)",(int)(100-yl+17)); } else snprintf(nm,sizeof nm,"%s",OPLAYS[i].name);
      uint32_t c=(i==menuSel)?RGBA(10,10,10,255):(OPLAYS[i].type==PT_RUN?RGBA(150,220,255,255):OPLAYS[i].type==PT_PASS?RGBA(255,230,170,255):RGBA(200,200,200,255)); gfx_text(278,y+1,c,nm); }
  } else {
    snprintf(b,sizeof b,"DEFENSE  L< %s >R",DEF_FORM_NAME[menuForm]); gfx_text(274,44,RGBA(255,214,0,255),b);
    for(int i=0;i<DS_COUNT;i++){ float y=66+i*22; if(i==menuSel) gfx_rect(272,y,200,21,RGBA(255,196,0,255)); gfx_text(278,y+2,i==menuSel?RGBA(10,10,10,255):RGBA(230,230,230,255),DS_NAME[i]); }
  }
  snprintf(b,sizeof b,"X select  PLAY CLOCK %d",(int)playClock<0?0:(int)playClock); gfx_text(274,230,RGBA(200,200,200,255),b);
}
static void draw_stats(const char *title){
  gfx_rect(0,0,480,272,RGBA(6,8,16,235)); gfx_rect(0,0,480,32,g_team[0].kit.helmet); gfx_rect(240,0,240,32,g_team[1].kit.helmet);
  gfx_text(120-gfx_text_width(g_team[0].abbr)/2,6,RGBA(255,255,255,255),g_team[0].abbr); gfx_text(360-gfx_text_width(g_team[1].abbr)/2,6,RGBA(255,255,255,255),g_team[1].abbr);
  char b[40]; snprintf(b,sizeof b,"%d",G.score[0]); gfx_text(200,6,RGBA(255,255,255,255),b); snprintf(b,sizeof b,"%d",G.score[1]); gfx_text(270,6,RGBA(255,255,255,255),b);
  gfx_text(240-gfx_text_width(title)/2,38,RGBA(255,214,0,255),title);
  const char *rows[]={"PLAYS","RUSH YDS","PASS YDS","TOTAL YDS","FIRST DOWNS","TURNOVERS","PENALTIES","TOUCHDOWNS","FIELD GOALS"};
  for(int i=0;i<9;i++){ int v[2]; for(int t=0;t<2;t++){ TeamStats *s=&G.st[t]; switch(i){case 0:v[t]=s->plays;break;case 1:v[t]=s->rush;break;case 2:v[t]=s->pass;break;case 3:v[t]=s->rush+s->pass;break;case 4:v[t]=s->first;break;case 5:v[t]=s->to;break;case 6:v[t]=s->pen;break;case 7:v[t]=s->tds;break;default:v[t]=s->fgs;} }
    float y=62+i*20; if(i&1) gfx_rect(40,y-1,400,19,RGBA(255,255,255,18)); snprintf(b,sizeof b,"%d",v[0]); gfx_text(120-gfx_text_width(b)/2,y,RGBA(255,255,255,255),b); snprintf(b,sizeof b,"%d",v[1]); gfx_text(360-gfx_text_width(b)/2,y,RGBA(255,255,255,255),b); gfx_text(240-gfx_text_width(rows[i])/2,y,RGBA(190,190,200,255),rows[i]); }
  gfx_text(150,252,RGBA(255,214,0,255),"PRESS X TO CONTINUE");
}
void gamescene_draw(void){
  if(gs==GS_TEAMSEL){ teamselect_draw(); return; }
  if(gs==GS_OPTIONS){
    stadium_draw_sky(); gfx_rect_grad(0,150,480,122,RGBA(18,80,34,255),RGBA(8,40,16,255)); gfx_rect(0,0,480,22,RGBA(0,0,0,190)); gfx_text(8,3,RGBA(255,214,0,255),"EXHIBITION SETUP");
    const char *rn[10]={"MODE","DIFFICULTY","QUARTER LENGTH","KICKOFF","STADIUM","TIME OF DAY","WEATHER","YOUR TEAM","OPPONENT","START GAME"};
    char v[10][40]; snprintf(v[0],40,"%s",auto_mode?"CPU vs CPU (AUTO)":"YOU vs CPU"); snprintf(v[1],40,"%s",diff_lvl==0?"ROOKIE":diff_lvl==1?"VARSITY":"ALL-AMERICAN"); snprintf(v[2],40,"%d MIN",QLENS[qlen_i]); snprintf(v[3],40,"%s",kickopt?"RECEIVE":"KICK"); snprintf(v[4],40,"%s",stadium_tmpl_name[stad_i]); snprintf(v[5],40,"%s",night_i?"NIGHT":"DAY"); snprintf(v[6],40,"%s",weather_name[wx_i]); snprintf(v[7],40,"%s",g_univ[u0].name); snprintf(v[8],40,"%s",g_univ[u1].name); v[9][0]=0;
    gfx_rect(30,28,300,236,RGBA(0,0,0,185));
    for(int i=0;i<10;i++){ float y=32+i*22; if(i==optSel) gfx_rect(34,y,292,20,RGBA(255,196,0,255)); uint32_t c=i==optSel?RGBA(10,10,10,255):RGBA(230,230,230,255); gfx_text(40,y+2,c,rn[i]); if(v[i][0]) gfx_text(320-gfx_text_width(v[i]),y+2,c,v[i]); }
    emblem_draw(366,32,72,&g_univ[u0]); gfx_text(340,114,RGBA(255,255,255,255),g_univ[u0].mascot); gfx_text(400-gfx_text_width("VS")/2,128,RGBA(255,214,0,255),"VS"); emblem_draw(366,142,72,&g_univ[u1]); gfx_text(340,224,RGBA(255,255,255,255),g_univ[u1].mascot);
    gfx_text(340,244,RGBA(200,200,200,255),"O = back"); return; }
  /* 3D */
  float fx,fz,lead; play_focus(&fx,&fz,&lead); if(!camInit){ focusX=fx; focusZ=fz; }
  focusX+=(fx-focusX)*0.1f; focusZ+=(fz-focusZ)*0.1f;
  int dir=team_dir(G.poss); Cam t; float px=focusX+lead*0.3f, pz=focusZ; int behindDir=userDef?-dir:dir;
  switch(camMode){
    case 1: t=(Cam){{px*0.9f,27,50},{px*0.9f,0,1},32}; break;
    case 0: { float back=(gs==GS_LIVE)?13.f:16.f, hgt=(gs==GS_LIVE)?8.f:10.f; t=(Cam){{px-behindDir*back,hgt,pz*0.6f},{px+behindDir*(gs==GS_LIVE?11.f:17.f),0.3f,pz*0.5f},56}; } break;
    default: t=(Cam){{px,13,38},{px,0,2},40}; break; }
  if(!camInit){ cam=t; camInit=1; } else { float k=0.12f; for(int i=0;i<3;i++){ cam.eye[i]+=(t.eye[i]-cam.eye[i])*k; cam.target[i]+=(t.target[i]-cam.target[i])*k; } cam.fov+=(t.fov-cam.fov)*k; }
  stadium_draw_sky(); g3_begin(&cam); stadium_draw(&cam,tAnim); play_draw(&G); stadium_draw_weather(&cam,tAnim); g3_end();
  sceGuEnable(GU_BLEND);
  draw_routes(); draw_scorebug(); draw_targets();
  { float km,ka; int kp; if(play_kick_meter(&km,&kp,&ka)){ float bx=140,by=232,bw=200; gfx_rect(bx-2,by-2,bw+4,14,RGBA(0,0,0,200)); gfx_rect(bx,by,bw,10,RGBA(40,40,50,255)); gfx_rect(bx+bw*0.8f,by,bw*0.2f,10,RGBA(40,140,60,255)); gfx_rect(bx,by,bw*km,10,kp?RGBA(255,214,0,255):RGBA(90,170,255,255)); gfx_rect(bx+bw*km-1,by-3,3,16,RGBA(255,255,255,255)); float ax=bx+bw*0.5f+ka*60; gfx_rect(ax-2,by-12,4,6,RGBA(255,120,60,255)); gfx_text(bx,by-24,RGBA(255,255,255,230),kp?"KICKED":"X AT THE PEAK  STICK UP/DOWN = AIM"); } }
  { int ua=play_user_actor(); if((gs==GS_LIVE||gs==GS_PRESNAP)&&ua>=0&&!auto_mode){ char nb[48]; snprintf(nb,sizeof nb,"#%d %s %s",g_P[ua].number,g_P[ua].nm,role_name[g_P[ua].role]); gfx_text(366,15,RGBA(255,214,0,230),nb); } }
  { char b[40]; snprintf(b,sizeof b,"CAM: %s",CAM_NAMES[camMode]); gfx_text(366,3,RGBA(220,220,220,200),b); }
  const char *st=play_status(); if(st[0]&&gs==GS_LIVE){ gfx_rect(140,100,200,24,RGBA(0,0,0,170)); gfx_text(240-gfx_text_width(st)/2,104,RGBA(255,255,255,255),st); }
  if(gs==GS_PRESNAP&&menuActive) draw_menu();
  if(gs==GS_PRESNAP&&!menuActive&&snapTimer>=0&&userDef&&!userOff){ gfx_rect(150,236,180,20,RGBA(0,0,0,170)); gfx_text(158,238,RGBA(255,255,255,255),"GET READY..."); }
  if(gs==GS_RESULT){ gfx_rect(0,106,480,48,RGBA(0,0,0,185)); gfx_rect(0,106,480,2,RGBA(255,196,0,255)); gfx_text(240-gfx_text_width(banner)/2,110,RGBA(255,255,255,255),banner); if(banner2[0]) gfx_text(240-gfx_text_width(banner2)/2,130,RGBA(255,214,0,255),banner2);
    if(flag[0]){ gfx_rect(0,92,480,14,RGBA(255,200,0,255)); gfx_text(8,90,RGBA(20,20,20,255),flag); } }
  if(gs==GS_HALFTIME) draw_stats("HALFTIME");
  if(gs==GS_FINAL){ draw_stats("FINAL"); }
  if(gs==GS_PAUSE){ gfx_rect(160,90,160,80,RGBA(0,0,0,225)); gfx_text(200,96,RGBA(255,214,0,255),"PAUSED"); gfx_rect(166,118+pausedSel*22,148,20,RGBA(255,196,0,255)); gfx_text(180,120,pausedSel==0?RGBA(10,10,10,255):RGBA(230,230,230,255),"RESUME"); gfx_text(180,142,pausedSel==1?RGBA(10,10,10,255):RGBA(230,230,230,255),"QUIT TO MENU"); }
}
