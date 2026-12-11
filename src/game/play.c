/* Live football play simulation: movement, blocking, routes, coverage, passing, running, tackling, kicking, penalties. */
#include <pspctrl.h>
#include <pspgu.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "play.h"
#include "../data/custom.h"
#include "../gfx/gfx3d.h"

Player g_P[22];
enum { J_NONE,J_QB,J_RB,J_ROUTE,J_PBLOCK,J_RBLOCK,J_RUSH,J_MAN,J_ZONE,J_PURSUE,J_KICKER,J_RETURN,J_BLOCKRET,J_COVERKICK,J_HOLDER,J_SNAPPER,J_IDLE };
enum { B_HELD,B_PASS,B_LOOSE,B_KICK,B_FG,B_DEAD };
typedef struct {
  float vmax,acc,agi,str,hnd,thp,tac,cov,blk,shed,awr,bt,kpw,kac;
  int job, tgt; float zx,zz;
  float wx[4],wz[4]; int nw,wp,sit; float sitT;
  int eng; float engT, tick;      /* engaged partner, time engaged, tick accumulator */
  float stun, cd, evade, evadeT, actT; int act;   /* act: AnimId override while actT>0, -1 none */
  int free; float freeT, react;
  int look; float lx,lz;
  int hasRead;
} Act;
static Act A[22];
static struct {
  PlayType type; int off,def,dir,ballTeam,turned; float los;
  int snapped,dead,finished; float t,liveT,deadT;
  int qb,carrier,kicker,ret;
  struct { float x,y,z,vx,vy,vz; int st; float t,T,fx,fz,tx,tz,fy,ty,H; } b;
  int target; int elig[5],nelig; int userOff,userDef,userAct; float switchLock; int focusOnly,callBall,carrierEnd,tacklerEnd,catcher,intBy;
  const OPlay *op; DCall dc; int runKind; float handT; int handed; float holeZ;
  int passThrown, passResolved; int thrownBy; float readT; int qbCrossed;
  Outcome out; int resolved;
  int onsideDone; float kickT; int kickGood; float kickDist; int touchbackKneel; int fairCatch; int onside;
  float inx,inz; char status[40]; float statusT; int penCheck; float firstQBpressure;
  int fumbleBy; float lastTackleCd;
  int kUser,kPressed; float kQ,kAim,kPressT,kTgt;
} S;
int g_qa_kick=0; /* QA: 1 = emulated human kicker with good timing, 3 = poor timing */
static float g_fx=1,g_fz=0; static int g_diff=1;
static unsigned rs=12345;
static float R(void){ rs=rs*1664525u+1013904223u; return ((rs>>8)&0xffff)/65535.f; }
static float Rr(float a,float b){ return a+(b-a)*R(); }
static inline float sq(float x){return x*x;}
static float dist(int a,int b){ return sqrtf(sq(g_P[a].x-g_P[b].x)+sq(g_P[a].z-g_P[b].z)); }
static int teamOf(int i){ return i<11?S.off:S.def; }
static inline float clampi(float x,float a,float b){return x<a?a:x>b?b:x;}
void play_set_difficulty(int d){ g_diff=d; }
void play_set_input_basis(float fx,float fz){ g_fx=fx; g_fz=fz; }
const Outcome *play_outcome(void){ return &S.out; }
float play_live_time(void){ return S.liveT; }
int play_snapped(void){ return S.snapped; }
int play_user_actor(void){ return S.userAct; }
const char *play_status(void){ return S.statusT>0?S.status:""; }
static void say(const char*m){ snprintf(S.status,sizeof S.status,"%s",m); S.statusT=2.5f; }

/* ---------- ratings ---------- */
static const unsigned char RB[R_COUNT][14]={
 /*      spd acc agi str hnd thp tac cov blk shed awr bt kpw kac */
 /*QB*/ {74,76,72,55,60,86,40,30,35,35,80,60,40,40},
 /*RB*/ {88,90,90,62,70,40,45,35,50,35,70,82,30,30},
 /*FB*/ {75,78,70,80,65,35,55,35,70,40,65,75,30,30},
 /*WR*/ {91,92,91,50,86,35,40,40,45,30,70,72,30,30},
 /*TE*/ {80,80,76,72,76,35,50,40,72,40,68,68,30,30},
 /*OL*/ {58,62,58,85,35,25,35,30,86,75,68,40,25,25},
 /*DL*/ {72,75,70,88,40,25,86,40,45,88,66,40,25,25},
 /*LB*/ {82,84,80,78,50,25,86,66,50,70,76,45,25,25},
 /*CB*/ {92,93,92,55,62,25,66,86,38,40,72,40,25,25},
 /*S */ {88,90,86,64,64,25,78,82,38,45,74,40,25,25},
 /*K */ {70,70,65,45,50,40,40,30,30,30,60,40,80,78}};
static int slotOvr[22];
static void ratings(int i,int teamOvr){
  Act *a=&A[i]; Role r=g_P[i].role; float *dst=&a->vmax; float v[14];
  int ovr=slotOvr[i]?slotOvr[i]:teamOvr;
  for(int k=0;k<14;k++){ float x=RB[r][k]+(ovr-75)*0.7f+Rr(-6,6); v[k]=x<35?35:x>99?99:x; dst[k]=v[k]; }
  a->vmax=3.0f+0.08f*v[0]; a->acc=4.0f+0.075f*v[1];
}
void play_apply_team_ratings(void){}
static int cpuOvrAdj(int team,int userTeam){ (void)userTeam; return 0; }

/* ---------- setup ---------- */
static void place(int i,Role r,float x,float z,float face,int team,int num,unsigned seed){
  player_init(&g_P[i],r,num,team,x,z,face,seed);
  { int nth=0,cnt=0; for(int j=0;j<i;j++) if(g_P[j].team==team&&g_P[j].role==r) nth++; for(int k=0;k<NSLOT;k++) if(SLOT_ROLE[k]==r) cnt++;
    const RPlayer *rp=&g_roster[g_team[team].u][roster_slot(r,nth)]; g_P[i].number=nth<cnt?rp->num:(rp->num+7*(nth-cnt+1))%100; memcpy(g_P[i].nm,rp->name,14);
    g_P[i].hs*=0.94f+0.03f*rp->hgt; g_P[i].ws*=0.88f+0.06f*rp->wgt; g_P[i].ds*=0.9f+0.05f*rp->wgt; { static const uint32_t SK[6]={0xff8cb8e8,0xff6f9ad0,0xff4f7ab0,0xff3a5c8c,0xff2a4468,0xff1d2f4a}; g_P[i].skin=SK[rp->skin%6]; } slotOvr[i]=rp->ovr; }
  memset(&A[i],0,sizeof A[i]); A[i].eng=-1; A[i].tgt=-1; A[i].act=-1; A[i].job=J_IDLE;
}
static const int NUMS[R_COUNT]={12,22,44,81,86,62,91,54,24,31,3};
void play_prepare(const Game *g,PlayType pt,int form,int dform){
  memset(&S,0,sizeof S); S.type=pt; S.off=g->poss; S.def=g->poss^1; S.dir=team_dir(S.off); S.ballTeam=S.off; S.los=g->los; S.carrierEnd=S.tacklerEnd=S.catcher=S.intBy=-1; S.qb=-1; S.carrier=-1; S.kicker=-1; S.ret=-1; S.target=-1; S.userAct=-1;
  float los=S.los; int d=S.dir;
  const FSlot *of=OFF_FORM[form%5], *df=DEF_FORM[dform%4]; int kick=0;
  if(pt==PT_PUNT) of=PUNT_FORM; else if(pt==PT_FG||pt==PT_XP) of=FG_FORM; else if(pt==PT_KICKOFF||pt==PT_ONSIDE){ of=KO_KICK_FORM; kick=1; } else if(pt==PT_KNEEL||pt==PT_SPIKE) of=OFF_FORM[0];
  for(int i=0;i<11;i++){
    const FSlot *s=&of[i]; float z=s->z*d, x=los-d*s->back; unsigned seed=i*7+S.off*91+3;
    int num=NUMS[s->r]+((s->r==R_OL||s->r==R_WR||s->r==R_DL||s->r==R_LB)?(i%4)*(s->r==R_WR?4:1):0);
    place(i,s->r,x,z,d>0?1.5708f:-1.5708f,S.off,num,seed);
    if(s->r==R_QB&&S.qb<0&&!kick) S.qb=i; if(s->r==R_K) S.kicker=i;
    if(!kick && (s->r==R_OL)) player_set_clip(&g_P[i],A_STANCE3);
    ratings(i,g_team[S.off].ovr+(S.off==1?0:0));
  }
  if(pt==PT_PUNT||pt==PT_FG||pt==PT_XP){ for(int i=0;i<11;i++) if(g_P[i].role==R_QB) S.qb=i; }
  if(kick){
    for(int i=0;i<11;i++){ const FSlot *s=&KO_RECV_FORM[i]; float z=s->z*d; place(11+i,s->r,los+d*s->back,z,d>0?-1.5708f:1.5708f,S.def,NUMS[s->r]+(i%4),i*5+S.def*77+9); ratings(11+i,g_team[S.def].ovr); if(s->r==R_CB) S.ret=11+i; }
  } else if(pt==PT_PUNT){
    float zs[8]={-7,-4.5,-2,0,2,4.5,7,0};
    for(int i=0;i<8;i++){ place(11+i,i<8?R_DL:R_LB,los+d*0.9f,zs[i]*d,d>0?-1.5708f:1.5708f,S.def,90+i,i*3+40); ratings(11+i,g_team[S.def].ovr); }
    place(19,R_LB,los+d*7,-14*d,d>0?-1.5708f:1.5708f,S.def,50,41); place(20,R_LB,los+d*7,14*d,d>0?-1.5708f:1.5708f,S.def,51,42); place(21,R_S,los+d*(42),0,d>0?-1.5708f:1.5708f,S.def,31,43); S.ret=21;
    for(int i=19;i<22;i++) ratings(i,g_team[S.def].ovr);
  } else {
    const FSlot *dd=(pt==PT_FG||pt==PT_XP)?DEF_FORM[0]:df;
    for(int i=0;i<11;i++){ const FSlot *s=&dd[i]; float z=s->z*d; place(11+i,s->r,los+d*s->back,z,d>0?-1.5708f:1.5708f,S.def,NUMS[s->r]+(i%4)*(s->r==R_DL?3:1),i*11+S.def*13+5);
      if(s->r==R_DL) player_set_clip(&g_P[11+i],A_STANCE3); ratings(11+i,g_team[S.def].ovr); }
  }
  /* difficulty: CPU gets rating offset handled in begin() via userOff/userDef */
}
static float qbDropDepth(void){ return g_P[S.qb].x*0; }
static const float RT[RT_COUNT][3][2]={ {{35,0}}, {{2,0},{7,-5},{25,-11}}, {{9,0},{9,7},{9,14}}, {{11,0},{9,-1}}, {{11,0},{26,-8},{40,-12}}, {{11,0},{24,9},{34,13}}, {{-1,5},{1,9},{2,13}}, {{1,-4},{4,-14},{6,-24}}, {{7,0},{5.5f,0}}, {{0,0}}, {{-1.5f,4},{-1.5f,4}} };
static const int RTN[RT_COUNT]={1,3,3,2,3,3,3,3,2,0,2};
static void set_route(int i,RouteId id){
  Act *a=&A[i]; Player *p=&g_P[i]; float z0=p->z; int d=S.dir; float sgn=(z0>=0?1.f:-1.f); if(fabsf(z0)<1.0f) sgn=1;
    a->nw=RTN[id]; a->wp=0; a->sit=(id==RT_CURL||id==RT_HITCH||id==RT_SCREEN); a->sitT=0;
  for(int k=0;k<a->nw&&k<4;k++){ a->wx[k]=S.los+d*RT[id][k][0]; a->wz[k]=z0+sgn*RT[id][k][1]; }   /* lat>0 outward, <0 inward */
  (void)qbDropDepth;
}
static void assign_defense(const OPlay *op,DCall dc){
  int def0=11; int rushers[11],nr=0;
  int elig[8],ne=0; for(int i=0;i<11;i++){ Role r=g_P[i].role; if(r==R_WR||r==R_TE||r==R_RB||r==R_FB) elig[ne++]=i; }
  int taken[22]={0};
  int d=S.dir; float los=S.los;
  /* zone anchors (relative to LOS from the defence's viewpoint, positive = toward defence's own goal = offense direction) */
  int zoneN=0;
  for(int k=0;k<11;k++){
    int i=def0+k; Act *a=&A[i]; Role r=g_P[i].role; a->job=J_RUSH;
    if(r==R_DL){ a->job=J_RUSH; continue; }
    int blitz=(dc.scheme==DS_BLITZ)&&(r==R_LB||(r==R_S&&k==9));
    if(blitz){ a->job=J_RUSH; continue; }
    if(dc.scheme==DS_MAN||dc.scheme==DS_BLITZ){
      if(r==R_S&&k==10){ a->job=J_ZONE; a->zx=los+d*20; a->zz=0; continue; }   /* single high safety */
      int best=-1; float bd=1e9f;
      for(int e=0;e<ne;e++){ if(taken[elig[e]]) continue; Role er=g_P[elig[e]].role; if((r==R_LB)&&!(er==R_RB||er==R_FB||er==R_TE)) continue; if((r==R_CB||r==R_S)&&(er==R_RB||er==R_FB)) continue;
        float dd=fabsf(g_P[elig[e]].z-g_P[i].z)+0.2f*fabsf(g_P[elig[e]].x-g_P[i].x); if(dd<bd){bd=dd;best=elig[e];} }
      if(best<0){ for(int e=0;e<ne;e++){ if(taken[elig[e]]) continue; float dd=fabsf(g_P[elig[e]].z-g_P[i].z); if(dd<bd){bd=dd;best=elig[e];} } }
      if(best>=0){ a->job=J_MAN; a->tgt=best; taken[best]=1; } else { a->job=J_ZONE; a->zx=los+d*6; a->zz=g_P[i].z*0.5f; }
    } else {
      a->job=J_ZONE; float depth,zz;
      if(dc.scheme==DS_COVER2){
        if(r==R_S){ depth=20; zz=(k==9?-1:1)*12; } else if(r==R_CB){ depth=7; zz=g_P[i].z>0?15:-15; } else { depth=8; zz=(zoneN++%3-1)*8.f; if(zz==0&&r!=R_LB) zz=6; }
      } else { /* cover 3 */
        if(r==R_CB){ depth=20; zz=g_P[i].z>0?16:-16; } else if(r==R_S&&k==10){ depth=22; zz=0; } else if(r==R_S){ depth=9; zz=g_P[i].z>0?12:-12; }
        else { static const float zl[5]={-9,-3,3,9,0}; depth=7; zz=zl[zoneN++%5]; }
      }
      a->zx=los+d*depth; a->zz=zz*(float)d;   /* z mirrored with dir like formations */
      a->zz=zz*d;
    }
  }
  (void)rushers;(void)nr;(void)op;
}
static void assign_blocks(const OPlay *op){
  int d=S.dir; int ol[5],no=0; for(int i=0;i<11;i++) if(g_P[i].role==R_OL) ol[no++]=i;
  int threats[11],nt=0,usedT[22]={0};
  for(int k=11;k<22;k++) if(A[k].job==J_RUSH||(g_P[k].role==R_LB&&op->type==PT_RUN)||(g_P[k].role==R_DL)) threats[nt++]=k;
  for(int o=0;o<no;o++){ int i=ol[o]; int best=-1; float bd=1e9f; for(int t=0;t<nt;t++){ int k=threats[t]; if(usedT[k]) continue; float dd=fabsf(g_P[k].z-g_P[i].z)+0.15f*fabsf(g_P[k].x-g_P[i].x)+(g_P[k].role==R_LB?2.f:0); if(dd<bd){bd=dd;best=k;} }
    A[i].job=(op->type==PT_RUN)?J_RBLOCK:J_PBLOCK; A[i].tgt=best; if(best>=0) usedT[best]=1; }
  for(int i=0;i<11;i++){ Role r=g_P[i].role; if(r==R_OL||i==S.qb) continue;
    if(r==R_WR||r==R_TE||r==R_RB||r==R_FB){
      int rid=(r==R_WR)?-2:(r==R_TE)?op->te:op->rb;   /* wr resolved below */
      (void)rid; }
  }
  /* skill players */
  int wrn=0; for(int i=0;i<11;i++){ Role r=g_P[i].role; if(r==R_OL||i==S.qb) continue; int rid;
    if(r==R_WR) rid=op->wr[wrn++%3]; else if(r==R_TE) rid=op->te; else rid=op->rb;
    if(op->type==PT_RUN&&op->runKind==3){ rid=RT_BLOCK; }
    if(op->type==PT_RUN&&(r==R_WR)) rid=RT_BLOCK;
    if(rid==RT_BLOCK){
      Act *a=&A[i]; a->job=(op->type==PT_RUN)?J_RBLOCK:J_PBLOCK; a->tgt=-1; float bd=1e9f;
      for(int k=11;k<22;k++){ if(usedT[k]) continue; Role kr=g_P[k].role; int ok=(op->type==PT_RUN)?(r==R_WR?(kr==R_CB||kr==R_S):1):(kr==R_LB||kr==R_DL||(A[k].job==J_RUSH)); if(!ok) continue;
        float dd=sqrtf(sq(g_P[k].z-g_P[i].z)+sq(g_P[k].x-g_P[i].x)); if(dd<bd){bd=dd;a->tgt=k;} }
      if(a->tgt>=0) usedT[a->tgt]=1; if(r==R_RB||r==R_FB) a->job=(op->type==PT_PASS&&op->fake)?J_RBLOCK:a->job;
    } else { A[i].job=J_ROUTE; set_route(i,(RouteId)rid); }
  }
}

static int fRole=-1,fNth,fAuto;
void play_set_focus_auto(int a){ fAuto=a; }
void play_set_focus(int role,int nth){ fRole=role; fNth=nth; }
int play_focus_index(void){ return S.focusOnly?S.userAct:-1; }
void play_stat_info(int *carrier,int *tackler,int *catcher,int *thrower,int *intBy){ *carrier=S.carrierEnd; *tackler=S.tacklerEnd; *catcher=S.catcher; *thrower=S.thrownBy; *intBy=S.intBy; }
void play_begin(const Game *g,PlayType pt,const OCall *oc,const DCall *dc,int userOff,int userDef){
  (void)g; S.userOff=userOff; S.userDef=userDef; S.op=&OPLAYS[oc?oc->play:0]; S.dc=dc?*dc:(DCall){0,1}; S.runKind=S.op->runKind; S.type=pt;
  S.handT=(S.qb>=0&&g_P[S.qb].pose.v[0]>0.f&&g_P[S.qb].z==g_P[S.qb].z)?0.8f:0.8f;
  if(pt==PT_RUN||pt==PT_PASS){
    float qbBack=S.dir*(S.los-g_P[S.qb].x); S.handT=qbBack>3?0.7f:0.95f;
    assign_defense(S.op,S.dc); assign_blocks(S.op);
    A[S.qb].job=J_QB;
    /* run: pick ball carrier and hole */
    if(pt==PT_RUN){
      if(S.runKind==3){ S.carrier=S.qb; S.handed=1; }
      else { int best=-1; for(int i=0;i<11;i++) if(g_P[i].role==R_RB){ best=i; break; } if(best<0) for(int i=0;i<11;i++) if(g_P[i].role==R_FB){ best=i; break; } S.carrier=-1; A[best].job=J_RB; S.target=best; /* runner id */ 
        for(int i=0;i<11;i++) if(g_P[i].role==R_FB&&i!=best){ A[i].job=J_RBLOCK; float bd=1e9f; A[i].tgt=-1; for(int k=11;k<22;k++){ if(g_P[k].role==R_LB){ float dd=fabsf(g_P[k].z-g_P[i].z); if(dd<bd){bd=dd;A[i].tgt=k;} } } } 
        float side=(R()<0.5f)?-1.f:1.f; S.holeZ=(S.runKind==1)?side*Rr(8,11):(S.runKind==2?Rr(-2.5f,2.5f):Rr(-2.5f,2.5f)); }
    }
    if(pt==PT_PASS){ S.nelig=0; for(int i=0;i<11;i++) if(A[i].job==J_ROUTE&&S.nelig<5) S.elig[S.nelig++]=i; S.readT=1.4f+(100-A[S.qb].awr)*0.022f+Rr(0,0.5f); }
  }
  /* user control */
  int userTeam=-1; if(userOff) userTeam=S.off; else if(userDef) userTeam=S.def;
  S.b.x=S.los; S.b.y=0.3f; S.b.z=0; S.b.st=B_DEAD;
  /* difficulty: CPU team rating adjustment */
  int adj=(g_diff==0)?-7:(g_diff==2)?7:0;
  for(int i=0;i<22;i++){ int tm=teamOf(i); int isUser=(tm==S.off&&userOff)||(tm==S.def&&userDef); if(!isUser&&(userOff||userDef)&&adj){ float *v=&A[i].vmax; for(int k=1;k<14;k++) v[k]+=adj; A[i].vmax+=adj*0.02f; } }
  (void)userTeam;
  if(pt==PT_PUNT||pt==PT_FG||pt==PT_XP||pt==PT_KICKOFF||pt==PT_ONSIDE){
    for(int i=0;i<11;i++){ Role r=g_P[i].role; A[i].job=(r==R_K)?J_KICKER:(pt==PT_KICKOFF||pt==PT_ONSIDE)?J_COVERKICK:(r==R_QB&&(pt==PT_FG||pt==PT_XP))?J_HOLDER:J_PBLOCK; A[i].tgt=-1; }
    if(pt==PT_PUNT) for(int i=0;i<11;i++) if(g_P[i].role==R_FB){ A[i].job=J_PBLOCK; }
    for(int i=11;i<22;i++){ A[i].job=(pt==PT_KICKOFF||pt==PT_ONSIDE)?J_BLOCKRET:J_RUSH; }
    if(S.ret>=0) A[S.ret].job=J_RETURN;
    if(pt==PT_PUNT||pt==PT_FG||pt==PT_XP){ for(int i=0;i<11;i++){ if(A[i].job==J_PBLOCK){ int best=-1; float bd=1e9f; for(int k=11;k<19;k++){ if(A[k].eng>=0) continue; float dd=fabsf(g_P[k].z-g_P[i].z); int used=0; for(int j=0;j<i;j++) if(A[j].tgt==k) used=1; if(!used&&dd<bd){bd=dd;best=k;} } A[i].tgt=best; } } }
    if(pt==PT_FG||pt==PT_XP){ for(int k=11;k<22;k++) if(g_P[k].role!=R_DL) A[k].job=J_IDLE; }
  }
  if(pt==PT_KNEEL||pt==PT_SPIKE){ for(int i=0;i<22;i++) A[i].job=J_IDLE; }
  /* user's initially controlled player */
  S.userAct=-1;
  if(userOff){ if(pt==PT_RUN||pt==PT_PASS||pt==PT_KNEEL||pt==PT_SPIKE) S.userAct=S.qb; }
  if(userDef){ float bd=1e9f; for(int i=11;i<22;i++){ if(g_P[i].role==R_DL) continue; float dd=fabsf(g_P[i].z-0)+0; if(dd<bd){ bd=dd; S.userAct=i; } } if(pt==PT_KICKOFF||pt==PT_PUNT||pt==PT_ONSIDE) S.userAct=S.ret; }
  if(userDef&&(pt==PT_KICKOFF||pt==PT_PUNT||pt==PT_ONSIDE)) S.userAct=S.ret;
  if(userDef&&(pt==PT_FG||pt==PT_XP)){ float bz=-1; for(int i=11;i<22;i++){ if(g_P[i].role!=R_DL&&g_P[i].role!=R_LB) continue; float az=fabsf(g_P[i].z); if(az>bz&&az<9.f){ bz=az; S.userAct=i; } } }  /* human rushes the kick from the edge */
  if(userDef&&(pt==PT_FG||pt==PT_XP||pt==PT_PUNT)&&S.userAct>=0&&S.userAct!=S.ret){ for(int i=0;i<11;i++) if(A[i].job==J_PBLOCK&&A[i].tgt==S.userAct) A[i].cd=0.7f; }  /* human rusher gets a better get-off */
  if(!userOff&&!userDef) S.userAct=-1;
  if(pt==PT_KICKOFF||pt==PT_ONSIDE||pt==PT_PUNT){ if(!userDef) S.userAct=-1; }
  S.focusOnly=0; S.callBall=0;
  if(fRole>=0){ int idx=-1,nth=0; if((pt==PT_RUN||pt==PT_PASS)&&(userOff||userDef)) for(int i=0;i<22;i++) if(g_P[i].team==0&&g_P[i].role==(Role)fRole){ if(nth++==fNth){ idx=i; break; } }
    if(idx<0&&(pt==PT_RUN||pt==PT_PASS)&&(userOff||userDef)){ for(int i=0;i<22;i++) if(g_P[i].team==0&&g_P[i].role==(Role)fRole){ idx=i; break; } }
    if(idx>=0){ S.focusOnly=1; S.userAct=idx; if(fAuto){ S.userOff=S.userDef=0; } } else { S.userOff=S.userDef=0; S.userAct=-1; } }
  S.penCheck=(pt==PT_RUN||pt==PT_PASS);
}
void play_snap(void){
  S.snapped=1; S.t=0;
  /* pre-snap penalties */
  if(S.penCheck){
    float r=R();
    if(r<0.006f){ S.out=(Outcome){.kind=PO_PENALTY,.pen_team=S.off,.pen_yds=5,.pen_type=1}; snprintf(S.out.desc,sizeof S.out.desc,"FALSE START, OFFENSE"); S.dead=1; S.resolved=1; return; }
    if(r<0.012f){ S.out=(Outcome){.kind=PO_PENALTY,.pen_team=S.def,.pen_yds=5,.pen_type=2}; snprintf(S.out.desc,sizeof S.out.desc,"OFFSIDE, DEFENSE"); S.dead=1; S.resolved=1; return; }
  }
  for(int i=0;i<22;i++){ if(g_P[i].clip==A_STANCE3) player_set_clip(&g_P[i],A_STAND); }
  S.b.st=B_HELD;
  if(S.type==PT_RUN||S.type==PT_PASS){ S.carrier=S.qb; S.ballTeam=S.off; }
  if(S.type==PT_KNEEL||S.type==PT_SPIKE){ S.carrier=S.qb; }
  if(S.type==PT_PUNT||S.type==PT_FG||S.type==PT_XP){ S.carrier=S.qb>=0&&(S.type!=PT_PUNT)?S.qb:S.kicker; if(S.type==PT_PUNT) S.carrier=S.kicker; }
  if(S.type==PT_KICKOFF||S.type==PT_ONSIDE){ S.b.st=B_HELD; S.carrier=-1; S.b.x=g_P[S.kicker].x; S.b.z=g_P[S.kicker].z; S.b.y=0.3f; S.b.st=B_DEAD; S.kickT=0; }
}
int play_targets(int out[5]){ int n=0; for(int k=0;k<5;k++) out[k]=(k<S.nelig)?S.elig[k]:-1; if(S.type!=PT_PASS) return 0; n=S.nelig; return n; }
int play_phase_is_pass(void){ return S.type==PT_PASS&&S.passThrown==0&&S.carrier==S.qb&&!S.dead; }

/* ---------- movement helpers ---------- */
static void steer(int i,float tx,float tz,float sf,float dt){
  Act *a=&A[i]; Player *p=&g_P[i]; if(a->stun>0) return;
  float dx=tx-p->x, dz=tz-p->z, d=sqrtf(dx*dx+dz*dz); float want=a->vmax*sf*((i==S.carrier&&S.type!=PT_KICKOFF&&S.type!=PT_PUNT)?0.93f:1.0f); if(d<0.05f) want=0;
  float nx=d>0.001f?dx/d:0, nz=d>0.001f?dz/d:0; float dvx=nx*want-p->vx, dvz=nz*want-p->vz;
  float lim=a->acc*dt*(0.55f+0.5f*a->agi/100.f); float dl=sqrtf(dvx*dvx+dvz*dvz);
  if(dl>lim&&dl>0){ dvx*=lim/dl; dvz*=lim/dl; }
  p->vx+=dvx; p->vz+=dvz;
}
static void brake(int i,float dt);
static void steer_arrive(int i,float tx,float tz,float sf,float dt){ Player *p=&g_P[i]; float d=sqrtf(sq(tx-p->x)+sq(tz-p->z)); float lim=sqrtf(2.f*A[i].acc*0.7f*d)/(A[i].vmax+0.01f); if(lim<sf) sf=lim; if(d<0.15f){ brake(i,dt*2); return; } steer(i,tx,tz,sf,dt); }
static void brake(int i,float dt){ Player *p=&g_P[i]; float k=expf(-7.f*dt); p->vx*=k; p->vz*=k; }
static float spd(int i){ return sqrtf(g_P[i].vx*g_P[i].vx+g_P[i].vz*g_P[i].vz); }
static void disengage(int i){ int j=A[i].eng; if(j>=0){ A[j].eng=-1; } A[i].eng=-1; }
static void finish_out(int kind,float spot){ if(S.resolved) return; S.out.kind=kind; S.out.spotX=spot; S.resolved=1; S.dead=1; }
static int ballTeamDir(void){ return team_dir(S.ballTeam); }
static void give_ball(int i){ S.carrier=i; S.b.st=B_HELD; S.ballTeam=teamOf(i); S.turned=(S.ballTeam!=S.off); S.qbCrossed=1; }
static float goalX(int team){ return team_dir(team)*50.f; }

static void score_td(int team){
  S.carrierEnd=S.carrier;
  if(S.resolved) return;
  S.out.td_team=team; S.out.turnover=(team!=S.off); S.out.spotX=goalX(team); finish_out(PO_TD,goalX(team)); say("TOUCHDOWN");
}
static void tackled(int carrier,int tackler){
  S.carrierEnd=carrier; S.tacklerEnd=tackler;
  if(S.resolved) return;
  Player *c=&g_P[carrier]; int bt=S.ballTeam; float x=c->x;
  c->vx=c->vz=0; A[carrier].act=A_FALL; A[carrier].actT=3; player_set_clip(c,A_FALL);
  if(tackler>=0){ A[tackler].act=A_TACKLE; A[tackler].actT=1.2f; player_set_clip(&g_P[tackler],A_TACKLE); g_P[tackler].vx*=0.2f; g_P[tackler].vz*=0.2f; }
  S.out=(Outcome){0}; S.out.is_pass=(S.type==PT_PASS&&S.carrier!=S.qb);
  float own=team_dir(bt)*x;   /* <= -50 means in own end zone */
  if(S.type==PT_PUNT||S.type==PT_KICKOFF||S.type==PT_ONSIDE){
    if(own<=-50){ float yl=(S.type==PT_PUNT)?20:25; x=yl_to_x(yl,bt); S.out.touchback=1; }
    S.out.kind=(S.type==PT_PUNT||S.type==PT_KICKOFF||S.type==PT_ONSIDE)?(S.type==PT_PUNT?PO_PUNT:PO_KICKOFF):PO_SCRIM; S.out.spotX=x; S.out.turnover=1;
    if(S.type==PT_PUNT){ S.out.turnover=(S.ballTeam!=S.off); S.out.retained=S.ballTeam==S.off; if(S.ballTeam==S.off){ S.out.kind=PO_PUNT; } }
    if(S.type!=PT_PUNT){ S.out.retained=(S.ballTeam==S.off); S.out.turnover=!S.out.retained; }
    snprintf(S.out.desc,sizeof S.out.desc,"%s",S.out.touchback?"TOUCHBACK":(S.type==PT_PUNT?"PUNT RETURNED":"KICK RETURNED"));
    S.resolved=1; S.dead=1; return; }
  if(own<=-50){
    if(S.turned){ S.out.kind=PO_SCRIM; S.out.turnover=1; S.out.spotX=yl_to_x(20,bt); snprintf(S.out.desc,sizeof S.out.desc,"TOUCHBACK"); }
    else { S.out.kind=PO_SAFETY; S.out.td_team=S.def; S.out.spotX=x; say("SAFETY"); }
    S.resolved=1; S.dead=1; return; }
  S.out.kind=PO_SCRIM; S.out.spotX=x; S.out.turnover=S.turned; S.resolved=1; S.dead=1;
  if(carrier==S.qb&&S.type==PT_PASS&&!S.passThrown&&S.dir*(x-S.los)<0) say("SACK!");
}
static void fumble(int from,int by){
  (void)by; if(S.resolved||S.b.st==B_LOOSE) return;
  Player *p=&g_P[from]; S.b.x=p->x; S.b.z=p->z; S.b.y=1.0f; S.b.vx=p->vx*0.5f+Rr(-2,2); S.b.vz=p->vz*0.5f+Rr(-2,2); S.b.vy=Rr(3,5);
  S.b.st=B_LOOSE; S.carrier=-1; S.fumbleBy=from; printf("[EVT] FUMBLE\n"); say("FUMBLE!"); A[from].act=A_FALL; A[from].actT=0.6f; A[from].stun=0.8f; S.b.t=0;
}
static void launch_pass(float fx,float fy,float fz,float tx,float tz,float T,float H){
  S.b.st=B_PASS; S.b.fx=fx; S.b.fy=fy; S.b.fz=fz; S.b.tx=tx; S.b.tz=tz; S.b.ty=1.4f; S.b.T=T; S.b.t=0; S.b.H=H; S.carrier=-1;
}
static void throw_to(int tgt,int away){
  int q=S.qb; Player *p=&g_P[q]; Act *a=&A[q]; float press=1.f;
  for(int k=11;k<22;k++) if(A[k].free&&dist(q,k)<3.5f) press=1.6f; if(spd(q)>2.5f) press*=1.2f;
  float tx,tz,T,dd;
  if(away||tgt<0){ float side=(p->z>=0)?1.f:-1.f; tx=p->x+S.dir*Rr(8,14); tz=side*(27.5f+Rr(1,4)); dd=sqrtf(sq(tx-p->x)+sq(tz-p->z)); T=dd/(20+0.1f*a->thp); S.target=-1; say("THROWN AWAY"); }
  else {
    Player *r=&g_P[tgt]; tx=r->x; tz=r->z; T=0.5f;
    for(int it=0;it<3;it++){ dd=sqrtf(sq(tx-p->x)+sq(tz-p->z)); T=dd/(20+0.1f*a->thp); if(T<0.38f) T=0.38f; tx=r->x+r->vx*T*0.95f; tz=r->z+r->vz*T*0.95f; }
    dd=sqrtf(sq(tx-p->x)+sq(tz-p->z));
    float sig=(100.f-(a->thp*0.5f+a->awr*0.5f))*0.012f*(0.4f+dd/18.f)*press; float ang=Rr(0,6.2832f), rr=sig*Rr(0,1.0f);
    tx+=cosf(ang)*rr; tz+=sinf(ang)*rr; S.target=tgt;
  }
  S.b.x=p->x; S.b.z=p->z; S.b.y=1.9f;
  launch_pass(p->x,1.9f,p->z,tx,tz,T,2.0f*T*T);
  S.passThrown=1; S.carrier=-1; S.thrownBy=q; player_set_clip(p,A_THROW); A[q].act=A_THROW; A[q].actT=0.75f;
  if(S.type==PT_PASS&&!away&&R()<0.012f){ S.out=(Outcome){.kind=PO_PENALTY,.pen_team=S.off,.pen_yds=10,.pen_type=3}; snprintf(S.out.desc,sizeof S.out.desc,"HOLDING, OFFENSE"); S.resolved=1; S.dead=1; }
  if(S.userOff&&!S.focusOnly) S.userAct=(S.target>=0)?S.target:S.userAct;
}
static void resolve_catch(void){
  /* ball has arrived at landing point */
  float lx=S.b.tx, lz=S.b.tz; int bestR=-1,bestD=-1; float dr=9,dd=9;
  for(int i=0;i<22;i++){ if(g_P[i].clip==A_FALL&&A[i].stun>0) continue; float d=sqrtf(sq(g_P[i].x-lx)+sq(g_P[i].z-lz)); if(d>1.9f) continue;
    if(teamOf(i)==S.off&&A[i].job!=J_PBLOCK&&A[i].job!=J_RBLOCK&&i!=S.qb){ if(d<dr){dr=d;bestR=i;} } else if(teamOf(i)==S.def){ if(d<dd){dd=d;bestD=i;} } }
  int oob=(fabsf(lz)>26.67f);
  if(bestR<0&&bestD<0){ say("INCOMPLETE"); S.out=(Outcome){0}; S.out.kind=PO_INCOMPLETE; S.out.spotX=lx; S.resolved=1; S.dead=1; S.b.st=B_DEAD; return; }
  /* pass interference chance */
  if(bestR>=0&&bestD>=0&&dd<0.9f&&R()<0.05f){ S.out=(Outcome){.kind=PO_PENALTY,.pen_team=S.def,.pen_yds=0,.pen_type=4,.pen_auto_first=1}; snprintf(S.out.desc,sizeof S.out.desc,"PASS INTERFERENCE, DEFENSE"); S.out.spotX=lx; S.resolved=1; S.dead=1; S.b.st=B_DEAD; return; }
  if(bestR>=0){
    float air=sqrtf(sq(lx-S.b.fx)+sq(lz-S.b.fz)); float uAssist=(S.userDef&&!S.focusOnly&&bestD>=0&&bestD==S.userAct)?1.f:0.f; float p=0.36f+A[bestR].hnd/100.f*0.60f-uAssist*0.14f-clampi((air-11.f)*0.010f,0,0.30f); if(bestD>=0&&dd<1.2f) p-=0.16f+(A[bestD].cov-70)*0.003f; if(dr>1.2f) p-=0.1f; if(p<0.06f)p=0.06f; if(p>0.97f)p=0.97f;
    if(R()<p){ if(oob){ say("INCOMPLETE"); S.out=(Outcome){0}; S.out.kind=PO_INCOMPLETE; S.out.spotX=lx; S.resolved=1; S.dead=1; S.b.st=B_DEAD; return; }
      S.catcher=bestR; give_ball(bestR); S.out.is_pass=1; S.passResolved=1; S.b.st=B_HELD; say("COMPLETE"); player_set_clip(&g_P[bestR],A_CATCH); A[bestR].act=A_CATCH; A[bestR].actT=0.3f; if(S.userOff&&!S.focusOnly) S.userAct=bestR; return; }
    if(bestD>=0&&dd<2.4f&&R()<0.45f+A[bestD].hnd*0.003f){ S.intBy=bestD; give_ball(bestD); S.turned=1; S.b.st=B_HELD; printf("[EVT] INT\n"); say("INTERCEPTED!"); if(S.userDef&&!S.focusOnly) S.userAct=bestD; else if(S.userOff) { float bd=1e9f; for(int i=11;i<22;i++){ float d2=dist(i,bestD); (void)d2; } } return; }
    say("PASS BROKEN UP"); S.out=(Outcome){0}; S.out.kind=PO_INCOMPLETE; S.out.spotX=lx; S.resolved=1; S.dead=1; S.b.st=B_DEAD; return; }
  /* defender only */
  if(R()<0.42f+A[bestD].hnd*0.002f){ S.intBy=bestD; give_ball(bestD); S.turned=1; S.b.st=B_HELD; printf("[EVT] INT\n"); say("INTERCEPTED!"); if(S.userDef&&!S.focusOnly) S.userAct=bestD; return; }
  say("INCOMPLETE"); S.out=(Outcome){0}; S.out.kind=PO_INCOMPLETE; S.out.spotX=lx; S.resolved=1; S.dead=1; S.b.st=B_DEAD;
}

/* ---------- kicking ---------- */
/* ---- human kicking: timing meter (X at the peak = full quality) + stick aim ---- */
static float kmeter(float t){ float ph=(t-0.35f)/1.3f; ph-=floorf(ph); return ph<0.5f?ph*2.f:(1.f-ph)*2.f; }
static float kick_gate(float base){ if(!S.kUser) return base; float g=S.kPressed?S.kPressT+0.12f:3.2f; return g>base?g:base; }
static float stick_aim_z(const Pad *pd){ float ix=pd->lx/127.f, iy=-pd->ly/127.f; float dz=g_fz*iy+g_fx*ix; return clampi(dz,-1,1); }
static void kick_human_update(const Pad *pd){
  int T=S.type; S.kUser=(S.userOff&&!S.focusOnly&&(T==PT_PUNT||T==PT_FG||T==PT_XP||T==PT_KICKOFF||T==PT_ONSIDE));
  if(!S.kUser||S.kickT||S.kPressed||S.t<0.35f) return;
  float m=kmeter(S.t); S.kAim=stick_aim_z(pd); int press=(pd->pressed&PSP_CTRL_CROSS)?1:0;
  if(g_qa_kick){ if(S.kTgt<=0) S.kTgt=(g_qa_kick&2)?clampi(0.5f+Rr(-0.3f,0.3f),0.1f,1):clampi(0.85f+Rr(-0.15f,0.15f),0.3f,1); float ph=(S.t-0.35f)/1.3f; ph-=floorf(ph); if(ph<0.5f&&m>=S.kTgt) press=1; }
  if(press){ S.kPressed=1; S.kPressT=S.t; S.kQ=m; }
  else if(S.t>=3.15f){ S.kPressed=1; S.kPressT=S.t; S.kQ=0.3f; }
}
int play_kick_meter(float *m,int *pressed,float *aim){ if(!S.kUser||S.kickT||S.t<0.35f) return 0; *m=S.kPressed?S.kQ:kmeter(S.t); *pressed=S.kPressed; *aim=S.kAim; return 1; }
static void launch_kick(void){
  int k=S.kicker; Player *p=&g_P[k]; Act *a=&A[k]; int d=S.dir;
  if(S.type==PT_PUNT||S.type==PT_FG||S.type==PT_XP){ /* kick blocking: free rushers near the kicker/holder, plus extra risk if a human holds the kick */
    int hold=(S.type==PT_PUNT)?k:(S.qb>=0?S.qb:k); int nfree=0; for(int i=11;i<22;i++){ if(A[i].eng<0&&A[i].free&&dist(i,hold)<3.2f) nfree++; }
    float late=(S.kUser&&S.t>(S.type==PT_PUNT?2.2f:1.5f))?(S.t-(S.type==PT_PUNT?2.2f:1.5f))*0.06f:0.f; float pb=((S.type==PT_PUNT)?0.016f:(S.type==PT_FG)?0.024f:0.005f)+0.09f*nfree+late; if(pb>0.6f) pb=0.6f;
    if(S.userDef&&!S.focusOnly&&S.userAct>=0&&S.userAct!=S.ret){ float dh=dist(S.userAct,hold); float ph=0; if(dh<2.2f) ph=0.35f; else if(dh<4.0f) ph=0.12f; else if(dh<5.2f) ph=0.05f; if(dh<5.2f&&A[S.userAct].act==A_DIVE&&A[S.userAct].actT>0) ph+=0.10f; if((S.type==PT_FG||S.type==PT_XP)&&A[S.userAct].act==A_DIVE&&A[S.userAct].actT>0.3f&&fabsf(g_P[S.userAct].z-g_P[hold].z)<5.5f&&fabsf(S.dir*(g_P[S.userAct].x-S.los))<3.5f&&ph<0.15f) ph=0.15f; /* leaping block at the line */ if(ph>pb) pb=ph; }
    float dbg=(S.userDef&&S.userAct>=0)?dist(S.userAct,hold):-1.f; int ebg=(S.userDef&&S.userAct>=0)?A[S.userAct].eng:-9; int blk=(R()<pb); if(S.userDef&&S.userAct>=0) printf("[KBX] t=%.2f user %d x=%.1f z=%.1f hold %d x=%.1f z=%.1f stun %.2f act %d actT %.2f\n",S.t,S.userAct,g_P[S.userAct].x,g_P[S.userAct].z,hold,g_P[hold].x,g_P[hold].z,A[S.userAct].stun,A[S.userAct].act,A[S.userAct].actT);
    printf("[KB] dh %.1f eng %d t%d nfree %d p %.3f blk %d ud %d uD %d uA %d\n",dbg,ebg,S.type,nfree,pb,blk,(S.userDef&&S.userAct>=0&&S.userAct!=S.ret),S.userDef,S.userAct);
    if(blk){ S.out=(Outcome){0}; S.resolved=1; S.dead=1; S.b.st=B_DEAD; S.kickT=1; S.carrier=-1;
      if(S.type==PT_PUNT){ S.out.kind=PO_SCRIM; S.out.turnover=1; S.out.spotX=g_P[k].x-d*Rr(0,4); snprintf(S.out.desc,sizeof S.out.desc,"PUNT BLOCKED"); }
      else { S.out.kind=(S.type==PT_XP)?PO_XP_MISS:PO_FG_MISS; S.out.spotX=S.los; snprintf(S.out.desc,sizeof S.out.desc,"BLOCKED"); }
      say(S.type==PT_PUNT?"PUNT BLOCKED!":"KICK BLOCKED!"); return; } }

  if(S.type==PT_PUNT){
    float qk=S.kUser?S.kQ:0.85f; float D=(28+a->kpw*0.18f+Rr(-4,4))*(S.kUser?(0.80f+0.3f*qk):1.f); float T=3.2f+D*0.02f; float lz=S.kUser?clampi(p->z+S.kAim*16.f+Rr(-4,4)*(1.3f-qk),-34,34):p->z+Rr(-5,5);
    float lx=p->x+d*D; S.kickDist=D; S.b.st=B_KICK; S.b.fx=p->x; S.b.fy=1.0f; S.b.fz=p->z; S.b.tx=lx; S.b.tz=lz; S.b.ty=1.2f; S.b.T=T; S.b.t=0; S.b.H=1.6f*T*T; S.carrier=-1; S.kickT=1;
  } else if(S.type==PT_KICKOFF){
    float qk=S.kUser?S.kQ:0.85f; float D=(58+a->kpw*0.10f+Rr(-5,5))*(S.kUser?(0.82f+0.2f*qk):1.f); float T=3.9f; float lz=S.kUser?clampi(S.kAim*16.f+Rr(-6,6)*(1.3f-qk),-34,34):Rr(-10,10); float lx=p->x+d*D;
    S.b.st=B_KICK; S.b.fx=p->x; S.b.fy=0.5f; S.b.fz=p->z; S.b.tx=lx; S.b.tz=lz; S.b.ty=1.2f; S.b.T=T; S.b.t=0; S.b.H=1.6f*T*T; S.carrier=-1; S.kickT=1;
  } else if(S.type==PT_ONSIDE){
    float D=Rr(11,14); float lz=S.kUser?clampi(S.kAim*14.f+Rr(-4,4),-26,26):Rr(-12,12); float T=1.0f;
    S.b.st=B_KICK; S.b.fx=p->x; S.b.fy=0.4f; S.b.fz=p->z; S.b.tx=p->x+d*D; S.b.tz=lz; S.b.ty=0.4f; S.b.T=T; S.b.t=0; S.b.H=1.2f; S.carrier=-1; S.kickT=1; S.onside=1;
  } else { /* FG / XP */
    float goal=goalX(S.off); float dist_=fabsf(goal-p->x)+(S.type==PT_XP?0:0)+10.0f-0.0f; dist_=fabsf(goal-S.los)+17.f; if(S.type==PT_XP) dist_=33.f;
    float pm=1.05f-(dist_-20)*0.0165f+(a->kac-75)*0.006f+(a->kpw-75)*0.004f; if(S.kUser){ float qk=S.kQ; pm*=0.62f+0.43f*qk; float ax=fabsf(S.kAim); if(ax>0.35f) pm*=1.f-0.6f*(ax-0.35f); } if(dist_>62) pm=0.03f; if(pm>0.985f) pm=0.985f; if(pm<0.02f) pm=0.02f;
    S.kickGood=(R()<pm); float T=dist_/21.f; if(T<1.2f)T=1.2f; float tz=0; float ty=5.6f; float tx=goal+d*0.0f;
    if(!S.kickGood){ int mode=(int)(R()*3); if(mode==0){ tz=(R()<0.5f?-1:1)*Rr(3.8f,6); } else if(mode==1){ tz=Rr(-1.5f,1.5f); ty=1.0f; tx=goal-d*Rr(2,9); } else { tz=(R()<0.5f?-1:1)*Rr(3.2f,4.5f); } }
    else tz=Rr(-2,2);
    S.b.st=B_FG; S.b.fx=S.b.x; S.b.fy=0.3f; S.b.fz=S.b.z; S.b.tx=tx; S.b.tz=tz; S.b.ty=ty; S.b.T=T; S.b.t=0; S.b.H=1.1f*T*T*0.7f; S.carrier=-1; S.kickT=1; S.kickDist=dist_;
  }
  player_set_clip(p,A_KICK); a->act=A_KICK; a->actT=0.9f; a->stun=0;
}
static void pick_loose(int i){
  if((S.type==PT_KICKOFF||S.type==PT_PUNT)&&teamOf(i)==S.off&&!S.onside){ /* kicking team can't advance an untouched kick: dead at spot, receivers' ball */
    float x=g_P[i].x; int ez=(S.dir*x>=50.f); S.out=(Outcome){0}; S.out.kind=(S.type==PT_PUNT)?PO_PUNT:PO_KICKOFF; S.out.turnover=1;
    if(ez){ S.out.spotX=yl_to_x(S.type==PT_PUNT?20:25,S.def); S.out.touchback=1; snprintf(S.out.desc,sizeof S.out.desc,"TOUCHBACK"); } else { S.out.spotX=x; snprintf(S.out.desc,sizeof S.out.desc,"KICK DOWNED"); }
    S.resolved=1; S.dead=1; S.b.st=B_DEAD; return; }
  if(S.type==PT_ONSIDE&&S.onside&&!S.onsideDone){ /* onside recovery is decided by a roll, not by who stands closest: ~8-25% for the kicking team depending on kick quality, hands-team help lowers it */
    S.onsideDone=1; float q=S.kUser?S.kQ:0.5f; float pK=0.04f+0.16f*q; Act *ur=(S.userDef&&S.userAct>=0)?&A[S.userAct]:NULL;
    if(ur&&dist(S.userAct,i)<3.0f) pK*=(ur->act==A_DIVE&&ur->actT>0)?0.4f:0.7f;
    int win=(R()<pK)?S.off:S.def; int best=-1; float bd=1e9f; for(int k=0;k<22;k++){ if(teamOf(k)!=win) continue; float dd=sqrtf(sq(g_P[k].x-S.b.x)+sq(g_P[k].z-S.b.z)); if(dd<bd){bd=dd;best=k;} }
    printf("[EVT] ONSIDE pK %.2f win %s\n",pK,win==S.off?"KICK":"RECV"); if(best>=0) i=best; }
  give_ball(i); S.b.st=B_HELD; if(!S.focusOnly){ if(S.userDef&&teamOf(i)==S.def) S.userAct=i; if(S.userOff&&teamOf(i)==S.off&&S.type!=PT_PUNT) S.userAct=i; } }

/* ---------- AI helpers ---------- */
static int nearest_def_to(float x,float z,int *which,float *dout){ int b=-1; float bd=1e9f; for(int i=0;i<22;i++){ if(teamOf(i)==S.ballTeam) continue; float d=sqrtf(sq(g_P[i].x-x)+sq(g_P[i].z-z)); if(d<bd){bd=d;b=i;} } if(dout)*dout=bd; (void)which; return b; }
static void run_ai(int i,float dt){
  Player *p=&g_P[i]; int dir=ballTeamDir(); float bestScore=1e9f, bh=0;
  for(int k=-3;k<=3;k++){ float ang=k*0.38f; float hx=cosf(ang)*dir, hz=sinf(ang);   /* heading */
    float sc=fabsf((float)k)*0.35f;
    for(int d=0;d<22;d++){ if(teamOf(d)==S.ballTeam||(g_P[d].clip==A_FALL&&A[d].stun>0.3f)) continue; float rx=g_P[d].x-p->x, rz=g_P[d].z-p->z; float al=rx*hx+rz*hz; if(al<-1.f||al>11.f) continue; float lat=fabsf(rx*hz-rz*hx); if(lat<2.6f) sc+=(2.6f-lat)*(1.f-al/12.f)*2.2f; }
    float zt=p->z+hz*6; if(fabsf(zt)>24.f) sc+=(fabsf(zt)-24.f)*0.6f;
    if(sc<bestScore){bestScore=sc;bh=ang;} }
  float hx=cosf(bh)*dir, hz=sinf(bh); steer(i,p->x+hx*6,p->z+hz*6,(A[i].job==J_RETURN)?1.0f:0.88f,dt);
  /* AI evasive moves */
  Act *a=&A[i];
  if(a->evadeT<=0){ float dd; int n=nearest_def_to(p->x,p->z,NULL,&dd); if(n>=0&&dd<1.6f&&spd(i)>3.f&&R()<0.012f){ int spin=R()<0.4f; a->evade=spin?0.22f:0.24f; a->evadeT=1.1f; a->act=spin?A_SPIN:A_JUKE; a->actT=0.55f; player_set_clip(p,(AnimId)a->act); a->actT=0.55f;
      float side=(g_P[n].z>p->z)?-1.f:1.f; p->vz+=side*3.2f; } }
}
static void intercept(int i,int c,float *tx,float *tz){
  Player *p=&g_P[i],*q=&g_P[c]; float s=A[i].vmax; float rx=q->x-p->x, rz=q->z-p->z; float vx=q->vx, vz=q->vz;
  float a=vx*vx+vz*vz-s*s, b=2*(rx*vx+rz*vz), cc=rx*rx+rz*rz; float t=-1;
  if(fabsf(a)<1e-3f){ if(fabsf(b)>1e-3f) t=-cc/b; }
  else { float disc=b*b-4*a*cc; if(disc>=0){ float sq_=sqrtf(disc); float t1=(-b-sq_)/(2*a), t2=(-b+sq_)/(2*a); if(t1>t2){float tt=t1;t1=t2;t2=tt;} t=(t1>0)?t1:t2; } }
  if(t<0) t=sqrtf(cc)/(s+0.1f); if(t>2.2f) t=2.2f;
  *tx=q->x+vx*t; *tz=q->z+vz*t;
}
static void defender_ai(int i,float dt){
  Act *a=&A[i]; Player *p=&g_P[i];
  float cx=0,cz=0; int haveBall=(S.carrier>=0);
  if(S.b.st==B_PASS){ cx=S.b.tx; cz=S.b.tz; }
  /* carrier pursuit */
  int carrierActive=haveBall&&S.carrier!=S.qb;
  if(S.carrier==S.qb&&S.qbCrossed) carrierActive=1;
  if(S.carrier==S.qb&&S.type==PT_RUN&&S.runKind==3) carrierActive=1;
  if(S.type!=PT_RUN&&S.type!=PT_PASS&&haveBall) carrierActive=1;
  if(S.ballTeam!=S.off&&haveBall) carrierActive=1;
  if(a->react>0) a->react-=dt;
  if(carrierActive&&S.carrier>=0){
    Player *c=&g_P[S.carrier]; if(teamOf(i)!=S.ballTeam){ float d=sqrtf(sq(c->x-p->x)+sq(c->z-p->z)); float lead=clampi(d/(a->vmax+0.1f),0,1.4f);
      if(a->react<=0&&a->hasRead==0){ a->hasRead=1; a->react=0.05f+(100-a->awr)*0.003f; }
      (void)lead; if(a->react<=0||d<4){ float tx,tz; intercept(i,S.carrier,&tx,&tz); steer(i,tx,tz,1.0f,dt); return; } }
  }
  if(S.b.st==B_PASS&&teamOf(i)==S.def){
    float d=sqrtf(sq(cx-p->x)+sq(cz-p->z));
    if(a->job==J_MAN||a->job==J_ZONE||d<9){ if(d<14){ steer(i,cx,cz,1.0f,dt); return; } }
  }
  switch(a->job){
  case J_RUSH: { if(a->eng>=0) return; if(S.type==PT_PASS||S.type==PT_RUN||S.type==PT_PUNT){ Player *q=&g_P[S.qb>=0?S.qb:S.kicker]; if(S.carrier==S.qb||S.type==PT_PUNT){ float lead=0.0f; steer(i,q->x,q->z,a->free?1.0f:0.95f,dt); (void)lead; } else steer(i,S.carrier>=0?g_P[S.carrier].x:q->x,S.carrier>=0?g_P[S.carrier].z:q->z,1.0f,dt); } break; }
  case J_MAN: { int t=a->tgt; if(t<0){ brake(i,dt); break; } Player *r=&g_P[t]; float aimx=r->x+S.dir*1.1f+r->vx*0.15f, aimz=r->z+r->vz*0.15f; float d=sqrtf(sq(aimx-p->x)+sq(aimz-p->z)); float f=0.9f+0.1f*a->cov/100.f; if(d<1.0f) f=clampi(spd(t)/(a->vmax+0.01f)+0.15f,0.2f,1.f); steer(i,aimx,aimz,f,dt); break; }
  case J_ZONE: { float ax=a->zx, az=a->zz; /* shade toward nearest receiver in zone */
    float bd=7.f; int bt=-1; for(int k=0;k<11;k++){ if(A[k].job!=J_ROUTE) continue; float d=sqrtf(sq(g_P[k].x-ax)+sq(g_P[k].z-az)); if(d<bd){bd=d;bt=k;} }
    if(bt>=0){ ax=ax*0.4f+(g_P[bt].x+S.dir*1.2f)*0.6f; az=az*0.4f+g_P[bt].z*0.6f; }
    float d=sqrtf(sq(ax-p->x)+sq(az-p->z)); steer(i,ax,az,d>1.0f?0.92f:0.35f,dt); break; }
  case J_BLOCKRET: { /* kick return blockers: engage nearest coverage player, hold the block until beaten */
    if(a->eng>=0){ a->engT+=dt; Player *o=&g_P[a->eng]; steer(i,o->x,o->z,0.0f,dt); brake(i,dt); o->vx*=0.55f; o->vz*=0.55f; a->tick+=dt;
      if(a->tick>=0.15f){ a->tick=0; int e=a->eng; float diff=(A[e].shed*0.6f+A[e].str*0.4f)-(a->blk*0.7f+a->str*0.3f); float pf=0.05f+diff/700.f; if(g_P[i].role==R_RB||g_P[i].role==R_WR||g_P[i].role==R_CB) pf+=0.02f; if(pf<0.01f) pf=0.01f; if(pf>0.22f) pf=0.22f; if(R()<pf){ A[e].free=1; A[e].react=0.1f; a->cd=0.8f; disengage(i); } }
      break; }
    int best=-1; float bd=1e9f; for(int k=0;k<11;k++){ if(k==S.kicker) continue; float dd=sqrtf(sq(g_P[k].x-p->x)+sq(g_P[k].z-p->z)); if(dd<bd&&A[k].eng<0){bd=dd;best=k;} }
    if(best>=0&&S.b.t>0.5f){ steer(i,g_P[best].x,g_P[best].z,0.85f,dt); if(bd<1.1f&&a->eng<0&&A[best].eng<0&&a->cd<=0){ a->eng=best; A[best].eng=i; a->engT=0; a->tick=0; } }
    else steer(i,a->zx!=0?a->zx:p->x,p->z,0.3f,dt); break; }
  case J_IDLE: default: brake(i,dt); break; }
}

static void offense_ai(int i,float dt){
  Act *a=&A[i]; Player *p=&g_P[i]; int d=S.dir;
  switch(a->job){
  case J_ROUTE: {
    if(S.carrier==i){ run_ai(i,dt); return; }
    if(S.b.st==B_PASS&&S.target==i){ steer(i,S.b.tx,S.b.tz,1.0f,dt); return; }
    if(a->wp<a->nw){ float dx=a->wx[a->wp]-p->x, dz=a->wz[a->wp]-p->z; float dd=sqrtf(dx*dx+dz*dz); if(dd<0.9f){ a->wp++; }
      steer(i,a->wx[a->wp<a->nw?a->wp:a->nw-1],a->wz[a->wp<a->nw?a->wp:a->nw-1],0.97f,dt); }
    else if(a->sit){ brake(i,dt); a->sitT+=dt; a->look=1; a->lx=g_P[S.qb].x; a->lz=g_P[S.qb].z; }
    else { steer(i,p->x+d*10,p->z+(a->nw?(a->wz[a->nw-1]-a->wz[a->nw>1?a->nw-2:0])*0.5f:0),0.95f,dt); }
    break; }
  case J_RB: { /* before handoff: approach the mesh point */
    if(S.carrier==i){ if(dist(i,S.qb)<1e8f&&S.dir*(p->x-S.los)<1.5f&&!a->hasRead){ steer(i,S.los+d*2.0f,S.holeZ,1.0f,dt); } else { a->hasRead=1; run_ai(i,dt); } }
    else { Player *q=&g_P[S.qb]; steer(i,q->x-d*0.4f,(q->z+p->z)*0.5f*0.0f+q->z+(p->z>q->z?0.9f:-0.9f),0.8f,dt); }
    break; }
  case J_PBLOCK: case J_RBLOCK: {
    int t=a->tgt; int run=(a->job==J_RBLOCK);
    if(a->eng>=0){ a->engT+=dt; Player *o=&g_P[a->eng]; steer(i,o->x-(run?0.0f:0.0f)+0,o->z,0.0f,dt); brake(i,dt);
      /* push */ a->tick+=dt; if(a->tick>=0.15f){ a->tick=0; int e=a->eng; float diff=(A[e].shed*0.6f+A[e].str*0.4f)-(a->blk*0.7f+a->str*0.3f);
        float pf=run?0.048f+diff/700.f:0.02f+diff/900.f; if(S.userDef&&!S.focusOnly&&e==S.userAct&&(S.type==PT_PUNT||S.type==PT_FG||S.type==PT_XP||S.type==PT_PASS)) pf+=(S.type==PT_PASS?0.06f:0.16f); if(g_P[i].role==R_WR||g_P[i].role==R_RB||g_P[i].role==R_FB) pf+=0.03f; if(pf<0.004f)pf=0.004f; if(pf>0.2f)pf=0.2f;
        if(R()<pf){ A[e].free=1; A[e].react=0.1f; a->cd=0.7f; disengage(i); } }
      if(run&&a->eng>=0){ Player *o=&g_P[a->eng]; float dirx=d; float lat=(S.holeZ-o->z); lat=lat>0?1.f:-1.f; steer(a->eng,o->x+dirx*3,o->z+lat*1.2f,0.0f,dt); o->vx=dirx*1.0f; o->vz=lat*0.45f; p->vx=o->vx*0.9f; p->vz=o->vz*0.9f; }
      else if(a->eng>=0){ Player *o=&g_P[a->eng]; o->vx*=0.2f; o->vz*=0.2f; }
      break; }
    if(a->cd>0) a->cd-=dt;
    if(t<0||A[t].eng>=0){ /* find another */ int best=-1; float bd=1e9f; for(int k=11;k<22;k++){ if(A[k].eng>=0) continue; float dd=sqrtf(sq(g_P[k].x-p->x)+sq(g_P[k].z-p->z)); if(dd<bd&&dd<(run?9.f:3.5f)){bd=dd;best=k;} } a->tgt=t=best; }
    if(t<0){ if(!run){ steer(i,p->x-d*0.2f,p->z,0.3f,dt); } else steer(i,p->x+d*6,p->z,0.7f,dt); break; }
    { Player *o=&g_P[t]; float dx=o->x-p->x, dz=o->z-p->z, dd=sqrtf(dx*dx+dz*dz);
      if(run) steer(i,o->x,o->z,0.95f,dt); else { Player *q=&g_P[S.qb>=0?S.qb:S.kicker]; float qx=q->x-o->x,qz=q->z-o->z,ql=sqrtf(qx*qx+qz*qz)+0.001f; steer(i,o->x+qx/ql*0.9f,o->z+qz/ql*0.9f,0.9f,dt); }
      if(dd<1.15f&&a->cd<=0&&A[t].eng<0&&a->eng<0){ a->eng=t; A[t].eng=i; a->engT=0; a->tick=0; A[t].free=0; } }
    break; }
  case J_QB: break;
  default: brake(i,dt); break; }
}
static void anim_select(int i,float dt){
  Act *a=&A[i]; Player *p=&g_P[i]; float s=spd(i); AnimId c;
  if(a->actT>0){ a->actT-=dt; c=(AnimId)a->act; }
  else if(a->stun>0){ c=a->stun>0.35f?A_FALL:A_GETUP; }
  else if(a->eng>=0) c=A_BLOCK;
  else if(!S.snapped&&(p->role==R_OL||p->role==R_DL)&&S.type!=PT_KICKOFF&&S.type!=PT_ONSIDE&&S.type!=PT_FG&&S.type!=PT_PUNT) c=A_STANCE3;
  else if(S.carrier==i&&S.type==PT_PASS&&i==S.qb&&S.b.st==B_HELD&&!S.passThrown&&s<2.f) c=A_QBDROP;
  else if(S.dead&&S.out.td_team==teamOf(i)&&S.out.kind==PO_TD) c=A_CELEBRATE;
  else if(s>7.8f) c=A_SPRINT; else if(s>4.2f) c=A_RUN; else if(s>0.9f){ float fx=sinf(p->face),fz=cosf(p->face); float dot=(p->vx*fx+p->vz*fz)/(s+0.001f); c=(dot<-0.3f)?A_BACKPEDAL:A_WALK; }
  else c=A_STAND;
  if(a->evadeT>0) a->evadeT-=dt;
  if(S.dead&&a->actT<=0&&a->stun<=0&&c==A_STAND&&S.out.kind!=PO_TD) c=A_STAND;
  player_set_clip(p,c); if(a->act==A_FALL&&a->actT<=0) a->act=-1;
  /* facing */
  float want=p->face;
  if(a->eng>=0){ Player *o=&g_P[a->eng]; want=atan2f(o->x-p->x,o->z-p->z); }
  else if(a->look){ want=atan2f(a->lx-p->x,a->lz-p->z); }
  else if(s>0.8f) want=atan2f(p->vx,p->vz);
  float df=want-p->face; while(df>3.14159f)df-=6.2832f; while(df<-3.14159f)df+=6.2832f; p->face+=df*(1.f-expf(-10.f*dt));
}
static void separation(void){
  for(int i=0;i<22;i++) for(int j=i+1;j<22;j++){ if(A[i].eng==j||A[j].eng==i) continue; Player *a=&g_P[i],*b=&g_P[j]; float dx=b->x-a->x,dz=b->z-a->z,d2=dx*dx+dz*dz; const float r=0.62f;
    if(d2<r*r&&d2>1e-6f){ float d=sqrtf(d2),push=(r-d)*0.5f; dx/=d; dz/=d; a->x-=dx*push; a->z-=dz*push; b->x+=dx*push; b->z+=dz*push; } }
}
/* ---------- user input ---------- */
extern int g_qa_fwd;
static void user_move(int i,const Pad *pd,float dt,float maxf){
  float ix=pd->lx/127.f, iy=-pd->ly/127.f; float mag=sqrtf(ix*ix+iy*iy); if(mag>1) mag=1;
  float fx=g_fx,fz=g_fz,rx=-fz,rz=fx;
  if((g_qa_fwd&2)&&teamOf(i)==S.def){ /* QA: emulated human defender: cover nearest receiver, then chase ball/carrier */
    if(S.carrier==i){ float wx=(S.type==PT_KICKOFF||S.type==PT_PUNT||S.type==PT_ONSIDE)?(float)(-S.dir):(float)ballTeamDir(), wz=0.55f*sinf(S.t*2.2f+i); iy=wx*fx+wz*fz; ix=wx*rx+wz*rz; mag=1; }
    else {
    if((S.type==PT_FG||S.type==PT_XP||S.type==PT_PUNT)&&i!=S.ret){ int hold=(S.type==PT_PUNT)?S.kicker:S.qb; float wx=g_P[hold].x-g_P[i].x, wz=g_P[hold].z-g_P[i].z; float l=sqrtf(wx*wx+wz*wz)+1e-4f; if((l<(S.type==PT_PUNT?5.2f:3.4f)||((S.type==PT_FG||S.type==PT_XP)&&S.t>0.85f))&&A[i].actT<=0&&!S.kickT){ A[i].act=A_DIVE; A[i].actT=0.7f; } wx/=l; wz/=l; iy=wx*fx+wz*fz; ix=wx*rx+wz*rz; mag=1; }
    else {
    float tx,tz; if(S.b.st==B_PASS||S.b.st==B_KICK){ tx=S.b.tx; tz=S.b.tz; } else if(S.qb<0&&S.carrier<0){ tx=S.b.x; tz=S.b.z; } else if(S.carrier>=0&&S.carrier!=S.qb){ tx=g_P[S.carrier].x; tz=g_P[S.carrier].z; } else { float bd=1e9f; tx=g_P[S.qb].x; tz=g_P[S.qb].z; for(int k=0;k<11;k++){ if(A[k].job!=J_ROUTE) continue; float d2=sq(g_P[k].x-g_P[i].x)+sq(g_P[k].z-g_P[i].z); if(d2<bd){ bd=d2; tx=g_P[k].x; tz=g_P[k].z; } } }
    float wx=tx-g_P[i].x, wz=tz-g_P[i].z; float l=sqrtf(wx*wx+wz*wz)+1e-4f; wx/=l; wz/=l; iy=wx*fx+wz*fz; ix=wx*rx+wz*rz; mag=l>1.0f?1.f:0.f; } } }
  else if((g_qa_fwd&4)&&teamOf(i)==S.off&&S.b.st==B_PASS&&i!=S.qb){ /* QA: emulated human receiver runs to the ball */
    float wx=S.b.tx-g_P[i].x, wz=S.b.tz-g_P[i].z; float l=sqrtf(wx*wx+wz*wz)+1e-4f; wx/=l; wz/=l; iy=wx*fx+wz*fz; ix=wx*rx+wz*rz; mag=l>0.6f?1.f:0.f; }
  else if((g_qa_fwd&1)&&S.ballTeam==S.off){ float wx=(float)ballTeamDir(), wz=0.55f*sinf(S.t*2.2f+i); iy=wx*fx+wz*fz; ix=wx*rx+wz*rz; mag=1; }
  float dx=fx*iy+rx*ix, dz=fz*iy+rz*ix;
  if(mag>0.12f){ float l=sqrtf(dx*dx+dz*dz); dx/=l; dz/=l; float sf=maxf*(mag<0.4f?0.35f:mag<0.85f?0.7f:1.0f); steer(i,g_P[i].x+dx*5,g_P[i].z+dz*5,sf,dt); S.inx=dx; S.inz=dz; }
  else { brake(i,dt); S.inx=S.inz=0; }
}
static void carrier_actions(int i,const Pad *pd){
  Act *a=&A[i]; Player *p=&g_P[i]; if(a->evadeT>0) return;
  float hx=p->vx,hz=p->vz,hl=sqrtf(hx*hx+hz*hz); if(hl<0.1f){ hx=ballTeamDir(); hz=0; hl=1; } hx/=hl; hz/=hl;
  float px=-hz,pz=hx;                       /* perpendicular */
  float dot=S.inx*px+S.inz*pz; float sg=(dot>=0)?1.f:-1.f; if(fabsf(dot)<0.15f&&0) sg=1;
  if(pd->pressed&PSP_CTRL_SQUARE){ a->evade=0.26f; a->evadeT=0.5f; a->act=A_JUKE; a->actT=0.5f; p->vx+=px*sg*3.4f; p->vz+=pz*sg*3.4f; }
  else if(pd->pressed&PSP_CTRL_CIRCLE){ a->evade=0.24f; a->evadeT=0.65f; a->act=A_SPIN; a->actT=0.6f; p->vx+=px*sg*1.2f; p->vz+=pz*sg*1.2f; }
  else if(pd->pressed&PSP_CTRL_TRIANGLE){ a->evade=0.0f; a->evadeT=0.5f; a->act=A_BLOCK; a->actT=0.45f; a->hasRead=2; }
  else if(pd->pressed&PSP_CTRL_CROSS){ a->act=A_DIVE; a->actT=0.9f; a->evadeT=1.0f; p->vx=hx*8.5f; p->vz=hz*8.5f; a->hasRead=3; }
}

static void tackle_check(void){
  int c=S.carrier; if(c<0||S.b.st!=B_HELD||S.resolved) return; int ct=teamOf(c); Player *cp=&g_P[c]; Act *ca=&A[c]; (void)cp;
  int cand[8],nc=0;
  for(int i=0;i<22;i++){ if(teamOf(i)==ct||A[i].stun>0||A[i].eng>=0) continue; float r=1.35f+((S.userDef&&!S.focusOnly&&i==S.userAct)?0.45f:0)+((A[i].act==A_DIVE&&A[i].actT>0)?0.9f:0); if(dist(i,c)<r&&nc<8) cand[nc++]=i; }
  for(int k=0;k<nc;k++){ int d=cand[k]; Act *da=&A[d]; if(da->cd>0) continue; da->cd=0.3f;
    float p=0.72f+(da->tac-ca->bt)*0.004f+0.12f*(nc-1); if(S.userDef&&!S.focusOnly&&d==S.userAct) p+=0.10f; if(S.type==PT_RUN||S.type==PT_PASS){ float prog=S.dir*(g_P[c].x-S.los); p+=clampi((prog-6.f)*0.008f,0,0.12f); } float s=spd(c); p-=clampi((s-5.f)*0.015f,0,0.07f);
    if(ca->evadeT>0) p-=ca->evade; if(ca->hasRead==2&&ca->actT>0&&k==0) p-=0.30f; if(A[d].act==A_DIVE&&A[d].actT>0) p-=0.08f;
    if(c==S.qb&&S.type==PT_PASS&&!S.qbCrossed) p=0.85f+(da->tac-70)*0.003f;
    if(R()<p){ float fp=clampi(0.05f+(da->str-ca->bt)*0.0005f,0.015f,0.1f); if(c==S.qb&&!S.qbCrossed) fp=0.12f; if(R()<fp) fumble(c,d); else tackled(c,d); return; }
    else { da->stun=0.55f; g_P[d].vx*=0.3f; g_P[d].vz*=0.3f; if(R()<0.4f) say("BROKEN TACKLE"); }
  }
}
static void update_user_def(const Pad *pd,float dt){
  if(!S.userDef||S.userAct<0||S.focusOnly) return; if(S.switchLock>0) S.switchLock-=dt;
  float fx,fz; if(S.b.st==B_PASS){ fx=S.b.tx; fz=S.b.tz; } else if(S.carrier>=0){ fx=g_P[S.carrier].x; fz=g_P[S.carrier].z; } else { fx=g_P[S.qb>=0?S.qb:0].x; fz=g_P[S.qb>=0?S.qb:0].z; }
  int order[11],n=0; for(int i=11;i<22;i++){ if(S.ballTeam==S.def&&0) continue; order[n++]=i; }
  for(int a=0;a<n;a++) for(int b=a+1;b<n;b++){ float da=sq(g_P[order[a]].x-fx)+sq(g_P[order[a]].z-fz), db=sq(g_P[order[b]].x-fx)+sq(g_P[order[b]].z-fz); if(db<da){int t=order[a];order[a]=order[b];order[b]=t;} }
  if(S.ballTeam!=S.def&&S.type!=PT_KICKOFF&&S.type!=PT_PUNT&&S.type!=PT_ONSIDE){
    if(pd->pressed&PSP_CTRL_SQUARE){ int cur=-1; for(int k=0;k<n;k++) if(order[k]==S.userAct) cur=k; S.userAct=order[(cur==0&&n>1)?1:0]; S.switchLock=0.9f; }
    else if(S.switchLock<=0&&S.snapped&&S.t>0.4f){ if(g_P[order[0]].role!=R_DL||dist(order[0],S.carrier>=0?S.carrier:S.qb)<4) S.userAct=order[0]; }
  }
}
static void ball_and_carrier(const Pad *pd,float dt);
static void scrimmage_logic(const Pad *pd,float dt){
  if(S.focusOnly&&S.type==PT_PASS&&S.userOff&&S.userAct!=S.qb&&S.snapped&&(pd->pressed&PSP_CTRL_CROSS)&&!S.passThrown) S.callBall=1;
  int d=S.dir; Player *q=&g_P[S.qb]; Act *qa=&A[S.qb];
  /* run: handoff */
  if(S.type==PT_RUN&&S.runKind!=3&&!S.handed){ float ht=S.handT+(S.runKind==2?0.7f:0.f);
    if(S.t>=ht){ int r=S.target; if(r>=0&&(dist(r,S.qb)<2.0f||S.t>ht+0.8f)){ give_ball(r); S.ballTeam=S.off; S.handed=1; S.turned=0; A[S.qb].job=J_IDLE; if(S.userOff&&!S.focusOnly) S.userAct=r; } } }
  if(S.type==PT_RUN&&!S.handed&&S.carrier==S.qb){ /* QB waits for handoff / fakes */ if(S.runKind!=3){ float tx=S.los-d*(S.runKind==2?5.5f:((S.los-q->x)*d>3?4.2f:2.0f)); steer_arrive(S.qb,tx,q->z,0.5f,dt); } }
  if(S.type==PT_RUN&&S.runKind==3&&S.carrier==S.qb&&S.userAct!=S.qb) run_ai(S.qb,dt);
  if(S.type==PT_PASS){
    if(S.carrier==S.qb&&!S.passThrown){
      qa->look=1; float back=(S.los-q->x)*d;
      if(!S.qbCrossed) S.qbCrossed=(d*(q->x-S.los)>0.4f);
      if(S.qbCrossed){ qa->look=0; }
      float pr=0; int rusher=-1; for(int k=11;k<22;k++){ if(A[k].job!=J_RUSH||A[k].eng>=0) continue; float dd=dist(S.qb,k); if(dd<3.2f){ pr=3.2f-dd; rusher=k; } }
      int userQB=(S.userOff&&S.userAct==S.qb);
      if(userQB){
        user_move(S.qb,pd,dt,0.8f); qa->look=0;
        const unsigned btn[4]={PSP_CTRL_CROSS,PSP_CTRL_CIRCLE,PSP_CTRL_SQUARE,PSP_CTRL_TRIANGLE};
        if(!S.qbCrossed){ for(int k=0;k<4;k++) if((pd->pressed&btn[k])&&k<S.nelig){ throw_to(S.elig[k],0); break; }
          if((g_qa_fwd&4)&&!S.passThrown&&S.t>=1.4f&&S.nelig>0){ /* QA: emulated human QB: reads after ~1.8s, finds the most open receiver 60% of the time, else a random button */
            int pick=(int)(R()*S.nelig); if(pick>=S.nelig) pick=S.nelig-1; if(R()<0.6f){ float bo=-1; for(int e=0;e<S.nelig;e++){ int r=S.elig[e]; float op=1e9f; for(int k=11;k<22;k++){ float dd=sqrtf(sq(g_P[k].x-g_P[r].x)+sq(g_P[k].z-g_P[r].z)); if(dd<op) op=dd; } if(op>bo){ bo=op; pick=e; } } }
            throw_to(S.elig[pick],0); }
          if(!S.passThrown&&(pd->pressed&PSP_CTRL_LTRIGGER)) throw_to(-1,1); }
        else carrier_actions(S.qb,pd);
      } else if(!S.qbCrossed){
        /* AI QB */
        float tx=S.los-d*(back<3?6.2f:5.6f); if(S.t<0.2f) ; 
        if(rusher>=0&&pr>1.4f){ float away=(q->z>=g_P[rusher].z)?1.f:-1.f; steer(S.qb,q->x,q->z+away*4,0.7f,dt); }
        else steer_arrive(S.qb,tx,q->z,0.6f,dt);
        if(S.t>0.9f){
          int best=-1; float bv=-1e9f,bo=0; int screen=(S.op->rb==RT_SCREEN);
          for(int e=0;e<S.nelig;e++){ int r=S.elig[e]; if(A[r].wp<1&&S.t<1.4f&&!screen) continue; float px=g_P[r].x+g_P[r].vx*0.5f,pz=g_P[r].z+g_P[r].vz*0.5f; float op=1e9f;
            for(int k=11;k<22;k++){ float dd=sqrtf(sq(g_P[k].x-px)+sq(g_P[k].z-pz)); if(dd<op) op=dd; }
            float depth=d*(g_P[r].x-S.los); float v=op-depth*0.02f-(fabsf(g_P[r].z)>24?3:0); if(S.focusOnly&&S.callBall&&r==S.userAct) v+=7.f; if(v>bv){bv=v;best=r;bo=op;} }
          float thr=2.2f+(100-qa->awr)*0.012f;
          if(screen&&S.t>1.3f){ for(int e=0;e<S.nelig;e++) if(A[S.elig[e]].sit&&g_P[S.elig[e]].role!=R_WR) best=S.elig[e]; throw_to(best,0); }
          else if(best>=0&&bo>thr&&S.t>=S.readT) throw_to(best,0);
          else if(S.t>=S.readT+1.7f){ if(best>=0&&bo>1.1f) throw_to(best,0); else throw_to(-1,1); }
          else if(pr>2.0f&&S.t>1.2f){ if(best>=0&&bo>1.3f) throw_to(best,0); else throw_to(-1,1); }
        }
      } else { run_ai(S.qb,dt); }
    }
  }
  ball_and_carrier(pd,dt);
}
static void ball_and_carrier(const Pad *pd,float dt){
  int d=S.dir; (void)d;
  tackle_check();
  /* ball flight & loose */
  if(S.b.st==B_PASS){ S.b.t+=dt; float u=S.b.t/S.b.T; if(u>1)u=1; S.b.x=S.b.fx+(S.b.tx-S.b.fx)*u; S.b.z=S.b.fz+(S.b.tz-S.b.fz)*u; S.b.y=S.b.fy+(S.b.ty-S.b.fy)*u+S.b.H*4*u*(1-u); if(S.b.t>=S.b.T&&!S.resolved) resolve_catch(); }
  else if(S.b.st==B_LOOSE){ S.b.t+=dt; S.b.x+=S.b.vx*dt; S.b.z+=S.b.vz*dt; S.b.vy-=18*dt; S.b.y+=S.b.vy*dt; if(S.b.y<0.15f){ S.b.y=0.15f; S.b.vy=-S.b.vy*0.55f; S.b.vx*=0.8f; S.b.vz*=0.8f; }
    int best=-1; float bd=0.95f; for(int i=0;i<22;i++){ if(A[i].stun>0) continue; float dd=sqrtf(sq(g_P[i].x-S.b.x)+sq(g_P[i].z-S.b.z)); if(S.b.y<2.2f&&dd<bd){bd=dd;best=i;} }
    if(best<0&&S.b.t>4){ float b2=1e9f; for(int i=0;i<22;i++){ float dd=sqrtf(sq(g_P[i].x-S.b.x)+sq(g_P[i].z-S.b.z)); if(dd<b2){b2=dd;best=i;} } }
    if(best>=0&&!S.resolved) pick_loose(best);
    else if(fabsf(S.b.z)>26.67f&&!S.resolved){ S.ballTeam=teamOf(S.fumbleBy); S.turned=(S.ballTeam!=S.off); S.out=(Outcome){0}; S.out.kind=PO_SCRIM; S.out.spotX=S.b.x; S.out.oob=1; S.out.turnover=S.turned; S.resolved=1; S.dead=1; }
  }
  /* carrier checks: TD / out of bounds */
  if(S.carrier>=0&&S.b.st==B_HELD&&!S.resolved){ Player *c=&g_P[S.carrier];
    if(ballTeamDir()*c->x>=50.f){ score_td(S.ballTeam); }
    else if(fabsf(c->z)>26.67f){ S.out=(Outcome){0}; S.out.kind=PO_SCRIM; S.out.spotX=c->x; S.out.oob=1; S.out.turnover=S.turned; S.out.is_pass=(S.type==PT_PASS&&S.carrier!=S.qb); S.resolved=1; S.dead=1; }
    /* user controls carrier */
    if(S.userOff&&S.ballTeam==S.off&&S.userAct==S.carrier&&S.carrier!=S.qb){ user_move(S.carrier,pd,dt,(pd->held&PSP_CTRL_RTRIGGER)?1.0f:0.9f); carrier_actions(S.carrier,pd); }
    else if(S.userDef&&S.ballTeam==S.def&&S.userAct==S.carrier){ user_move(S.carrier,pd,dt,(pd->held&PSP_CTRL_RTRIGGER)?1.0f:0.9f); carrier_actions(S.carrier,pd); }
  }
  if(S.t>16.f&&!S.resolved){ if(S.carrier>=0) tackled(S.carrier,-1); else { S.out=(Outcome){0}; S.out.kind=PO_INCOMPLETE; S.out.spotX=S.los; S.resolved=1; S.dead=1; } }
}

static void kick_cover(int i,float dt){
  Act *a=&A[i]; Player *p=&g_P[i];
  if(a->eng>=0){ brake(i,dt*0.6f); return; }   /* held by a return blocker */
  if(S.carrier>=0&&teamOf(S.carrier)!=teamOf(i)){ float tx,tz; intercept(i,S.carrier,&tx,&tz); steer(i,tx,tz,1.0f,dt); return; }
  if(S.type==PT_KICKOFF||S.type==PT_ONSIDE){ if(S.t<1.0f){ brake(i,dt); return; } float tz=p->z*0.9f; float tx=(S.b.st==B_KICK||S.b.st==B_LOOSE)?S.b.tx:p->x+S.dir*30; steer(i,tx,tz,0.62f,dt); }
  else steer(i,S.b.tx,p->z*0.8f,0.85f,dt);
}
static void kick_logic(const Pad *pd,float dt){
  int d=S.dir; int T=S.type;
  if(T==PT_KNEEL||T==PT_SPIKE){
    S.carrier=S.qb; S.b.st=B_HELD; A[S.qb].look=0;
    if(T==PT_KNEEL&&S.t>0.3f){ A[S.qb].act=A_FALL; A[S.qb].actT=1; }
    if(T==PT_SPIKE&&S.t>0.4f&&S.t<0.5f){ player_set_clip(&g_P[S.qb],A_THROW); A[S.qb].act=A_THROW; A[S.qb].actT=0.6f; }
    if(!S.resolved&&S.t>(T==PT_KNEEL?1.0f:0.9f)){ S.out=(Outcome){0}; if(T==PT_KNEEL){ S.out.kind=PO_SCRIM; S.out.spotX=S.los-d*1.0f; snprintf(S.out.desc,sizeof S.out.desc,"KNEEL DOWN"); } else { S.out.kind=PO_INCOMPLETE; S.out.spotX=S.los; snprintf(S.out.desc,sizeof S.out.desc,"CLOCK SPIKED"); } S.resolved=1; S.dead=1; }
    return; }
  int k=S.kicker; kick_human_update(pd);
  if(g_qa_fwd&8&&S.userDef&&S.type==PT_PUNT&&S.t<0.05f&&S.userAct==S.ret){ float bd=-1.f; int b=-1; for(int i=11;i<22;i++){ if(A[i].job!=J_RUSH||i==S.ret) continue; float dd=fabsf(g_P[i].z); if(dd<12.f&&dd>bd){bd=dd;b=i;} } if(b>=0) S.userAct=b; }
  if(S.userDef&&!S.kickT&&S.type==PT_PUNT&&S.snapped&&(pd->pressed&PSP_CTRL_SQUARE)){ if(S.userAct==S.ret){ float bd=-1.f; int b=-1; for(int i=11;i<22;i++){ if(A[i].job!=J_RUSH||i==S.ret) continue; float dd=fabsf(g_P[i].z); if(dd<12.f&&dd>bd){bd=dd;b=i;} } if(b>=0) S.userAct=b; } else S.userAct=S.ret; }
  if(!S.kickT){
    if(T==PT_PUNT){ if(S.t>=0.35f){ S.carrier=k; S.b.st=B_HELD; } if(S.t>=kick_gate(1.9f)) launch_kick(); }
    else if(T==PT_FG||T==PT_XP){ int h=S.qb; if(S.t>=0.3f){ S.carrier=h; S.b.st=B_HELD; } if(S.t>=kick_gate(1.15f)-0.25f&&S.carrier>=0) player_set_clip(&g_P[k],A_KICK); if(S.t>=kick_gate(1.15f)){ S.b.x=g_P[h].x; S.b.z=g_P[h].z; launch_kick(); } }
    else { /* kickoff / onside: kicker runs up */
      float bx=S.b.x-d*0.0f; if(S.t>=0.3f&&S.t<kick_gate(1.3f)) steer(k,bx,g_P[k].z,0.55f,dt); else brake(k,dt);
      if(S.t>=kick_gate(1.3f)){ S.b.x=g_P[k].x+d*0.5f; S.b.z=g_P[k].z; launch_kick(); } }
    if(S.kickT){ for(int i=0;i<22;i++){ if(teamOf(i)==S.off&&A[i].job!=J_KICKER&&T!=PT_FG&&T!=PT_XP){ A[i].job=J_COVERKICK; if(A[i].eng>=0) disengage(i); } if(teamOf(i)==S.def&&A[i].job!=J_RETURN){ if(T==PT_PUNT||T==PT_KICKOFF||T==PT_ONSIDE) { if(A[i].eng>=0) disengage(i); A[i].job=J_BLOCKRET; } } } if(S.kicker>=0) A[S.kicker].job=(T==PT_FG||T==PT_XP)?J_IDLE:J_COVERKICK; S.carrier=-1; }
    return; }
  /* ball in flight after launch */
  if(S.b.st==B_KICK||S.b.st==B_FG){
    S.b.t+=dt; float u=S.b.t/S.b.T; if(u>1)u=1; S.b.x=S.b.fx+(S.b.tx-S.b.fx)*u; S.b.z=S.b.fz+(S.b.tz-S.b.fz)*u; S.b.y=S.b.fy+(S.b.ty-S.b.fy)*u+S.b.H*4*u*(1-u);
    if(S.userAct==S.ret&&S.ret>=0&&(pd->pressed&PSP_CTRL_TRIANGLE)) S.fairCatch=1;
    if(S.b.t>=S.b.T&&!S.resolved){
      if(S.b.st==B_FG){ int xp=(T==PT_XP); S.out=(Outcome){0}; S.out.kind=S.kickGood?(xp?PO_XP_GOOD:PO_FG_GOOD):(xp?PO_XP_MISS:PO_FG_MISS); S.out.spotX=S.los; S.resolved=1; S.dead=1; S.b.st=B_DEAD; snprintf(S.out.desc,sizeof S.out.desc,"%s",S.kickGood?"GOOD":"NO GOOD"); say(S.kickGood?"KICK IS GOOD!":"NO GOOD"); return; }
      float lx=S.b.tx,lz=S.b.tz; S.b.x=lx; S.b.z=lz; S.b.y=0.3f; int ez=(d*lx>=50.f); int rt=S.def;
      if(T==PT_ONSIDE){ S.b.st=B_LOOSE; S.b.vx=d*2.0f; S.b.vz=Rr(-1,1); S.b.vy=3; S.b.t=0; S.fumbleBy=k; return; }
      if(fabsf(lz)>26.67f){ S.out=(Outcome){0}; S.out.kind=(T==PT_PUNT)?PO_PUNT:PO_KICKOFF; S.out.spotX=(T==PT_PUNT)?lx:yl_to_x(40,rt); S.out.oob=1; S.out.turnover=1; snprintf(S.out.desc,sizeof S.out.desc,"OUT OF BOUNDS"); S.resolved=1; S.dead=1; S.b.st=B_DEAD; return; }
      int rr=S.ret; float rd=dist(rr,rr); (void)rd; float dd=sqrtf(sq(g_P[rr].x-lx)+sq(g_P[rr].z-lz));
      int userRet=(S.userDef&&S.userAct==rr);
      if(ez){ int kneel=userRet?S.fairCatch:(T==PT_PUNT?1:(d*lx>=53.f||R()<0.6f)); if(dd>=3.0f) kneel=1;
        if(kneel){ S.out=(Outcome){0}; S.out.kind=(T==PT_PUNT)?PO_PUNT:PO_KICKOFF; S.out.spotX=yl_to_x(T==PT_PUNT?20:25,rt); S.out.touchback=1; S.out.turnover=1; snprintf(S.out.desc,sizeof S.out.desc,"TOUCHBACK"); S.resolved=1; S.dead=1; S.b.st=B_DEAD; say("TOUCHBACK"); return; } }
      if(dd<3.0f){
        int fair=0; if(T==PT_PUNT){ if(userRet) fair=S.fairCatch; else { for(int i=0;i<11;i++){ float cd=sqrtf(sq(g_P[i].x-g_P[rr].x)+sq(g_P[i].z-g_P[rr].z)); if(cd<5.2f) fair=1; } } }
        if(fair){ S.out=(Outcome){0}; S.out.kind=PO_PUNT; S.out.spotX=g_P[rr].x; S.out.turnover=1; snprintf(S.out.desc,sizeof S.out.desc,"FAIR CATCH"); S.resolved=1; S.dead=1; S.b.st=B_DEAD; say("FAIR CATCH"); return; }
        printf("[KR] t%d catch %.1f lx %.1f\n",T,d*g_P[rr].x,d*lx); give_ball(rr); S.turned=1; S.b.st=B_HELD; A[rr].act=A_CATCH; A[rr].actT=0.25f; return; }
      S.b.st=B_LOOSE; S.b.vx=d*4; S.b.vz=Rr(-1,1); S.b.vy=3; S.b.t=0; S.fumbleBy=k; return;
    }
    return; }
  ball_and_carrier(pd,dt);
}

int play_update(const Pad *pd,float dt){
  if(S.statusT>0) S.statusT-=dt;
  for(int i=0;i<22;i++){ if(A[i].cd>0) A[i].cd-=dt; if(A[i].stun>0) A[i].stun-=dt; }
  if(!S.snapped){ for(int i=0;i<22;i++){ anim_select(i,dt); player_update(&g_P[i],dt); } return 0; }
  if(S.dead){ S.deadT+=dt; for(int i=0;i<22;i++){ brake(i,dt); anim_select(i,dt); player_update(&g_P[i],dt); } return 1; }
  S.t+=dt; S.liveT+=dt;
  int kicking=(S.type==PT_PUNT||S.type==PT_FG||S.type==PT_XP||S.type==PT_KICKOFF||S.type==PT_ONSIDE||S.type==PT_KNEEL||S.type==PT_SPIKE);
  if(S.userDef) update_user_def(pd,dt);
  /* defensive user dive / hit */
  if(S.userDef&&S.userAct>=0&&S.carrier!=S.userAct&&S.ballTeam!=S.def){ Act *ua=&A[S.userAct]; if(ua->actT<=0&&(pd->pressed&PSP_CTRL_CROSS)&&S.userAct>=0){ ua->act=A_DIVE; ua->actT=0.7f; float hx=sinf(g_P[S.userAct].face),hz=cosf(g_P[S.userAct].face); g_P[S.userAct].vx=hx*8; g_P[S.userAct].vz=hz*8; } }
  if(!kicking) scrimmage_logic(pd,dt); else kick_logic(pd,dt);
  /* actors */
  for(int i=0;i<22;i++){
    Act *a=&A[i]; if(S.dead) break;
    if(a->stun>0){ brake(i,dt); continue; }
    int mine=(i==S.userAct)&&((S.userOff&&teamOf(i)==S.off)||(S.userDef&&teamOf(i)==S.def));
    int isCarrier=(S.carrier==i&&S.b.st==B_HELD);
    if(mine&&S.focusOnly&&teamOf(i)==S.off&&!isCarrier&&S.type!=PT_PASS) mine=0;
    if(a->actT>0&&(a->act==A_DIVE||a->act==A_THROW||a->act==A_KICK||a->act==A_CATCH)){ if(a->act==A_DIVE){ brake(i,dt*0.5f); } else brake(i,dt); continue; }
    if(isCarrier){
      int pocketQB=(i==S.qb&&S.type==PT_PASS&&!S.qbCrossed&&!S.passThrown);
      int holder=(S.type==PT_PUNT||S.type==PT_FG||S.type==PT_XP||S.type==PT_KNEEL||S.type==PT_SPIKE)&&!S.kickT;
      int sneakWait=(i==S.qb&&S.type==PT_RUN&&!S.handed&&S.runKind!=3);
      if(pocketQB||holder||sneakWait) { if(holder) brake(i,dt); continue; }
      if(mine) continue;                                  /* user moves carrier in ball_and_carrier */
      if(i==S.qb&&S.userOff) { run_ai(i,dt); continue; }
      run_ai(i,dt); continue; }
    if(mine){
      if(teamOf(i)==S.off){ if(S.b.st==B_PASS&&S.target==i) user_move(i,pd,dt,1.0f); else if(!isCarrier&&i!=S.qb) { user_move(i,pd,dt,1.0f); } else if(i==S.qb&&S.passThrown) brake(i,dt); continue; }
      else { if(!(S.type==PT_KICKOFF||S.type==PT_PUNT||S.type==PT_ONSIDE)||S.b.st!=B_KICK||1){ int stickIdle=(pd->lx<20&&pd->lx>-20&&pd->ly<20&&pd->ly>-20)&&!g_qa_fwd; if(a->job==J_RETURN&&S.b.st==B_KICK&&stickIdle){ /* returner with a neutral stick drifts under the ball (assist); any stick input takes over */ steer_arrive(i,S.b.tx,S.b.tz,0.85f,dt); } else user_move(i,pd,dt,(pd->held&PSP_CTRL_RTRIGGER)?1.0f:0.85f); a->look=0; } continue; } }
    if(a->job==J_RETURN){ if(S.carrier==i) { run_ai(i,dt); } else if(S.kickT&&(S.b.st==B_KICK||S.b.st==B_LOOSE)) steer_arrive(i,S.b.tx,S.b.tz,1.0f,dt); else brake(i,dt); continue; }
    if(a->job==J_COVERKICK){ kick_cover(i,dt); continue; }
    if(a->job==J_KICKER){ if(S.type==PT_KICKOFF||S.type==PT_ONSIDE) {} else brake(i,dt); continue; }
    if(a->job==J_HOLDER){ brake(i,dt); continue; }
    if(teamOf(i)==S.off&&!(S.turned&&0)){ if(a->job==J_BLOCKRET&&0){} offense_ai(i,dt); }
    else defender_ai(i,dt);
    if(teamOf(i)!=S.ballTeam&&teamOf(i)==S.off&&S.turned){ /* offense after turnover: pursue ball carrier */ if(S.carrier>=0&&a->job!=J_PBLOCK){ Player *c=&g_P[S.carrier]; steer(i,c->x,c->z,1.0f,dt);} }
    if(S.turned&&teamOf(i)==S.ballTeam&&S.carrier!=i&&S.carrier>=0){ /* defenders of the new offense: block */ }
  }
  /* engaged defenders stay put (handled by blockers); clamp field */
  for(int i=0;i<22;i++){ Player *p=&g_P[i]; if(p->x>64) p->x=64; if(p->x<-64) p->x=-64; if(p->z>40) p->z=40; if(p->z<-40) p->z=-40; }
  separation();
  /* integrate + animation */
  for(int i=0;i<22;i++){ anim_select(i,dt); player_update(&g_P[i],dt); }
  return S.dead;
}

/* ---------- drawing ---------- */
static void draw_ball_at(float x,float y,float z,float yaw,float pitch,const M4 *attach){
  M4 b; if(attach) b=*attach; else { b=m4_id(); b=m4_joint(&b,x,y,z,0,yaw,0); b=m4_joint(&b,0,0,0,-pitch,0,0); }
  g3_box(&b,0,0,0.12f,0.17f,0.17f,0.34f,RGBA(120,62,28,255)); g3_box(&b,0,0,0.30f,0.12f,0.12f,0.12f,RGBA(110,56,24,255)); g3_box(&b,0,0,-0.06f,0.12f,0.12f,0.12f,RGBA(110,56,24,255)); g3_box(&b,0,0.09f,0.12f,0.03f,0.02f,0.2f,RGBA(240,240,240,255));
}
void play_draw(const Game *g){
  const Kit *ko=&g_team[S.off].kit,*kd=&g_team[S.def].kit;
  /* markers: LOS (blue) + first-down line (yellow) */
  if(g){ float los=S.los; float fd=g->fdx; g3_depth(1,0);
    G3V v[4]; uint32_t cb=RGBA(60,120,255,200), cy=RGBA(255,220,0,220);
    v[0]=(G3V){cb,los-0.12f,0.05f,-26.67f}; v[1]=(G3V){cb,los+0.12f,0.05f,-26.67f}; v[2]=(G3V){cb,los-0.12f,0.05f,26.67f}; v[3]=(G3V){cb,los+0.12f,0.05f,26.67f}; g3_prim(GU_TRIANGLE_STRIP,v,4);
    if(S.type==PT_RUN||S.type==PT_PASS){ v[0]=(G3V){cy,fd-0.14f,0.06f,-26.67f}; v[1]=(G3V){cy,fd+0.14f,0.06f,-26.67f}; v[2]=(G3V){cy,fd-0.14f,0.06f,26.67f}; v[3]=(G3V){cy,fd+0.14f,0.06f,26.67f}; g3_prim(GU_TRIANGLE_STRIP,v,4); }
    /* controlled player ring + pass target marker */
    if(S.userAct>=0){ G3V r[18]; int n=0; Player *p=&g_P[S.userAct]; uint32_t c=RGBA(255,230,40,230); r[n++]=(G3V){RGBA(255,230,40,0),p->x,0.07f,p->z}; for(int i=0;i<=16;i++){ float a=i*6.2832f/16; r[n++]=(G3V){c,p->x+cosf(a)*0.95f,0.07f,p->z+sinf(a)*0.95f}; }
      g3_prim(GU_TRIANGLE_FAN,r,n); }
    if(S.b.st==B_PASS){ G3V r[10]; int n=0; r[n++]=(G3V){RGBA(255,255,255,170),S.b.tx,0.08f,S.b.tz}; for(int i=0;i<=8;i++){ float a=i*6.2832f/8; r[n++]=(G3V){RGBA(255,255,255,0),S.b.tx+cosf(a)*0.9f,0.08f,S.b.tz+sinf(a)*0.9f}; } g3_prim(GU_TRIANGLE_FAN,r,n); }
    g3_depth(1,1); }
  for(int i=0;i<22;i++) player_draw_shadow(&g_P[i],0.45f);
  for(int i=0;i<22;i++) player_draw(&g_P[i],i<11?ko:kd);
  if(S.b.st==B_HELD&&S.carrier>=0) draw_ball_at(0,0,0,0,0,&g_P[S.carrier].handR);
  else if(S.b.st==B_DEAD){ if(S.resolved&&(S.out.kind==PO_FG_GOOD||S.out.kind==PO_FG_MISS||S.out.kind==PO_XP_GOOD||S.out.kind==PO_XP_MISS)) draw_ball_at(S.b.tx,S.b.ty,S.b.tz,0,0,NULL); else draw_ball_at(S.b.x,0.2f,S.b.z,1.5708f*S.dir,1.5708f*0,NULL); }
  else { float yaw=atan2f(S.b.tx-S.b.fx,S.b.tz-S.b.fz); if(S.b.st==B_LOOSE) yaw=S.b.t*7; draw_ball_at(S.b.x,S.b.y,S.b.z,yaw,0.6f,NULL); }
}
void play_focus(float *x,float *z,float *lead){
  *lead=0; if(S.carrier>=0&&S.b.st==B_HELD&&S.snapped){ *x=g_P[S.carrier].x; *z=g_P[S.carrier].z; *lead=g_P[S.carrier].vx*0.5f; return; }
  if(S.snapped&&(S.b.st==B_PASS||S.b.st==B_KICK||S.b.st==B_FG||S.b.st==B_LOOSE)){ *x=S.b.x; *z=S.b.z; return; }
  *x=S.los; *z=0;
}

/* ---- route / assignment overlay (pre-snap preview from the selected play; live view while the pass is still unthrown) ---- */
int play_route_lines(const OPlay *op,PlayLine *out,int maxn){
  int n=0; int d=S.dir; float los=S.los;
  if(!op||op->type==PT_PUNT||op->type==PT_FG||op->type==PT_XP||op->type==PT_KNEEL||op->type==PT_SPIKE||op->type==PT_KICKOFF||op->type==PT_ONSIDE) return 0;
  if(S.snapped){
    if(op->type!=PT_PASS||S.passThrown||S.b.st==B_PASS) return 0;
    int btn=0; for(int i=0;i<11&&n<maxn;i++){ if(A[i].job!=J_ROUTE) continue; PlayLine *L=&out[n++]; L->kind=0; L->btn=btn<4?btn:4; btn++; L->n=0; L->x[L->n]=g_P[i].x; L->z[L->n++]=g_P[i].z; for(int w=A[i].wp;w<A[i].nw&&L->n<6;w++){ L->x[L->n]=A[i].wx[w]; L->z[L->n++]=A[i].wz[w]; } if(L->n<2) n--; }
    return n; }
  int wrn=0, btn=0, rbSeen=0;
  for(int i=0;i<11&&n<maxn;i++){ Role r=g_P[i].role; if(r==R_OL||i==S.qb||r==R_QB) continue; int rid;
    if(r==R_WR) rid=op->wr[wrn++%3]; else if(r==R_TE) rid=op->te; else rid=op->rb;
    if(op->type==PT_RUN&&op->runKind==3) rid=RT_BLOCK; if(op->type==PT_RUN&&r==R_WR) rid=RT_BLOCK;
    PlayLine *L=&out[n]; L->n=0;
    if(op->type==PT_RUN&&(r==R_RB)&&!rbSeen){ rbSeen=1; float side=g_P[i].z>=0?1.f:-1.f; float hz=(op->runKind==1)?side*9.5f:0.f; L->kind=2; L->btn=5; L->x[0]=g_P[i].x; L->z[0]=g_P[i].z; L->x[1]=los+d*1.5f; L->z[1]=hz*0.5f+g_P[i].z*0.3f; L->x[2]=los+d*9.f; L->z[2]=hz; L->n=3; n++; continue; }
    if(rid==RT_BLOCK){ L->kind=1; L->btn=6; L->x[0]=g_P[i].x; L->z[0]=g_P[i].z; L->x[1]=g_P[i].x+d*2.2f; L->z[1]=g_P[i].z; L->n=2; if(op->type==PT_RUN||r==R_TE||r==R_RB||r==R_FB) n++; continue; }
    float z0=g_P[i].z, sgn=(z0>=0?1.f:-1.f); if(fabsf(z0)<1.0f) sgn=1;
    L->kind=0; L->btn=btn<4?btn:4; btn++; L->x[0]=g_P[i].x; L->z[0]=z0; L->n=1;
    for(int k=0;k<RTN[rid]&&k<4;k++){ L->x[L->n]=los+d*RT[rid][k][0]; L->z[L->n++]=z0+sgn*RT[rid][k][1]; }
    if(L->n>=2) n++; else btn--;
  }
  if(op->type==PT_RUN){ for(int o=0;o<11&&n<maxn;o++){ if(g_P[o].role!=R_OL) continue; PlayLine *L=&out[n++]; L->kind=1; L->btn=6; L->x[0]=g_P[o].x; L->z[0]=g_P[o].z; L->x[1]=g_P[o].x+d*1.8f; L->z[1]=g_P[o].z; L->n=2; } }
  return n;
}
