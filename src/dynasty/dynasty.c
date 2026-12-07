/* Dynasty engine: schedules, simulation, standings, postseason (CCG + 12-team CFP + bowls), progression, recruiting, history, persistence. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <pspiofilemgr.h>
#include "dynasty.h"
#include "../core/cfd.h"
Dyn D; int dyn_active;
static float urand(void){ D.rng^=D.rng<<13; D.rng^=D.rng>>17; D.rng^=D.rng<<5; return (D.rng&0xffffff)/16777216.f; }
static int ri(int lo,int hi){ return lo+(int)(urand()*(hi-lo+1)); }
static float gauss(void){ return (urand()+urand()+urand()-1.5f)*2.f; }
static const char *STAGE[]={"WEEK 1","WEEK 2","WEEK 3","WEEK 4","WEEK 5","WEEK 6","WEEK 7","WEEK 8","WEEK 9","WEEK 10","WEEK 11","WEEK 12","WEEK 13","WEEK 14","CONFERENCE CHAMPIONSHIPS","PLAYOFF 1ST ROUND & BOWLS","PLAYOFF QUARTERFINALS","PLAYOFF SEMIFINALS","NATIONAL CHAMPIONSHIP","SEASON SUMMARY","RECRUITING"};
const char *dyn_stage_name(int st){ return STAGE[st<0?0:st>20?20:st]; }
static const char *BOWL[]={"Sunshine Bowl","Harvest Bowl","Lakeshore Bowl","Orchard Bowl","Gateway Classic","Pinnacle Bowl","Desert Cup","Heartland Bowl","Coastal Classic","Capital Bowl","Lone Star Cup","Bluegrass Bowl","Frontier Bowl","Summit Bowl"};
static float W_ROLE(Role r){ static const float w[R_COUNT]={4.f,1.5f,.4f,1.2f,.8f,1.f,1.4f,1.f,1.1f,1.f,.8f}; return w[r]; }
float dyn_team_rating(int u){ float s=0,t=0; for(int k=0;k<NSLOT;k++){ float w=W_ROLE(SLOT_ROLE[k]); s+=g_roster[u][k].ovr*w; t+=w; } return s/t; }
static void upd_ovr(int u){ float r=dyn_team_rating(u); D.ovr[u]=(uint8_t)(r+0.5f); g_univ[u].ovr=D.ovr[u]; }
float dyn_rate(int u){ int g=D.w[u]+D.l[u]; float pd=g?(float)(D.pf[u]-D.pa[u])/g:0; return D.w[u]*10.f-D.l[u]*10.f+pd*0.8f+D.ovr[u]*0.6f+D.prest[u]*0.15f; }
int dyn_rank(int out[],int n){ static int idx[MAX_UNIV]; for(int i=0;i<D.nuniv;i++) idx[i]=i; for(int i=0;i<n&&i<D.nuniv;i++){ int b=i; for(int j=i+1;j<D.nuniv;j++) if(dyn_rate(idx[j])>dyn_rate(idx[b])) b=j; int t=idx[i]; idx[i]=idx[b]; idx[b]=t; out[i]=idx[i]; } return n<D.nuniv?n:D.nuniv; }

/* ---------- schedule ---------- */
typedef struct { int16_t a,b; } MU;
static int is_indep(int c){ return !strcmp(D.confname[c],"INDEPENDENT"); }
static void build_schedule_once(void){
  static MU mu[3000]; int n=0; static int gc[MAX_UNIV]; memset(gc,0,sizeof gc);
  for(int u=0;u<D.nuniv;u++) for(int w=0;w<NWK;w++) D.sch[u][w]=(SG){-1,0,0,0,0};
  for(int c=0;c<D.nconf;c++){ int m[MAX_UNIV],k=0; for(int u=0;u<D.nuniv;u++) if(D.conf[u]==c) m[k++]=u; if(k<2||is_indep(c)) continue;
    for(int i=0;i<k;i++) for(int d=1;d<=(k<=9?k:4);d++){ int j=(i+d)%k; if(k<=9&&j<=i) continue; if(k>9&&j==i) continue; mu[n++]=(MU){m[i],m[j]}; gc[m[i]]++; gc[m[j]]++; } }
  /* non-conference fill to 12 games */
  for(int round=0;round<14;round++){
    int order[MAX_UNIV]; for(int i=0;i<D.nuniv;i++) order[i]=i; for(int i=D.nuniv-1;i>0;i--){ int j=ri(0,i); int t=order[i]; order[i]=order[j]; order[j]=t; }
    for(int oi=0;oi<D.nuniv;oi++){ int a=order[oi]; if(gc[a]>=12) continue;
      for(int tr=0;tr<40;tr++){ int b=ri(0,D.nuniv-1); if(b==a||gc[b]>=12||D.conf[a]==D.conf[b]&&!is_indep(D.conf[a])) continue; int dup=0; for(int q=0;q<n;q++) if((mu[q].a==a&&mu[q].b==b)||(mu[q].a==b&&mu[q].b==a)){ dup=1; break; } if(dup) continue; mu[n++]=(MU){a,b}; gc[a]++; gc[b]++; break; } } }
  for(int i=n-1;i>0;i--){ int j=ri(0,i); MU t=mu[i]; mu[i]=mu[j]; mu[j]=t; }
  /* week assignment: greedy, conference games prefer later weeks */
  for(int q=0;q<n;q++){ int a=mu[q].a,b=mu[q].b; int conf=(D.conf[a]==D.conf[b]); int start=ri(0,NWK-1);
    for(int t=0;t<NWK;t++){ int w=(conf?(NWK-1-t):((start+t)%NWK)); if(conf&&t<1) w=ri(3,NWK-1); if(D.sch[a][w].opp>=0||D.sch[b][w].opp>=0) continue;
      int h=ri(0,1); D.sch[a][w]=(SG){b,h,0,0,0}; D.sch[b][w]=(SG){a,!h,0,0,0}; break; } }
  /* repair: teams short of 12 games get extra opponents who are free in the same week */
  for(int pass=0;pass<6;pass++) for(int w=0;w<NWK;w++){
    int fr[MAX_UNIV],nf=0; for(int u=0;u<D.nuniv;u++){ int g=0; for(int k=0;k<NWK;k++) if(D.sch[u][k].opp>=0) g++; if(g<12&&D.sch[u][w].opp<0) fr[nf++]=u; }
    for(int i=nf-1;i>0;i--){ int j=ri(0,i); int t=fr[i]; fr[i]=fr[j]; fr[j]=t; }
    for(int i=0;i<nf;i++){ int a=fr[i]; if(D.sch[a][w].opp>=0) continue; for(int j=i+1;j<nf;j++){ int b=fr[j]; if(D.sch[b][w].opp>=0) continue; int dup=0; for(int k=0;k<NWK;k++) if(D.sch[a][k].opp==b) dup=1; if(dup) continue;
        int ga=0,gb=0; for(int k=0;k<NWK;k++){ if(D.sch[a][k].opp>=0) ga++; if(D.sch[b][k].opp>=0) gb++; } if(ga>=12||gb>=12) continue; int h=ri(0,1); D.sch[a][w]=(SG){b,h,0,0,0}; D.sch[b][w]=(SG){a,!h,0,0,0}; break; } } }
}
static int min_games(void){ int mn=99; for(int u=0;u<D.nuniv;u++){ int g=0; for(int k=0;k<NWK;k++) if(D.sch[u][k].opp>=0) g++; if(g<mn) mn=g; } return mn; }
static void build_schedule(void){ for(int a=0;a<40;a++){ build_schedule_once(); if(min_games()>=12) break; } }
static void reset_records(void){ memset(D.w,0,sizeof D.w); memset(D.l,0,sizeof D.l); memset(D.cw,0,sizeof D.cw); memset(D.cl,0,sizeof D.cl); memset(D.pf,0,sizeof D.pf); memset(D.pa,0,sizeof D.pa); D.nps=0; for(int c=0;c<MAX_CONF;c++) D.champ[c]=-1; for(int i=0;i<12;i++) D.cfp[i]=-1; }
void dyn_new(int user,int year){
  memset(&D,0,sizeof D); D.magic=0x43464459; D.ver=1; D.year=year; D.user=user; D.qlen_i=2; D.diff=1; D.rng=0x9e3779b9u^(uint32_t)(user*7919+g_frame*31); if(!D.rng) D.rng=1;
  D.nuniv=g_nuniv; D.nconf=g_nconf; memcpy(D.confname,g_conf,sizeof g_conf);
  for(int u=0;u<D.nuniv;u++){ D.conf[u]=g_univ[u].conf; memcpy(D.ros[u],g_roster[u],sizeof D.ros[u]);
    for(int k=0;k<NSLOT;k++){ RPlayer *r=&D.ros[u][k]; r->cls=ri(0,3); r->pot=r->ovr+ri(0,12)>99?99:r->ovr+ri(0,12); } }
  /* use dynasty rosters for rating */
  static RPlayer bk[MAX_UNIV][NSLOT]; memcpy(bk,g_roster,sizeof bk); memcpy(g_roster,D.ros,sizeof g_roster);
  for(int u=0;u<D.nuniv;u++){ float r=dyn_team_rating(u); D.ovr[u]=(uint8_t)(r+.5f); D.prest[u]=D.ovr[u]; }
  memcpy(g_roster,bk,sizeof bk);
  reset_records(); build_schedule(); D.stage=0; printf("[DYN] new dynasty year=%d user=%d (%s) schools=%d\n",D.year,user,g_univ[user].name,D.nuniv);
}
/* swap global data to dynasty data and back */
static Univ bkU[MAX_UNIV]; static char bkC[MAX_CONF][24]; static int bkNU,bkNC; static RPlayer bkR[MAX_UNIV][NSLOT];
void dyn_enter(void){
  memcpy(bkU,g_univ,sizeof g_univ); memcpy(bkC,g_conf,sizeof g_conf); bkNU=g_nuniv; bkNC=g_nconf; memcpy(bkR,g_roster,sizeof g_roster);
  g_nuniv=D.nuniv; g_nconf=D.nconf; memcpy(g_conf,D.confname,sizeof g_conf); memcpy(g_roster,D.ros,sizeof g_roster);
  for(int u=0;u<D.nuniv;u++){ g_univ[u].conf=D.conf[u]; g_univ[u].ovr=D.ovr[u]; } dyn_active=1;
}
void dyn_exit(void){
  memcpy(D.ros,g_roster,sizeof D.ros);
  memcpy(g_univ,bkU,sizeof g_univ); memcpy(g_conf,bkC,sizeof g_conf); g_nuniv=bkNU; g_nconf=bkNC; memcpy(g_roster,bkR,sizeof g_roster); dyn_active=0;
}

/* ---------- game simulation ---------- */
static void sim_game(int a,int b,int neutral,int *sa,int *sb){
  float d=dyn_team_rating(a)-dyn_team_rating(b)+(neutral?0:2.f); float ma=27.f+d*0.42f, mb=27.f-d*0.42f;
  int x=(int)(ma+gauss()*9.f+.5f), y=(int)(mb+gauss()*9.f+.5f); if(x<0)x=0; if(y<0)y=0; if(x>77)x=77; if(y>77)y=77;
  if(x==y){ if(urand()<0.5f+d*0.01f) x+=(urand()<.5f)?3:7; else y+=(urand()<.5f)?3:7; }
  if(x==y) x+=3; *sa=x; *sb=y;
}
static void rec_reg(int a,int b,int sa,int sb){
  D.pf[a]+=sa; D.pa[a]+=sb; D.pf[b]+=sb; D.pa[b]+=sa; int cf=(D.conf[a]==D.conf[b]&&!is_indep(D.conf[a]));
  if(sa>sb){ D.w[a]++; D.l[b]++; if(cf){ D.cw[a]++; D.cl[b]++; } } else { D.w[b]++; D.l[a]++; if(cf){ D.cw[b]++; D.cl[a]++; } }
}
static void mark(int a,int w,int b,int sa,int sb){ for(int s=0;s<2;s++){ int u=s?b:a,o=s?a:b; SG *g=&D.sch[u][w]; g->opp=o; g->played=1; g->pf=s?sb:sa; g->pa=s?sa:sb; } }

/* ---------- postseason ---------- */
static int ps_add(int a,int b,int round,int bowl){ if(D.nps>=MAXPS) return -1; D.ps[D.nps]=(PG){a,b,round,0,bowl,0,0,0}; return D.nps++; }
static int ps_winner(const PG *g){ return g->sa>g->sb?g->a:g->b; }
static void standings_order(int c,int out[],int *n){ int k=0; for(int u=0;u<D.nuniv;u++) if(D.conf[u]==c) out[k++]=u; for(int i=0;i<k;i++) for(int j=i+1;j<k;j++){ int a=out[i],b=out[j]; float sa=(D.cw[a]-D.cl[a])*100+dyn_rate(a)*0.1f, sb=(D.cw[b]-D.cl[b])*100+dyn_rate(b)*0.1f; if(sb>sa){ out[i]=b; out[j]=a; } } *n=k; }
static void gen_ccg(void){
  for(int c=0;c<D.nconf;c++){ int o[MAX_UNIV],n; standings_order(c,o,&n); if(n<1||is_indep(c)){ D.champ[c]=-1; continue; } if(n>=8) { ps_add(o[0],o[1],0,0); D.champ[c]=-1; } else D.champ[c]=o[0]; }
}
static void gen_cfp_and_bowls(void){
  for(int g=0;g<D.nps;g++) if(D.ps[g].round==0&&D.ps[g].played){ for(int c=0;c<D.nconf;c++) if(D.conf[D.ps[g].a]==c) D.champ[c]=ps_winner(&D.ps[g]); }
  static int rk[MAX_UNIV]; dyn_rank(rk,D.nuniv); int inf[12],nf=0; char used[MAX_UNIV]={0};
  /* 5 highest-ranked conference champions */
  for(int i=0;i<D.nuniv&&nf<5;i++){ int u=rk[i]; int isch=0; for(int c=0;c<D.nconf;c++) if(D.champ[c]==u) isch=1; if(isch){ inf[nf++]=u; used[u]=1; } }
  for(int i=0;i<D.nuniv&&nf<12;i++){ int u=rk[i]; if(!used[u]){ inf[nf++]=u; used[u]=1; } }
  /* seeds by rating order */
  int n2=0; for(int i=0;i<D.nuniv&&n2<12;i++) if(used[rk[i]]) D.cfp[n2++]=rk[i];
  const int pr[4][2]={{4,11},{5,10},{6,9},{7,8}}; for(int g=0;g<4;g++) ps_add(D.cfp[pr[g][0]],D.cfp[pr[g][1]],1,0);
  /* bowls: bowl-eligible teams not in the CFP, paired by rating */
  int el[MAX_UNIV],ne=0; for(int i=0;i<D.nuniv;i++){ int u=rk[i]; if(!used[u]&&D.w[u]>=6) el[ne++]=u; }
  int b=0; for(int i=0;i+1<ne&&b<28;i+=2,b++) ps_add(el[i],el[i+1],2,b%14);
}
static int find_r(int round,int idx){ int k=0; for(int g=0;g<D.nps;g++) if(D.ps[g].round==round){ if(k==idx) return g; k++; } return -1; }
static void gen_qf(void){ const int seed[4]={0,1,2,3}, from[4]={3,2,1,0}; for(int i=0;i<4;i++){ int g=find_r(1,from[i]); ps_add(D.cfp[seed[i]],ps_winner(&D.ps[g]),3,0); } }
static void gen_sf(void){ int q0=find_r(3,0),q1=find_r(3,1),q2=find_r(3,2),q3=find_r(3,3); ps_add(ps_winner(&D.ps[q0]),ps_winner(&D.ps[q3]),4,0); ps_add(ps_winner(&D.ps[q1]),ps_winner(&D.ps[q2]),4,0); }
static void gen_final(void){ int s0=find_r(4,0),s1=find_r(4,1); ps_add(ps_winner(&D.ps[s0]),ps_winner(&D.ps[s1]),5,0); }
static int stage_has_round(int st,int r){ return (st==14&&r==0)||(st==15&&(r==1||r==2))||(st==16&&r==3)||(st==17&&r==4)||(st==18&&r==5); }
static const char *RNAME[]={"CONF CHAMPIONSHIP","CFP FIRST ROUND","BOWL","CFP QUARTERFINAL","CFP SEMIFINAL","NATIONAL CHAMPIONSHIP"};
const char *dyn_round_name(int r){ return RNAME[r<0?0:r>5?5:r]; }

/* ---------- season end ---------- */
static void season_summary(void){
  Hist *h=&D.hist[D.nh<MAXH?D.nh:MAXH-1]; if(D.nh<MAXH) D.nh++; else memmove(&D.hist[0],&D.hist[1],sizeof(Hist)*(MAXH-1));
  h=&D.hist[D.nh-1]; memset(h,0,sizeof *h); h->year=D.year; h->uw=D.w[D.user]; h->ul=D.l[D.user];
  int fg=find_r(5,0); int champ=-1,run=-1; if(fg>=0){ champ=ps_winner(&D.ps[fg]); run=champ==D.ps[fg].a?D.ps[fg].b:D.ps[fg].a; }
  h->champ=champ; h->runner=run; if(champ>=0) D.titles[champ]++;
  /* user result */
  int lastr=-1,won=0; for(int g=0;g<D.nps;g++){ PG *p=&D.ps[g]; if(p->played&&(p->a==D.user||p->b==D.user)){ lastr=p->round; won=(ps_winner(p)==D.user); } }
  if(champ==D.user) snprintf(h->res,30,"NATIONAL CHAMPIONS"); else if(lastr<0) snprintf(h->res,30,"%s",D.w[D.user]>=6?"NO BOWL INVITE":"MISSED BOWLS"); else snprintf(h->res,30,"%s %s",won?"WON":"LOST",dyn_round_name(lastr));
  for(int u=0;u<D.nuniv;u++){ int p=D.prest[u]; float dp=(D.w[u]-6)*1.2f; int inc=0; for(int i=0;i<12;i++) if(D.cfp[i]==u) inc=1; if(inc) dp+=3; if(u==champ) dp+=6; p+=(int)(dp+(dp>=0?.5f:-.5f)); p+=(int)((D.ovr[u]-p)*0.1f); D.prest[u]=p<25?25:p>99?99:p; }
  { int hist_g[16]={0}; int mn=99,mx=0,tw=0,tg=0; for(int u=0;u<D.nuniv;u++){ int g=D.w[u]+D.l[u]; hist_g[g>15?15:g]++; if(g<mn)mn=g; if(g>mx)mx=g; tw+=D.w[u]; tg+=g; }
    printf("[DYN] games/team min=%d max=%d (12g:%d 11g:%d); total W=%d of %d games; ppg-check\n",mn,mx,hist_g[12],hist_g[11],tw,tg/2);
    static int rk[MAX_UNIV]; dyn_rank(rk,8); for(int i=0;i<8;i++) printf("[DYN]  #%d %s %d-%d ovr %d\n",i+1,g_univ[rk[i]].name,D.w[rk[i]],D.l[rk[i]],D.ovr[rk[i]]);
    printf("[DYN] CFP seeds:"); for(int i=0;i<12;i++) printf(" %s",D.cfp[i]>=0?g_univ[D.cfp[i]].abbr:"-"); printf("\n"); int nb=0; for(int g=0;g<D.nps;g++) if(D.ps[g].round==2) nb++; printf("[DYN] bowls=%d ccg=%d total postseason games=%d\n",nb,D.nps-nb-11>0?0:0,D.nps); }
  printf("[DYN] %d SEASON: champion=%s runner-up=%s | user %s %d-%d (%s)\n",D.year,champ>=0?g_univ[champ].name:"-",run>=0?g_univ[run].name:"-",g_univ[D.user].name,h->uw,h->ul,h->res);
}
/* ---------- stage resolution ---------- */
int dyn_user_game(int *opp,int *home,int *pgi){
  if(D.stage<NWK){ SG *g=&D.sch[D.user][D.stage]; if(g->opp>=0&&!g->played){ *opp=g->opp; *home=g->home; *pgi=-1; return 1; } return 0; }
  for(int i=0;i<D.nps;i++){ PG *p=&D.ps[i]; if(!p->played&&stage_has_round(D.stage,p->round)&&(p->a==D.user||p->b==D.user)){ *opp=p->a==D.user?p->b:p->a; *home=p->a==D.user; *pgi=i; return 1; } }
  return 0;
}
void dyn_record_user(int us,int os){
  int opp,home,pgi; if(!dyn_user_game(&opp,&home,&pgi)) return;
  if(pgi<0){ int a=D.user,b=opp; rec_reg(a,b,us,os); mark(a,D.stage,b,us,os); }
  else { PG *p=&D.ps[pgi]; p->played=1; if(p->a==D.user){ p->sa=us; p->sb=os; } else { p->sa=os; p->sb=us; } }
}
void dyn_finish_stage(void){
  if(D.stage<NWK){ for(int u=0;u<D.nuniv;u++){ SG *g=&D.sch[u][D.stage]; if(g->opp<0||g->played) continue; int o=g->opp; if(u>o) continue; int sa,sb; sim_game(u,o,0,&sa,&sb); rec_reg(u,o,sa,sb); mark(u,D.stage,o,sa,sb); } }
  else if(D.stage<=18){ for(int i=0;i<D.nps;i++){ PG *p=&D.ps[i]; if(p->played||!stage_has_round(D.stage,p->round)) continue; { int xa,xb; sim_game(p->a,p->b,p->round!=1,&xa,&xb); p->sa=xa; p->sb=xb; } p->played=1; } }
  D.stage++;
  if(D.stage==14) gen_ccg();
  else if(D.stage==15) gen_cfp_and_bowls();
  else if(D.stage==16) gen_qf(); else if(D.stage==17) gen_sf(); else if(D.stage==18) gen_final();
  else if(D.stage==19) season_summary();
  if(D.stage==14&&D.nps==0){ D.stage=15; gen_cfp_and_bowls(); }
  if(D.stage==20) dyn_make_prospects();
}
void dyn_sim_stage(void){ int o,h,p; if(dyn_user_game(&o,&h,&p)){ int a=h?D.user:o,b=h?o:D.user,sa,sb; sim_game(a,b,p>=0&&D.ps[p].round!=1,&sa,&sb); dyn_record_user(h?sa:sb,h?sb:sa); } dyn_finish_stage(); }
void dyn_sim_season(void){ while(D.stage<19) dyn_sim_stage(); }

/* ---------- recruiting / progression ---------- */
void dyn_make_prospects(void){
  D.points=30; static const int stars[NPROS]={5,5,4,4,4,4,4,4,4,4,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,2,2,2,2,2,2,2,2,2,2};
  for(int i=0;i<NPROS;i++){ Prospect *p=&D.pros[i]; memset(p,0,sizeof *p); rname(p->name,(unsigned)(urand()*1e9)); int k=ri(0,NSLOT-1); p->role=SLOT_ROLE[k]; if(p->role==R_K&&urand()<.6f) p->role=SLOT_ROLE[ri(0,NSLOT-2)]; p->stars=stars[i]; int o=50+p->stars*5+ri(-3,4); p->ovr=o; p->pot=o+ri(6,16)>99?99:o+ri(6,16); }
}
static int cost(const Prospect *p){ return p->stars==5?8:p->stars==4?5:p->stars==3?3:p->stars==2?1:1; }
void dyn_sign_toggle(int i){ Prospect *p=&D.pros[i]; if(p->status) return; if(p->offered){ p->offered=0; D.points+=cost(p); } else if(D.points>=cost(p)){ p->offered=1; D.points-=cost(p); } }
static void new_player(RPlayer *r,int slot,int base,int pot_extra){
  char nm[14]; rname(nm,(unsigned)(urand()*1e9)); memcpy(r->name,nm,14); int o=base+(int)(gauss()*4.f); o=o<35?35:o>94?94:o; r->ovr=o; r->pot=o+ri(4,pot_extra)>99?99:o+ri(4,pot_extra); r->cls=0; r->custom=0; r->hgt=ri(1,3); r->wgt=ri(1,3); r->skin=ri(0,4); (void)slot;
}
void dyn_finish_recruiting(void){
  /* 1) resolve user's offers */
  for(int i=0;i<NPROS;i++){ Prospect *p=&D.pros[i]; if(!p->offered){ p->status=2; continue; } float sc=D.prest[D.user]*0.5f+35.f+urand()*25.f; p->status=(sc>p->stars*17.f)?1:2; }
  /* 2) progression + graduation for every school */
  char taken[NSLOT];
  for(int u=0;u<D.nuniv;u++){
    RPlayer *R=D.ros[u]; memset(taken,0,sizeof taken);
    for(int k=0;k<NSLOT;k++) if(R[k].cls<3){ float dev=(R[k].pot-R[k].ovr)*0.22f+1.2f+gauss()*1.0f+(R[k].cls==0?1.f:0.f); int o=R[k].ovr+(int)(dev+(dev>=0?.5f:-.5f)); R[k].ovr=o>99?99:o<35?35:o; R[k].cls++; taken[k]=0; } else taken[k]=2;   /* 2 = senior leaving */
    if(u==D.user){ for(int i=0;i<NPROS;i++){ Prospect *p=&D.pros[i]; if(p->status!=1) continue; int best=-1; for(int k=0;k<NSLOT;k++) if(SLOT_ROLE[k]==p->role&&taken[k]==2){ best=k; break; }
        if(best<0){ int lo=999; for(int k=0;k<NSLOT;k++) if(SLOT_ROLE[k]==p->role&&taken[k]!=1&&R[k].ovr<lo&&R[k].ovr<p->ovr){ lo=R[k].ovr; best=k; } }
        if(best>=0){ memcpy(R[best].name,p->name,14); R[best].ovr=p->ovr; R[best].pot=p->pot; R[best].cls=0; R[best].custom=0; taken[best]=1; } } }
    int base=(int)(28+D.prest[u]*0.62f); for(int k=0;k<NSLOT;k++) if(taken[k]==2) new_player(&R[k],k,u==D.user?base-3:base,14);
  }
  memcpy(g_roster,D.ros,sizeof g_roster); for(int u=0;u<D.nuniv;u++) upd_ovr(u);
  /* 3) new season */
  D.year++; D.stage=0; reset_records(); build_schedule(); dyn_save(); printf("[DYN] new season %d begins; user %s ovr %d prestige %d\n",D.year,g_univ[D.user].name,D.ovr[D.user],D.prest[D.user]);
}

/* ---------- persistence ---------- */
const char *save_path(const char *f); void save_mkdir(void);
#define DYNFILE save_path("DYNASTY.DAT")
int dyn_exists(void){ FILE *f=fopen(DYNFILE,"rb"); if(!f) return 0; uint32_t h[2]={0,0}; int ok=fread(h,sizeof h,1,f)==1&&h[0]==0x43464459&&h[1]==1; fclose(f); return ok; }
int dyn_save(void){ save_mkdir();
  if(dyn_active) memcpy(D.ros,g_roster,sizeof D.ros);
  FILE *f=fopen(DYNFILE,"wb"); if(!f){ printf("[DYN] save FAILED\n"); return 0; } size_t n=fwrite(&D,sizeof D,1,f); fclose(f); printf("[DYN] saved year %d stage %d (%u bytes)\n",D.year,D.stage,(unsigned)sizeof D); return n==1; }
int dyn_load(void){ FILE *f=fopen(DYNFILE,"rb"); if(!f) return 0; static Dyn t; size_t n=fread(&t,sizeof t,1,f); fclose(f); if(n!=1||t.magic!=0x43464459||t.ver!=1) return 0; D=t; printf("[DYN] loaded year %d stage %d user %s\n",D.year,D.stage,g_univ[D.user<g_nuniv?D.user:0].name); return 1; }

void dyn_standings(int c,int out[],int *n){ standings_order(c,out,n); }
int dyn_games(int st,PG out[],int max){
  int n=0;
  if(st<NWK){ for(int u=0;u<D.nuniv&&n<max;u++){ SG *g=&D.sch[u][st]; if(g->opp<0||u>g->opp) continue; out[n++]=(PG){u,g->opp,-1,g->played,0,0,g->played?g->pf:0,g->played?g->pa:0}; } }
  else for(int i=0;i<D.nps&&n<max;i++) if(stage_has_round(st,D.ps[i].round)) out[n++]=D.ps[i];
  return n;
}
