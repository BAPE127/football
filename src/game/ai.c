/* CPU play-calling: offense, defense, conversion and kickoff decisions. */
#include <stdlib.h>
#include "fb.h"
static unsigned rs=987654321u;
static float R(void){ rs=rs*1664525u+1013904223u; return ((rs>>8)&0xffff)/65535.f; }
void ai_seed(unsigned s){ rs=s*2654435761u+1; }
static int pick(const int *ids,const float *w,int n){ float t=0; for(int i=0;i<n;i++) t+=w[i]; float r=R()*t; for(int i=0;i<n;i++){ if(r<w[i]) return ids[i]; r-=w[i]; } return ids[n-1]; }
enum { P_SLANT,P_GO,P_FLOOD,P_MESH,P_POSTCURL,P_PA,P_SCREEN,P_INSIDE,P_OUTSIDE,P_DRAW,P_SNEAK,P_PUNT,P_FG,P_KNEEL,P_SPIKE };
OCall ai_call_offense(const Game *g,int team){
  OCall c={P_INSIDE,0}; float yl=x_to_yl(g->los,team); int diff=g->score[team]-g->score[team^1]; float clock=g->clock; int q=g->quarter;
  int late=(!g->ot&&(q==4)&&clock<150); int endHalf=(!g->ot&&(q==2||q==4)&&clock<25);
  float fgd=100-yl+17;
  int ot=g->ot;
  /* clock killing */
  if(late&&diff>0&&g->down<=3&&clock<100&&!ot){ c.play=P_KNEEL; c.form=0; return c; }
  if(g->down==4){
    int fgRange=(fgd<=54); int goLate=(late&&diff<0&&(clock<110));
    if(g->ytg<=2.5f&&yl>=45&&(goLate||yl>=92||R()<0.35f)) goto offplay;
    if(fgRange&&!goLate){ c.play=P_FG; return c; }
    if(goLate&&!(fgRange&&diff>=-3)) goto offplay;
    if(fgRange){ c.play=P_FG; return c; }
    if(yl<55&&!ot){ c.play=P_PUNT; return c; }
    if(ot&&fgRange){ c.play=P_FG; return c; }
    goto offplay;
  }
  if(endHalf&&fgd<=54&&g->down>=1&&clock<10){ c.play=P_FG; return c; }
offplay: ;
  float pp=0.46f; if(g->down>=3&&g->ytg>=7) pp=0.88f; else if(g->down>=2&&g->ytg>=8) pp=0.72f; else if(g->ytg<=2.5f) pp=0.30f; if(yl>=96) pp=0.25f;
  if(late&&diff<0) pp=0.9f; if(late&&diff>0) pp=0.12f; if(g->down==4&&g->ytg>5) pp=0.9f;
  if(R()<pp){
    static const int ids[]={P_SLANT,P_GO,P_FLOOD,P_MESH,P_POSTCURL,P_PA,P_SCREEN};
    float w[7]; if(g->ytg>=9){ float t[7]={1,2.2f,2.4f,1.4f,2.2f,1.2f,0.5f}; for(int i=0;i<7;i++) w[i]=t[i]; } else if(g->ytg<=4){ float t[7]={2.4f,0.8f,1.2f,2.4f,1.0f,1.4f,0.6f}; for(int i=0;i<7;i++) w[i]=t[i]; } else { float t[7]={1.6f,1.2f,1.8f,1.8f,1.6f,1.2f,0.7f}; for(int i=0;i<7;i++) w[i]=t[i]; }
    c.play=pick(ids,w,7); int forms[]={0,3,4,0,4}; c.form=forms[(int)(R()*5)%5];
    if(yl>=94) c.form=0;
  } else {
    static const int ids[]={P_INSIDE,P_OUTSIDE,P_DRAW,P_SNEAK}; float w[4]={3,2,1.2f,0}; if(g->ytg<=1.5f) w[3]=2.2f; if(g->ytg>=6) { w[2]=2; w[3]=0; }
    c.play=pick(ids,w,4); int forms[]={1,2,3,2,1}; c.form=forms[(int)(R()*5)%5];
  }
  return c;
}
DCall ai_call_defense(const Game *g,int defTeam){
  DCall d={0,2}; int off=defTeam^1; (void)off; float yl=x_to_yl(g->los,g->poss); float r=R();
  if(g->down>=3&&g->ytg>=8) d.form=(r<0.5f)?2:3; else if(g->ytg<=2.5f||yl>=92) d.form=(r<0.5f)?0:1; else d.form=(int)(R()*3)%3==2?2:(R()<0.5f?0:1);
  float b=(g->down>=3)?0.28f:0.16f; r=R();
  if(r<b) d.scheme=DS_BLITZ; else if(r<b+0.30f) d.scheme=DS_COVER3; else if(r<b+0.52f) d.scheme=DS_COVER2; else d.scheme=DS_MAN;
  if(yl>=92&&R()<0.5f) d.scheme=DS_MAN;
  return d;
}
int ai_go_for_two(const Game *g,int team){
  if(g->two_only) return 1; int diff=g->score[team]-g->score[team^1]; if(g->ot) return 0;
  if(diff==-2) return 1; if(diff==1&&g->quarter==4) return 1; if((diff==-5||diff==5||diff==-12)&&g->quarter==4&&g->clock<500) return 1; return 0; }
int ai_onside(const Game *g,int team){ int diff=g->score[team]-g->score[team^1]; return (!g->ot&&g->quarter==4&&g->clock<90&&diff<0&&diff>=-8)?1:0; }
