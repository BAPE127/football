/* Tournament mode: single-elimination bracket (8/16/32 teams), seeded by rating or random, play your games in 3D or sim. */
#include <pspctrl.h>
#include <stdio.h>
#include <string.h>
#include <pspiofilemgr.h>
#include "../core/cfd.h"
#include "../data/teams.h"
#include "../data/custom.h"

void teamselect_open(int st,int first,int current); int teamselect_update(const Pad*,int*); void teamselect_draw(void); void emblem_draw(float,float,float,const Univ*);
void gamescene_dynasty(int home,int away,int host,int qi,int diff,int autop); int gamescene_update(const Pad*); void gamescene_draw(void); int gamescene_result(int *a,int *b);
float dyn_team_rating(int u);

typedef struct { uint32_t magic,ver; int size,nr,user,qlen_i,diff,autop,round,field,done,champ; uint32_t rng;
  int16_t slot[6][64]; int16_t sa[6][32],sb[6][32]; int8_t played[6][32]; int16_t seed[MAX_UNIV]; } Tn;
static Tn T;
enum { TS_START,TS_SETUP,TS_PICK,TS_BRACKET,TS_PLAY,TS_RESULT };
static int ts,sel,view,hasSave,sizeI=1,fieldI=0,userU; static char msg[64]; static int msgT; static char res[2][96]; static int pendM;
static int scrollOff;
static const int SIZES[3]={8,16,32}; static const int QL[]={1,2,3,5,7,10};
const char *save_path(const char *f); void save_mkdir(void);
#define TFILE save_path("TOURN.DAT")
static int has_save(void){ FILE *f=fopen(TFILE,"rb"); if(!f) return 0; uint32_t h[2]={0}; int ok=fread(h,sizeof h,1,f)==1&&h[0]==0x43464754&&h[1]==1; fclose(f); return ok; }
static int tsave(void){ save_mkdir(); FILE *f=fopen(TFILE,"wb"); if(!f) return 0; int ok=fwrite(&T,sizeof T,1,f)==1; fclose(f); return ok; }
static int tload(void){ FILE *f=fopen(TFILE,"rb"); if(!f) return 0; static Tn t; int ok=fread(&t,sizeof t,1,f)==1&&t.magic==0x43464754&&t.ver==1; fclose(f); if(ok) T=t; return ok; }
static float urand(void){ T.rng^=T.rng<<13; T.rng^=T.rng>>17; T.rng^=T.rng<<5; return (T.rng&0xffffff)/16777216.f; }
static int ri(int lo,int hi){ return lo+(int)(urand()*(hi-lo+1)); }
static int rep(const Pad *p,uint32_t m){ static int hold[16]; int b=0; while(!((m>>b)&1)) b++; int id=b&15; if(p->pressed&m){ hold[id]=0; return 1; } if(p->held&m){ hold[id]++; return hold[id]>14&&(hold[id]%3)==0; } return 0; }
static int nmatch(int r){ return T.size>>(r+1); }
static const char *rndname(int r){ int left=T.size>>r; return left==2?"CHAMPIONSHIP":left==4?"SEMIFINALS":left==8?"QUARTERFINALS":left==16?"ROUND OF 16":"ROUND OF 32"; }
static void build(int user){
  memset(&T,0,sizeof T); T.magic=0x43464754; T.ver=1; T.size=SIZES[sizeI]; T.nr=0; while((1<<T.nr)<T.size) T.nr++; T.user=user; T.qlen_i=2; T.diff=1; T.field=fieldI; T.champ=-1; T.rng=g_frame*2654435761u|1;
  int ord[MAX_UNIV],n=g_nuniv; for(int i=0;i<n;i++) ord[i]=i;
  if(fieldI==0){ for(int i=0;i<n;i++) for(int j=i+1;j<n;j++) if(g_univ[ord[j]].ovr>g_univ[ord[i]].ovr){ int t=ord[i]; ord[i]=ord[j]; ord[j]=t; } }
  else for(int i=n-1;i>0;i--){ int j=ri(0,i); int t=ord[i]; ord[i]=ord[j]; ord[j]=t; }
  int f[64],nf=0,has=0; for(int i=0;i<n&&nf<T.size;i++){ f[nf++]=ord[i]; if(ord[i]==user) has=1; } if(!has) f[T.size-1]=user;
  for(int i=0;i<T.size;i++) for(int j=i+1;j<T.size;j++) if(g_univ[f[j]].ovr>g_univ[f[i]].ovr){ int t=f[i]; f[i]=f[j]; f[j]=t; }   /* seed 1..N by overall */
  /* standard bracket order: seed i vs seed N+1-i, placed so 1 and 2 meet only in the final */
  int order[64]; order[0]=0; int cnt=1; while(cnt<T.size){ for(int i=cnt-1;i>=0;i--){ order[2*i+1]=cnt*2-1-order[i]; order[2*i]=order[i]; } cnt*=2; }
  for(int i=0;i<T.size;i++) T.slot[0][i]=f[order[i]];
  printf("[TOURN] new %d-team tournament, user %s (seed field=%s)\n",T.size,g_univ[user].name,fieldI?"random":"top");
}
static int user_match(int *m,int *opp,int *home){ if(T.done) return 0; int r=T.round; for(int i=0;i<nmatch(r);i++){ if(T.played[r][i]) continue; int a=T.slot[r][2*i],b=T.slot[r][2*i+1]; if(a==T.user||b==T.user){ *m=i; *opp=a==T.user?b:a; *home=a==T.user; return 1; } } return 0; }
static void sim_match(int r,int i){ int a=T.slot[r][2*i],b=T.slot[r][2*i+1]; float d=dyn_team_rating(a)-dyn_team_rating(b); float ma=27+d*0.42f, mb=27-d*0.42f; int x=(int)(ma+(urand()+urand()+urand()-1.5f)*18+.5f), y=(int)(mb+(urand()+urand()+urand()-1.5f)*18+.5f); if(x<0)x=0; if(y<0)y=0; if(x==y) x+=(urand()<0.5f+d*0.01f)?3:-0+0; if(x==y) y+=3; T.sa[r][i]=x; T.sb[r][i]=y; T.played[r][i]=1; }
static void advance_if_done(void){
  int r=T.round; for(int i=0;i<nmatch(r);i++) if(!T.played[r][i]) return;
  for(int i=0;i<nmatch(r);i++){ int w=T.sa[r][i]>T.sb[r][i]?T.slot[r][2*i]:T.slot[r][2*i+1]; if(r+1<T.nr) T.slot[r+1][i]=w; else T.champ=w; }
  if(r+1>=T.nr){ T.done=1; printf("[TOURN] CHAMPION: %s%s\n",g_univ[T.champ].name,T.champ==T.user?" (USER!)":""); } else { T.round++; view=T.round; }
  tsave();
}
static void sim_round(int includeUser){ int r=T.round; for(int i=0;i<nmatch(r);i++){ if(T.played[r][i]) continue; int a=T.slot[r][2*i],b=T.slot[r][2*i+1]; if(!includeUser&&(a==T.user||b==T.user)) continue; sim_match(r,i); } advance_if_done(); }
static void say(const char *s){ snprintf(msg,sizeof msg,"%s",s); msgT=90; }
void tourney_open(void){ ts=TS_START; sel=0; hasSave=has_save(); msg[0]=0; if(g_nuniv>0) userU=userU<g_nuniv?userU:0; }
int tourney_update(const Pad *p){
  if(msgT>0) msgT--;
  if(ts==TS_PLAY){ if(gamescene_update(p)){ int a,b; if(gamescene_result(&a,&b)){ int r=T.round,i=pendM; int ua=T.slot[r][2*i]==T.user; T.sa[r][i]=ua?a:b; T.sb[r][i]=ua?b:a; T.played[r][i]=1; snprintf(res[0],96,"%s %d - %d %s",g_univ[T.user].abbr,a,b,g_univ[T.slot[r][2*i+(ua?1:0)]].abbr); snprintf(res[1],96,"%s",a>b?"YOU ADVANCE!":"ELIMINATED"); printf("[TOURN] user game: %s (%s)\n",res[0],res[1]); sim_round(0); advance_if_done(); ts=TS_RESULT; } else ts=TS_BRACKET; } return 0; }
  if(ts==TS_RESULT){ if(p->pressed&(PSP_CTRL_CROSS|PSP_CTRL_CIRCLE)){ ts=TS_BRACKET; sel=0; view=T.round>=T.nr?T.nr-1:T.round; } return 0; }
  if(ts==TS_START){ int n=hasSave?3:2; if(p->pressed&PSP_CTRL_DOWN) sel=(sel+1)%n; if(p->pressed&PSP_CTRL_UP) sel=(sel+n-1)%n; if(p->pressed&PSP_CTRL_CIRCLE) return 1;
    if(p->pressed&PSP_CTRL_CROSS){ int act=hasSave?sel:sel+1; if(act==0){ if(tload()){ ts=TS_BRACKET; sel=0; view=T.round>=T.nr?T.nr-1:T.round; } else say("LOAD FAILED"); } else if(act==1){ ts=TS_SETUP; sel=0; } else return 1; } return 0; }
  if(ts==TS_SETUP){ if(p->pressed&PSP_CTRL_CIRCLE){ ts=TS_START; sel=0; return 0; } if(p->pressed&PSP_CTRL_DOWN) sel=(sel+1)%4; if(p->pressed&PSP_CTRL_UP) sel=(sel+3)%4;
    int d=0; if(p->pressed&PSP_CTRL_RIGHT) d=1; if(p->pressed&PSP_CTRL_LEFT) d=-1; if(d){ if(sel==0) sizeI=(sizeI+3+d)%3; else if(sel==1) fieldI^=1; }
    if(p->pressed&PSP_CTRL_CROSS){ if(sel==2){ ts=TS_PICK; teamselect_open(0,0,userU); } else if(sel==3){ build(userU); tsave(); ts=TS_BRACKET; sel=0; view=0; } } return 0; }
  if(ts==TS_PICK){ int o; int r=teamselect_update(p,&o); if(r<0) ts=TS_SETUP; else if(r>0){ userU=o; ts=TS_SETUP; } return 0; }
  /* bracket */
  { int nmv=nmatch(view); int mx=nmv>8?nmv-8:0; if(p->pressed&PSP_CTRL_DOWN&&scrollOff<mx) scrollOff++; if(p->pressed&PSP_CTRL_UP&&scrollOff>0) scrollOff--; }
  if(p->pressed&PSP_CTRL_RTRIGGER&&view<T.nr-1){ view++; scrollOff=0; } if(p->pressed&PSP_CTRL_LTRIGGER&&view>0){ view--; scrollOff=0; }
  if(p->pressed&PSP_CTRL_SELECT){ T.autop^=1; if(T.autop) T.qlen_i=0; say(T.autop?"AUTO-PLAY ON (CPU plays your games)":"AUTO-PLAY OFF"); }
  if(p->pressed&PSP_CTRL_CIRCLE){ tsave(); return 1; }
  if(T.done){ if(p->pressed&PSP_CTRL_CROSS){ ts=TS_START; sel=0; hasSave=has_save(); } return 0; }
  int m,o,h; int ug=user_match(&m,&o,&h);
  if(p->pressed&PSP_CTRL_CROSS){ if(ug){ pendM=m; int host=T.slot[T.round][2*m]; gamescene_dynasty(T.user,o,host,T.qlen_i,T.diff,T.autop); ts=TS_PLAY; } else { sim_round(1); say("ROUND SIMULATED"); } }
  if(p->pressed&PSP_CTRL_SQUARE){ sim_round(1); say("ROUND SIMULATED"); }
  if(p->pressed&PSP_CTRL_TRIANGLE){ int guard=0; while(!T.done&&guard++<8) sim_round(1); say("TOURNAMENT SIMULATED"); }
  return 0;
}
static const uint32_t WHITE=RGBA(255,255,255,255), GOLD=RGBA(255,214,0,255), GREY=RGBA(170,180,200,255), BLK=RGBA(10,10,10,255);
static void bg(const char *t){ gfx_rect_grad(0,0,480,272,RGBA(10,16,36,255),RGBA(4,6,16,255)); gfx_rect(0,0,480,24,RGBA(0,0,0,200)); gfx_rect(0,24,480,2,RGBA(255,196,0,255)); gfx_text(8,5,GOLD,t); }
static void footer(const char *a){ gfx_rect(0,250,480,22,RGBA(0,0,0,190)); gfx_text(6,254,RGBA(210,210,210,255),a); if(msgT>0){ gfx_rect(0,232,480,16,RGBA(0,50,20,230)); gfx_text(8,233,RGBA(120,255,150,255),msg); } }
static void item(float x,float y,float w,float h,int s,const char *t){ if(s) gfx_rect_grad(x,y,w,h,RGBA(255,196,0,255),RGBA(205,145,0,255)); gfx_text(x+6,y+(h-14)/2,s?BLK:WHITE,t); }
void tourney_draw(void){
  char b[96];
  if(ts==TS_PLAY){ gamescene_draw(); return; }
  if(ts==TS_PICK){ teamselect_draw(); return; }
  if(ts==TS_START){ bg("TOURNAMENT"); const char *it[3]; int n=0; if(hasSave) it[n++]="CONTINUE TOURNAMENT"; it[n++]="NEW TOURNAMENT"; it[n++]="BACK"; for(int i=0;i<n;i++) item(100,70+i*32,280,28,i==sel,it[i]); footer("UP/DOWN select  X choose  O back"); return; }
  if(ts==TS_SETUP){ bg("NEW TOURNAMENT"); const char *rn[4]={"BRACKET SIZE","FIELD","YOUR TEAM","START"}; char v[4][40]; snprintf(v[0],40,"%d TEAMS",SIZES[sizeI]); snprintf(v[1],40,"%s",fieldI?"RANDOM":"TOP SEEDS BY OVERALL"); snprintf(v[2],40,"%s",g_univ[userU].name); v[3][0]=0;
    for(int i=0;i<4;i++){ item(40,50+i*32,400,28,i==sel,rn[i]); if(v[i][0]) gfx_text(430-gfx_text_width(v[i]),50+i*32+7,i==sel?BLK:WHITE,v[i]); } emblem_draw(200,190,40,&g_univ[userU]); footer("UP/DOWN select  L/R change  X choose  O back"); return; }
  if(ts==TS_RESULT){ bg("TOURNAMENT"); gfx_rect(60,70,360,110,RGBA(0,0,0,170)); gfx_text(240-gfx_text_width(res[0])/2,95,WHITE,res[0]); gfx_text(240-gfx_text_width(res[1])/2,125,GOLD,res[1]); footer("X continue"); return; }
  snprintf(b,sizeof b,"TOURNAMENT  -  %s",T.done?"COMPLETE":rndname(T.round)); bg(b); snprintf(b,sizeof b,"< %s >",rndname(view)); gfx_text(8,30,GOLD,b);
  int nm=nmatch(view); int shown=nm>8?8:nm; (void)shown; int mxo=nm>8?nm-8:0; if(scrollOff>mxo) scrollOff=mxo;
  for(int i=scrollOff;i<nm&&i<scrollOff+8;i++){ int row=i-scrollOff; int a=T.slot[view][2*i],c=T.slot[view][2*i+1]; float y=48+row*23; int mine=(a==T.user||c==T.user); gfx_rect(4,y,472,21,mine?RGBA(255,196,0,70):RGBA(255,255,255,i&1?10:20));
    for(int s=0;s<2;s++){ int t=s?c:a; float x=s?250:10; if(t<0){ gfx_text(x,y+4,GREY,"TBD"); continue; } int win=T.played[view][i]&&((s==0)==(T.sa[view][i]>T.sb[view][i])); gfx_rect(x,y+3,5,15,g_univ[t].c1); gfx_text(x+9,y+4,win?GOLD:WHITE,g_univ[t].name);
      if(T.played[view][i]){ snprintf(b,sizeof b,"%d",s?T.sb[view][i]:T.sa[view][i]); gfx_text((s?466:228)-gfx_text_width(b),y+4,win?GOLD:GREY,b); } } }
  if(nm>8){ snprintf(b,sizeof b,"MATCHES %d-%d OF %d  (UP/DOWN scroll)",scrollOff+1,scrollOff+8,nm); gfx_text(8,236,GREY,b); }
  if(T.done){ snprintf(b,sizeof b,"CHAMPION: %s",g_univ[T.champ].name); gfx_rect(0,214,480,18,RGBA(60,40,0,230)); gfx_text(8,216,GOLD,b); }
  int m,o,h; int ug=!T.done&&user_match(&m,&o,&h);
  footer(T.done?"X new tournament  L/R round  O save+exit":ug?"X PLAY  SQ sim rd  TRI sim all  SEL auto  L/R rd":"X sim round  TRI sim all  L/R round  O exit");
  (void)shown;
}
