/* Road to Glory: create one player, play as ONLY that player (AI coaches call plays), high school -> offers -> 4 college seasons -> draft. */
#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <pspiofilemgr.h>
#include "../core/cfd.h"
#include "../data/teams.h"
#include "../data/custom.h"
#include "../game/fb.h"
#include "rtg.h"

void teamselect_open(int st,int first,int current); int teamselect_update(const Pad*,int*); void teamselect_draw(void); void emblem_draw(float,float,float,const Univ*);
void gamescene_rtg(int home,int away,int host,int qi,int diff,int role,int nth,int autop); void gamescene_rtg_end(void);
int gamescene_rtg_result(int *a,int *b,RtgGame *out); int gamescene_update(const Pad*); void gamescene_draw(void);

typedef struct { int stage,w,l,ovr,grade,school; RtgGame st; } RHist;
typedef struct {
  uint32_t magic,ver; char name[14]; int role,nth,num,hgt,wgt,skin,ovr,pot,xp;
  int stage,school,week,w,l,gradeSum,gradeN; RtgGame season,career;
  int offers[5],noffers; RHist hist[6]; int nh; int draftRound,done; uint32_t rng; int qlen_i,diff,autop;
  int opp[10]; int home[10]; int hsSeed[10]; int lastGrade,lastWin,lastXP;
} Rtg;
static Rtg R;
static const int POSROLE[8]={R_QB,R_RB,R_WR,R_TE,R_DL,R_LB,R_CB,R_S};
static const int POSNTH[8]={1,1,3,1,4,3,3,2};
static const int QL[]={1,2,3,5,7,10};
static const char *HSN[]={"Lincoln High","Central High","Westfield High","Jefferson High","Riverside High","Oak Ridge High","Franklin High","Lakeview High","Hillcrest High","Northgate High"};
static const char *HSM[]={"Eagles","Tigers","Bulldogs","Panthers","Rams","Wildcats","Hawks","Knights","Cougars","Falcons"};
static float urand(void){ R.rng^=R.rng<<13; R.rng^=R.rng>>17; R.rng^=R.rng<<5; return (R.rng&0xffffff)/16777216.f; }
static int ri(int lo,int hi){ return lo+(int)(urand()*(hi-lo+1)); }
static float gauss(void){ return (urand()+urand()+urand()-1.5f)*2.f; }
#define RTGFILE "ms0:/PSP/SAVEDATA/CFDRTG/RTG.DAT"
static int has_save(void){ FILE *f=fopen(RTGFILE,"rb"); if(!f) return 0; uint32_t h[2]={0}; int ok=fread(h,sizeof h,1,f)==1&&h[0]==0x43464752&&h[1]==1; fclose(f); return ok; }
static int rsave(void){ sceIoMkdir("ms0:/PSP",0777); sceIoMkdir("ms0:/PSP/SAVEDATA",0777); sceIoMkdir("ms0:/PSP/SAVEDATA/CFDRTG",0777); FILE *f=fopen(RTGFILE,"wb"); if(!f) return 0; int ok=fwrite(&R,sizeof R,1,f)==1; fclose(f); printf("[RTG] saved (%s stage %d week %d)\n",R.name,R.stage,R.week); return ok; }
static int rload(void){ FILE *f=fopen(RTGFILE,"rb"); if(!f) return 0; static Rtg t; int ok=fread(&t,sizeof t,1,f)==1&&t.magic==0x43464752&&t.ver==1; fclose(f); if(ok) R=t; return ok; }

enum { RS_START,RS_CREATE,RS_HUB,RS_TRAIN,RS_STATS,RS_OFFERS,RS_HIST,RS_PLAY,RS_RESULT,RS_END };
static int rs,sel,top,hasSave,pickSchool; static char msg[72]; static int msgT; static char res[3][96];
static int c_init,c_sur,c_pos,c_nth,c_num,c_hgt,c_wgt,c_skin;
static int rep(const Pad *p,uint32_t m){ static int hold[16]; int b=0; while(!((m>>b)&1)) b++; int id=b&15; if(p->pressed&m){ hold[id]=0; return 1; } if(p->held&m){ hold[id]++; return hold[id]>14&&(hold[id]%3)==0; } return 0; }
static void say(const char *s){ snprintf(msg,sizeof msg,"%s",s); msgT=100; }
static const char *STG[6]={"HIGH SCHOOL SENIOR","COLLEGE FRESHMAN","COLLEGE SOPHOMORE","COLLEGE JUNIOR","COLLEGE SENIOR","CAREER COMPLETE"};
static int games_in(int stage){ return stage==0?6:8; }
static const char *posname(int r){ return role_name[r]; }

void rtg_open(void){ rs=RS_START; sel=0; hasSave=has_save(); msg[0]=0; }
static void new_career(void){
  memset(&R,0,sizeof R); R.magic=0x43464752; R.ver=1; R.rng=0x1234567u^(uint32_t)(g_frame*2654435761u); if(!R.rng) R.rng=77; R.qlen_i=2; R.diff=1;
  snprintf(R.name,14,"%c. %.10s",'A'+c_init,sur_name(c_sur)); R.role=POSROLE[c_pos]; R.nth=c_nth; R.num=c_num; R.hgt=c_hgt; R.wgt=c_wgt; R.skin=c_skin;
  R.ovr=56+ri(0,6); R.pot=78+ri(0,14); R.stage=0; R.week=0; printf("[RTG] new career: %s %s #%d ovr %d pot %d\n",R.name,posname(R.role),R.num,R.ovr,R.pot);
}
/* ---- schedule / opponents ---- */
static void new_season(void){
  R.week=0; R.w=R.l=0; R.gradeSum=R.gradeN=0; memset(&R.season,0,sizeof R.season);
  for(int i=0;i<games_in(R.stage);i++){ R.home[i]=ri(0,1); R.hsSeed[i]=ri(0,9); R.opp[i]=ri(0,g_nuniv-1); if(R.stage>0&&R.opp[i]==R.school) R.opp[i]=(R.opp[i]+1)%g_nuniv; }
}
static void add(RtgGame *a,const RtgGame *b){ int *x=(int*)a; const int *y=(const int*)b; for(unsigned i=0;i<sizeof(RtgGame)/sizeof(int);i++) x[i]+=y[i]; }
/* ---- grading ---- */
static int grade_of(const RtgGame *g,float f){
  float rushY=g->rushY*f,rushTD=g->rushTD*f,rec=g->rec*f,recY=g->recY*f,recTD=g->recTD*f,pY=g->pY*f,pTD=g->pTD*f,pInt=g->pInt*f,tkl=g->tkl*f,sk=g->sack*f,it=g->ints*f; float gr=40;
  switch(R.role){
    case R_QB: gr=40+0.07f*pY+7*pTD-10*pInt+0.05f*rushY+6*rushTD+(g->pAtt?(20.f*((float)g->pCmp/g->pAtt-0.55f)):0); break;
    case R_RB: gr=40+0.12f*rushY+10*rushTD+0.06f*recY+4*rushTD; break;
    case R_WR: case R_TE: gr=40+0.30f*recY+10*recTD+1.5f*rec; break;
    default: gr=40+6*tkl+15*sk+18*it; }
  return gr<20?20:gr>100?100:(int)gr;
}
static float team_ovr_for(int sch){ return sch>=0?(float)g_univ[sch].ovr:52.f; }
static void sim_stats(RtgGame *g,int win){
  memset(g,0,sizeof *g); float k=(R.ovr-60)*0.01f; (void)win;
  switch(R.role){
    case R_QB: g->pAtt=ri(22,34); g->pCmp=(int)(g->pAtt*(0.48f+k*0.9f+urand()*0.12f)); g->pY=(int)(g->pCmp*(9.f+k*10+gauss()*1.5f)); g->pTD=(urand()<0.3f+k*1.2f)?ri(1,3):ri(0,1); g->pInt=(urand()<0.55f-k*1.2f)?ri(1,2):0; g->rushA=ri(2,7); g->rushY=g->rushA*ri(2,5); break;
    case R_RB: g->rushA=ri(12,22); g->rushY=(int)(g->rushA*(3.2f+k*5+gauss()*0.6f)); g->rushTD=(urand()<0.35f+k)?ri(1,2):0; g->rec=ri(0,3); g->recY=g->rec*ri(5,10); break;
    case R_WR: case R_TE: g->rec=ri(2,6)+(R.ovr>75); g->recY=(int)(g->rec*(9.f+k*9+gauss())); g->recTD=(urand()<0.3f+k)?ri(1,2):0; break;
    case R_DL: g->tkl=ri(2,7); g->sack=(urand()<0.35f+k)?ri(1,2):0; break;
    case R_LB: g->tkl=ri(4,10); g->sack=(urand()<0.2f+k*0.6f)?1:0; break;
    default: g->tkl=ri(2,6); g->ints=(urand()<0.15f+k*0.6f)?1:0; }
  if(g->recY<0) g->recY=0; if(g->pY<0) g->pY=0; if(g->rushY<0) g->rushY=0;
}
/* ---- game execution ---- */
static int tmp_added, bkNU; static RPlayer bkSlot; static int bkSlotIdx,bkSlotU; static int slotU;
static void make_hs(int idx,int seed,int ovr){
  Univ *u=&g_univ[idx]; memset(u,0,sizeof *u); snprintf(u->name,28,"%s",HSN[seed%10]); snprintf(u->mascot,20,"%s",HSM[(seed*7+3)%10]); snprintf(u->abbr,8,"%.3s",HSN[seed%10]); u->conf=0;
  static const uint32_t C[10]={RGBA(180,30,40,255),RGBA(30,60,150,255),RGBA(20,120,60,255),RGBA(240,150,20,255),RGBA(90,40,140,255),RGBA(30,30,30,255),RGBA(20,130,170,255),RGBA(160,20,100,255),RGBA(200,170,40,255),RGBA(60,90,60,255)};
  u->c1=C[seed%10]; u->c2=RGBA(235,235,235,255); u->ovr=ovr; u->stad=3; roster_gen(idx);
}
static void setup_user_slot(int u){
  slotU=u; int slot=roster_slot((Role)R.role,R.nth); bkSlotIdx=slot; bkSlotU=u; bkSlot=g_roster[u][slot];
  RPlayer *p=&g_roster[u][slot]; memcpy(p->name,R.name,14); p->num=R.num; p->ovr=R.ovr; p->hgt=R.hgt; p->wgt=R.wgt; p->skin=R.skin; p->custom=1;
}
static void restore_slot(void){ if(slotU>=0) g_roster[bkSlotU][bkSlotIdx]=bkSlot; slotU=-1; }
static int launch(void){
  int w=R.week; bkNU=g_nuniv; tmp_added=0; slotU=-1; int me,opp,host;
  if(R.stage==0){ if(g_nuniv+2>MAX_UNIV) return 0; make_hs(g_nuniv,(R.name[3]+R.nth)%10,50+ri(0,6)); make_hs(g_nuniv+1,R.hsSeed[w],44+ri(0,10)); me=g_nuniv; opp=g_nuniv+1; g_nuniv+=2; tmp_added=1; host=R.home[w]?me:opp; }
  else { me=R.school; opp=R.opp[w]; host=R.home[w]?me:opp; }
  setup_user_slot(me);
  int tmpOvr=g_univ[me].ovr; (void)tmpOvr;
  gamescene_rtg(me,opp,host,R.qlen_i,R.diff,R.role,R.nth,R.autop); return 1;
}
static void finish_game_cleanup(void){ restore_slot(); if(tmp_added){ g_nuniv=bkNU; tmp_added=0; } gamescene_rtg_end(); }
static void apply_result(int win,const RtgGame *g,float f,int us,int them,const char *oppn){
  int gr=grade_of(g,f); R.lastGrade=gr; R.lastWin=win; int xp=(int)(gr*1.1f)+(win?12:0); R.lastXP=xp; R.xp+=xp; R.gradeSum+=gr; R.gradeN++; add(&R.season,g); add(&R.career,g); if(win) R.w++; else R.l++; R.week++;
  snprintf(res[0],96,"%s %d-%d vs %s",win?"WIN":"LOSS",us,them,oppn); snprintf(res[1],96,"GRADE %d   +%d XP",gr,xp);
  switch(R.role){ case R_QB: snprintf(res[2],96,"%d/%d  %d yds  %d TD  %d INT",g->pCmp,g->pAtt,g->pY,g->pTD,g->pInt); break; case R_RB: snprintf(res[2],96,"%d car  %d yds  %d TD  | %d rec %d yds",g->rushA,g->rushY,g->rushTD,g->rec,g->recY); break;
    case R_WR: case R_TE: snprintf(res[2],96,"%d rec  %d yds  %d TD",g->rec,g->recY,g->recTD); break; default: snprintf(res[2],96,"%d tackles  %d sacks  %d INT",g->tkl,g->sack,g->ints); }
  printf("[RTG] game %d: %s | %s | %s | ovr %d | plays=%d\n",R.week,res[0],res[1],res[2],R.ovr,g->plays);
}
static void end_season(void){
  RHist *h=&R.hist[R.nh<6?R.nh:5]; if(R.nh<6) R.nh++; h->stage=R.stage; h->w=R.w; h->l=R.l; h->ovr=R.ovr; h->grade=R.gradeN?R.gradeSum/R.gradeN:0; h->school=R.school; h->st=R.season;
  /* offseason development */
  R.ovr+=(int)((R.pot-R.ovr)*0.12f+0.5f); if(R.ovr>R.pot) R.ovr=R.pot;
  printf("[RTG] season done: stage %d %d-%d avg grade %d ovr now %d\n",R.stage,R.w,R.l,h->grade,R.ovr);
  if(R.stage==0){ /* offers */
    float rating=R.ovr*0.6f+h->grade*0.4f; float pct=1.f-(rating-45.f)/55.f; if(pct<0.04f) pct=0.04f; if(pct>0.9f) pct=0.9f; int order[MAX_UNIV]; for(int i=0;i<g_nuniv;i++) order[i]=i;
    for(int i=0;i<g_nuniv;i++) for(int j=i+1;j<g_nuniv;j++) if(g_univ[order[j]].ovr>g_univ[order[i]].ovr){ int t=order[i]; order[i]=order[j]; order[j]=t; }
    int c=(int)(pct*g_nuniv); R.noffers=0; for(int k=0;k<5;k++){ int idx=c+(k-2)*7+ri(-2,2); if(idx<0) idx=0; if(idx>=g_nuniv) idx=g_nuniv-1; int u=order[idx],dup=0; for(int q=0;q<R.noffers;q++) if(R.offers[q]==u) dup=1; if(!dup) R.offers[R.noffers++]=u; }
    R.stage=-1; }
  else if(R.stage==4){ float score=R.ovr+ (R.gradeN?R.gradeSum/R.gradeN:0)*0.25f + g_univ[R.school].ovr*0.05f; R.draftRound=score>118?1:score>110?2:score>104?3:score>98?4:score>93?5:score>88?6:score>84?7:0; R.done=1; R.stage=5; printf("[RTG] CAREER COMPLETE: draft round %d (score %.0f)\n",R.draftRound,score); }
  else { R.stage++; new_season(); }
  rsave();
}
static void do_sim(void){
  int w=R.week; RtgGame g; float teamO,oppO; const char *on;
  if(R.stage==0){ teamO=52.f+(R.ovr-60)*0.15f; oppO=44.f+ri(0,10); on=HSN[R.hsSeed[w]%10]; } else { teamO=team_ovr_for(R.school); oppO=team_ovr_for(R.opp[w]); on=g_univ[R.opp[w]].name; }
  float p=0.5f+(teamO-oppO)*0.012f+(R.ovr-70)*0.003f; if(p<0.04f) p=0.04f; if(p>0.96f) p=0.96f; int win=urand()<p;
  int us=ri(14,38)+(win?4:-2), them=ri(10,34)+(win?-4:2); if(win&&us<=them) us=them+ri(1,7); if(!win&&them<=us) them=us+ri(1,7);
  sim_stats(&g,win); apply_result(win,&g,1.f,us,them,on);
}
static void after_game(void){ if(R.week>=games_in(R.stage)) end_season(); else rsave(); }

/* ---- UI ---- */
static const uint32_t WHITE=RGBA(255,255,255,255), GOLD=RGBA(255,214,0,255), GREY=RGBA(170,180,200,255), BLK=RGBA(10,10,10,255);
static void bg(const char *t){ gfx_rect_grad(0,0,480,272,RGBA(10,16,36,255),RGBA(4,6,16,255)); gfx_rect(0,0,480,24,RGBA(0,0,0,200)); gfx_rect(0,24,480,2,RGBA(255,196,0,255)); gfx_text(8,5,GOLD,t); }
static void footer(const char *a){ gfx_rect(0,250,480,22,RGBA(0,0,0,190)); gfx_text(6,254,RGBA(210,210,210,255),a); if(msgT>0){ gfx_rect(0,232,480,16,RGBA(0,50,20,230)); gfx_text(8,233,RGBA(120,255,150,255),msg); } }
static void item(float x,float y,float w,float h,int s,const char *t){ if(s) gfx_rect_grad(x,y,w,h,RGBA(255,196,0,255),RGBA(205,145,0,255)); gfx_text(x+6,y+(h-14)/2,s?BLK:WHITE,t); }
static const char *CTRL[]={ "QB: X/O/SQ/TRI throw to icon, L throw away, ANALOG move, R sprint", "RB: AI hands off, you run: ANALOG, R sprint, X dive SQ juke O spin TRI stiff-arm", "WR: ANALOG run your route, X = CALL FOR BALL, then run after catch", "TE: ANALOG run your route, X = CALL FOR BALL (blocks on runs)", "DL: ANALOG rush, X dive/tackle attempt", "LB: ANALOG pursue, X dive/tackle attempt", "CB: ANALOG cover, X dive/tackle attempt", "S: ANALOG cover/pursue, X dive/tackle attempt" };
static int ctrl_idx(void){ for(int i=0;i<8;i++) if(POSROLE[i]==R.role) return i; return 0; }
int rtg_update(const Pad *p){
  if(msgT>0) msgT--;
  if(rs==RS_PLAY){
    if(gamescene_update(p)){ int a,b; RtgGame g; int fin=gamescene_rtg_result(&a,&b,&g); finish_game_cleanup();
      if(fin){ float f=15.f/QL[R.qlen_i]; const char *on=R.stage==0?HSN[R.hsSeed[R.week]%10]:g_univ[R.opp[R.week]].name; apply_result(a>b,&g,f,a,b,on); rs=RS_RESULT; after_game(); }
      else rs=RS_HUB; }
    return 0; }
  if(rs==RS_RESULT){ if(p->pressed&(PSP_CTRL_CROSS|PSP_CTRL_CIRCLE)){ rs=(R.done?RS_END:(R.stage==-1?RS_OFFERS:RS_HUB)); sel=0; } return 0; }
  if(rs==RS_START){ int n=hasSave?3:2; if(p->pressed&PSP_CTRL_DOWN) sel=(sel+1)%n; if(p->pressed&PSP_CTRL_UP) sel=(sel+n-1)%n; if(p->pressed&PSP_CTRL_CIRCLE) return 1;
    if(p->pressed&PSP_CTRL_CROSS){ int act=hasSave?sel:sel+1; if(act==0){ if(rload()){ rs=R.stage==-1?RS_OFFERS:R.done?RS_END:RS_HUB; sel=0; top=0; } else say("LOAD FAILED"); } else if(act==1){ rs=RS_CREATE; sel=0; c_init=ri(0,25)%26; c_sur=0; c_pos=1; c_nth=0; c_num=22; c_hgt=2; c_wgt=2; c_skin=1; R.rng=g_frame*2654435761u|1; } else return 1; }
    return 0; }
  if(rs==RS_CREATE){
    if(p->pressed&PSP_CTRL_CIRCLE){ rs=RS_START; sel=0; return 0; }
    if(rep(p,PSP_CTRL_DOWN)) sel=(sel+1)%9; if(rep(p,PSP_CTRL_UP)) sel=(sel+8)%9;
    int d=0; if(rep(p,PSP_CTRL_RIGHT)) d=1; if(rep(p,PSP_CTRL_LEFT)) d=-1; int ns=sur_count();
    if(d){ switch(sel){ case 0: c_init=(c_init+26+d)%26; break; case 1: c_sur=(c_sur+ns+d)%ns; break; case 2: c_pos=(c_pos+8+d)%8; c_nth=0; break; case 3: c_nth=(c_nth+POSNTH[c_pos]+d)%POSNTH[c_pos]; break; case 4: c_num=(c_num+100+d)%100; break; case 5: c_hgt=(c_hgt+5+d)%5; break; case 6: c_wgt=(c_wgt+5+d)%5; break; case 7: c_skin=(c_skin+6+d)%6; break; } }
    if((p->pressed&PSP_CTRL_CROSS)&&sel==8){ if(c_nth>=POSNTH[c_pos]) c_nth=0; new_career(); new_season(); rsave(); rs=RS_HUB; sel=0; }
    return 0; }
  if(rs==RS_OFFERS){
    if(p->pressed&PSP_CTRL_DOWN) sel=(sel+1)%R.noffers; if(p->pressed&PSP_CTRL_UP) sel=(sel+R.noffers-1)%R.noffers;
    if(p->pressed&PSP_CTRL_CROSS){ R.school=R.offers[sel]; R.stage=1; new_season(); rsave(); printf("[RTG] committed to %s\n",g_univ[R.school].name); rs=RS_HUB; sel=0; }
    return 0; }
  if(rs==RS_END){ if(p->pressed&(PSP_CTRL_CROSS|PSP_CTRL_CIRCLE)){ if(R.done){ rs=RS_HIST; sel=0; top=0; } } return 0; }
  if(rs==RS_HUB){
    int n=6; if(p->pressed&PSP_CTRL_DOWN) sel=(sel+1)%n; if(p->pressed&PSP_CTRL_UP) sel=(sel+n-1)%n;
    if(p->pressed&PSP_CTRL_SELECT){ R.autop^=1; if(R.autop) R.qlen_i=0; say(R.autop?"CPU AUTOPILOT ON (dev: CPU plays your player)":"AUTOPILOT OFF"); }
    if(p->pressed&PSP_CTRL_CIRCLE){ rsave(); return 1; }
    if(p->pressed&PSP_CTRL_CROSS){ switch(sel){
      case 0: if(launch()) rs=RS_PLAY; else say("CAN'T START GAME"); break; case 1: do_sim(); rs=RS_RESULT; after_game(); break;
      case 2: rs=RS_TRAIN; sel=0; break; case 3: rs=RS_STATS; sel=0; break; case 4: rs=RS_HIST; sel=0; top=0; break; case 5: rsave(); return 1; } }
    return 0; }
  if(rs==RS_TRAIN){ if(p->pressed&PSP_CTRL_CIRCLE){ rs=RS_HUB; sel=2; return 0; } int cost=40+(R.ovr-50)*2; if(cost<40) cost=40;
    if(p->pressed&PSP_CTRL_CROSS){ if(R.ovr>=R.pot) say("AT POTENTIAL - IMPROVE IN OFFSEASON"); else if(R.xp<cost) say("NOT ENOUGH XP"); else { R.xp-=cost; R.ovr++; say("+1 OVERALL"); rsave(); } } return 0; }
  if(p->pressed&PSP_CTRL_CIRCLE){ rs=RS_HUB; sel=0; return 0; }
  if(rep(p,PSP_CTRL_DOWN)) top++; if(rep(p,PSP_CTRL_UP)&&top>0) top--;
  return 0;
}
static void stat_lines(const RtgGame *g,char out[4][64]){
  snprintf(out[0],64,"PASS %d/%d  %d yds  %d TD  %d INT",g->pCmp,g->pAtt,g->pY,g->pTD,g->pInt); snprintf(out[1],64,"RUSH %d car  %d yds  %d TD",g->rushA,g->rushY,g->rushTD);
  snprintf(out[2],64,"REC %d  %d yds  %d TD",g->rec,g->recY,g->recTD); snprintf(out[3],64,"TKL %d  SACK %d  INT %d",g->tkl,g->sack,g->ints);
}
void rtg_draw(void){
  if(rs==RS_PLAY){ gamescene_draw(); return; }
  char b[128];
  if(rs==RS_START){ bg("ROAD TO GLORY"); const char *it[3]; int n=0; if(hasSave) it[n++]="CONTINUE CAREER"; it[n++]="NEW CAREER"; it[n++]="BACK";
    for(int i=0;i<n;i++) item(100,70+i*32,280,28,i==sel,it[i]); gfx_text(40,190,GREY,"Control ONE player. AI coaches call plays. High school -> college -> draft."); footer("UP/DOWN select  X choose  O back"); return; }
  if(rs==RS_CREATE){ bg("CREATE YOUR PLAYER"); const char *rn[9]={"INITIAL","SURNAME","POSITION","ALIGNMENT SLOT","NUMBER","HEIGHT","WEIGHT","SKIN TONE","START CAREER"}; char v[9][32]; static const char *sz[5]={"XS","SMALL","AVERAGE","LARGE","XL"}, *sk[6]={"LIGHT","FAIR","TAN","BROWN","DARK","DEEP"};
    snprintf(v[0],32,"%c",'A'+c_init); snprintf(v[1],32,"%s",sur_name(c_sur)); snprintf(v[2],32,"%s",posname(POSROLE[c_pos])); snprintf(v[3],32,"%d of %d",c_nth+1,POSNTH[c_pos]); snprintf(v[4],32,"%d",c_num); snprintf(v[5],32,"%s",sz[c_hgt]); snprintf(v[6],32,"%s",sz[c_wgt]); snprintf(v[7],32,"%s",sk[c_skin]); v[8][0]=0;
    for(int i=0;i<9;i++){ item(10,32+i*22,300,20,i==sel,rn[i]); if(v[i][0]) gfx_text(300-gfx_text_width(v[i]),32+i*22+3,i==sel?BLK:WHITE,v[i]); }
    snprintf(b,sizeof b,"%c. %s",'A'+c_init,sur_name(c_sur)); gfx_rect(324,32,150,100,RGBA(0,0,0,170)); gfx_text(330,40,GOLD,b); snprintf(b,sizeof b,"%s #%d",posname(POSROLE[c_pos]),c_num); gfx_text(330,58,WHITE,b); gfx_text(330,80,GREY,"HS prospect"); gfx_text(330,94,GREY,"OVR about 60");
    footer("UP/DN select  L/R change  X on START  O back"); return; }
  if(rs==RS_OFFERS){ bg("COLLEGE OFFERS"); snprintf(b,sizeof b,"%s: choose your school",R.name); gfx_text(8,30,GOLD,b);
    for(int i=0;i<R.noffers;i++){ int u=R.offers[i]; float y=50+i*36; if(i==sel) gfx_rect_grad(10,y,460,32,RGBA(255,196,0,255),RGBA(205,145,0,255)); else gfx_rect(10,y,460,32,RGBA(255,255,255,18)); gfx_rect(14,y+4,8,24,g_univ[u].c1); gfx_rect(22,y+4,4,24,g_univ[u].c2); uint32_t c=i==sel?BLK:WHITE;
      gfx_text(34,y+3,c,g_univ[u].name); snprintf(b,sizeof b,"%s  |  %s  |  TEAM OVR %d",g_univ[u].mascot,g_conf[g_univ[u].conf],g_univ[u].ovr); gfx_text(34,y+17,i==sel?BLK:GREY,b); }
    footer("UP/DOWN select  X commit"); return; }
  if(rs==RS_RESULT){ bg("GAME COMPLETE"); gfx_rect(40,50,400,150,RGBA(0,0,0,170)); gfx_text(240-gfx_text_width(res[0])/2,70,res[0][0]=='W'?RGBA(120,255,150,255):RGBA(255,130,120,255),res[0]); gfx_text(240-gfx_text_width(res[1])/2,100,GOLD,res[1]); gfx_text(240-gfx_text_width(res[2])/2,130,WHITE,res[2]);
    if(R.stage==-1) gfx_text(240-gfx_text_width("SEASON OVER - COLLEGE OFFERS NEXT")/2,165,GOLD,"SEASON OVER - COLLEGE OFFERS NEXT"); footer("X continue"); return; }
  if(rs==RS_END){ bg("CAREER COMPLETE"); gfx_rect(40,40,400,170,RGBA(0,0,0,170)); snprintf(b,sizeof b,"%s - %s #%d",R.name,posname(R.role),R.num); gfx_text(240-gfx_text_width(b)/2,56,WHITE,b);
    if(R.draftRound) snprintf(b,sizeof b,"DRAFTED IN ROUND %d",R.draftRound); else snprintf(b,sizeof b,"WENT UNDRAFTED"); gfx_text(240-gfx_text_width(b)/2,84,GOLD,b);
    snprintf(b,sizeof b,"FINAL OVERALL %d   COLLEGE: %s",R.ovr,g_univ[R.school].name); gfx_text(240-gfx_text_width(b)/2,112,GREY,b); RtgGame *c=&R.career; char sl[4][64]; stat_lines(c,sl); int ln=(R.role==R_QB)?0:(R.role==R_RB)?1:(R.role==R_WR||R.role==R_TE)?2:3; gfx_text(240-gfx_text_width(sl[ln])/2,140,WHITE,sl[ln]); footer("X career history"); return; }
  const Univ *U=R.stage>0?&g_univ[R.school]:0;
  if(rs==RS_HUB){ bg("ROAD TO GLORY"); gfx_rect(4,30,236,216,RGBA(0,0,0,170));
    gfx_text(12,36,WHITE,R.name); snprintf(b,sizeof b,"%s #%d   OVR %d / POT %d",posname(R.role),R.num,R.ovr,R.pot); gfx_text(12,52,GOLD,b);
    gfx_text(12,72,GREY,STG[R.stage<0?0:R.stage]); if(U){ gfx_text(12,88,WHITE,U->name); } else gfx_text(12,88,WHITE,"High School");
    snprintf(b,sizeof b,"SEASON %d-%d   XP %d",R.w,R.l,R.xp); gfx_text(12,104,WHITE,b);
    int w=R.week; if(w<games_in(R.stage)){ const char *on=R.stage==0?HSN[R.hsSeed[w]%10]:g_univ[R.opp[w]].name; snprintf(b,sizeof b,"GAME %d/%d: %s%s",w+1,games_in(R.stage),R.home[w]?"vs ":"at ",on); gfx_text(12,124,GOLD,b); }
    if(R.gradeN){ snprintf(b,sizeof b,"AVG GRADE %d (last %d)",R.gradeSum/R.gradeN,R.lastGrade); gfx_text(12,142,GREY,b); }
    gfx_text(12,166,GREY,CTRL[ctrl_idx()]+4); gfx_text(12,184,RGBA(140,150,170,255),R.autop?"AUTOPILOT: ON":"");
    const char *mi[6]={"PLAY GAME","SIM GAME","TRAIN (SPEND XP)","SEASON STATS","CAREER HISTORY","SAVE & EXIT"}; for(int i=0;i<6;i++) item(246,34+i*24,226,22,i==sel,mi[i]);
    footer("X choose  SELECT autopilot(dev)  O save+exit"); return; }
  if(rs==RS_TRAIN){ bg("TRAINING"); int cost=40+(R.ovr-50)*2; if(cost<40) cost=40; snprintf(b,sizeof b,"XP: %d     OVERALL %d / POTENTIAL %d",R.xp,R.ovr,R.pot); gfx_text(40,60,WHITE,b); snprintf(b,sizeof b,"Next +1 OVR costs %d XP",cost); gfx_text(40,84,GOLD,b);
    gfx_rect(40,110,400,12,RGBA(255,255,255,30)); gfx_rect(40,110,400.f*(R.ovr-40)/60.f,12,RGBA(255,196,0,255)); gfx_text(40,140,GREY,"Earn XP from game grades (win bonus). Offseason adds growth toward potential."); footer("X spend XP for +1 OVR  O back"); return; }
  if(rs==RS_STATS){ bg("SEASON & CAREER STATS"); char sl[4][64]; int ln=(R.role==R_QB)?0:(R.role==R_RB)?1:(R.role==R_WR||R.role==R_TE)?2:3; stat_lines(&R.season,sl); gfx_text(20,50,GOLD,"THIS SEASON"); gfx_text(20,68,WHITE,sl[ln]); if(R.role==R_QB||R.role==R_RB){ gfx_text(20,84,WHITE,sl[R.role==R_QB?1:2]); }
    stat_lines(&R.career,sl); gfx_text(20,120,GOLD,"CAREER"); gfx_text(20,138,WHITE,sl[ln]); if(R.role==R_QB||R.role==R_RB) gfx_text(20,154,WHITE,sl[R.role==R_QB?1:2]); footer("O back"); return; }
  if(rs==RS_HIST){ bg("CAREER HISTORY"); char sl[4][64]; int ln=(R.role==R_QB)?0:(R.role==R_RB)?1:(R.role==R_WR||R.role==R_TE)?2:3;
    for(int i=0;i<R.nh;i++){ RHist *h=&R.hist[i]; float y=34+i*38; gfx_rect(6,y,468,36,RGBA(255,255,255,i&1?14:24)); snprintf(b,sizeof b,"%s  %d-%d  OVR %d  GRADE %d",h->stage==0?"HS SENIOR":STG[h->stage<5?h->stage:4],h->w,h->l,h->ovr,h->grade); gfx_text(12,y+3,WHITE,b); stat_lines(&h->st,sl); gfx_text(12,y+19,GREY,sl[ln]); }
    if(!R.nh) gfx_text(20,50,GREY,"No completed seasons yet."); footer("O back"); return; }
}
