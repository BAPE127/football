#include <stdio.h>
#include <string.h>
#include <math.h>
#include "fb.h"

const char *ordinal(int n){ static const char *o[]={"0th","1st","2nd","3rd","4th"}; return (n>=0&&n<=4)?o[n]:"?"; }
void fmt_spot(const Game *g,char *b,int n){ float yl=x_to_yl(g->los,g->poss); int y=(int)(yl+0.5f); if(y==50) snprintf(b,n,"50"); else if(y<50) snprintf(b,n,"OWN %d",y); else snprintf(b,n,"OPP %d",100-y); }
static void first_and_ten(Game *g){ g->down=1; float yl=x_to_yl(g->los,g->poss); g->ytg=(100-yl<10)?100-yl:10; g->fdx=g->los+team_dir(g->poss)*g->ytg; }
static void set_ball(Game *g,int poss,float x){ g->poss=poss; g->los=x; first_and_ten(g); }
void rules_new(Game *g,int q,int kick){ memset(g,0,sizeof *g); g->quarter=1; g->qlen=q; g->clock=900; g->poss=kick; g->kick0=kick; g->down=1; g->ytg=10; }
void rules_setup_ot(Game *g){
  g->ot_possession_open=1; int t=g->ot_first; g->poss=t;                /* ball at opponent's 25 */
  g->los=yl_to_x(75,t); first_and_ten(g); g->two_only=(g->ot>=3); g->clock_run=0;
}
static int lead(const Game*g){ return g->score[0]-g->score[1]; }

/* end of an OT possession: decide winner or continue */
static Next ot_possession_end(Game *g){
  Next n={NS_SCRIM,0,"",0}; g->ot_poss++; g->ot_possession_open=0;
  if(g->ot_poss%2==0){ if(g->score[0]!=g->score[1]){ g->over=1; n.stage=NS_OVER; return n; }
    g->ot++; g->ot_first^=1; snprintf(n.msg,sizeof n.msg,"OVERTIME %d",g->ot); }
  else { g->poss=g->ot_first^1; }
  /* next possession */
  g->ot_possession_open=1; int t=(g->ot_poss%2==0)?g->ot_first:(g->ot_first^1); g->poss=t; g->los=yl_to_x(75,t); first_and_ten(g); g->two_only=(g->ot>=3);
  n.team=t; return n;
}
static Next after_quarter_check(Game *g,Next n){
  /* called when stage is a scrimmage/kickoff continuation and the clock is 0 */
  if(g->ot||g->clock>0.01f) return n;
  n.quarter_ended=1;
  if(g->quarter==2){ g->quarter=3; g->clock=900; n.stage=NS_KICKOFF; n.team=g->kick0^1; snprintf(n.msg,sizeof n.msg,"HALFTIME"); g->clock_run=0; }
  else if(g->quarter==4){
    if(g->score[0]==g->score[1]){ g->ot=1; g->ot_first=g->kick0^1; g->ot_poss=0; rules_setup_ot(g); n.stage=NS_SCRIM; n.team=g->poss; snprintf(n.msg,sizeof n.msg,"OVERTIME"); }
    else { g->over=1; n.stage=NS_OVER; }
  } else { g->quarter++; g->clock=900; }
  return n;
}
Next rules_apply(Game *g,const Outcome *o,PlayType pt){
  Next n={NS_SCRIM,g->poss,"",0}; int off=g->poss, def=off^1, dir=team_dir(off);
  TeamStats *so=&g->st[off], *sd=&g->st[def];
  g->last_play_clock_stop=0; int stop=0;
  if(pt==PT_RUN||pt==PT_PASS||pt==PT_KNEEL||pt==PT_SPIKE) so->plays++;
  switch(o->kind){
  case PO_PENALTY: {
    stop=1; so->plays+=0; g->st[o->pen_team].pen++; g->st[o->pen_team].penyds+=o->pen_yds;
    int pen_on_off=(o->pen_team==off); float yds=o->pen_yds;
    if(pen_on_off){ float d=x_to_yl(g->los,off); if(yds>d/2) yds=d/2; g->los-=dir*yds; g->ytg+=yds; g->fdx=g->los+dir*g->ytg; if(!o->pen_declined_play){} }
    else { float d=100-x_to_yl(g->los,off); if(yds>d/2) yds=d/2; g->los+=dir*yds; g->ytg-=yds; if(o->pen_auto_first||g->ytg<=0){ first_and_ten(g); so->first++; } else g->fdx=g->los+dir*g->ytg; }
    if(o->spotX!=0&&o->pen_type==4){ /* DPI: spot foul */ g->los=o->spotX; first_and_ten(g); so->first++; }
    snprintf(n.msg,sizeof n.msg,"%s",o->desc); n.stage=NS_SCRIM; n.team=g->poss; g->clock_run=0; return after_quarter_check(g,n); }
  case PO_INCOMPLETE: stop=1; g->down++; so->pass+=0; goto downs;
  case PO_SCRIM: {
    float gain=dir*(o->spotX-g->los); g->st[o->turnover?def:off].rush+=0;
    if(o->turnover){ stop=1; so->to++;
      set_ball(g,def,o->spotX); snprintf(n.msg,sizeof n.msg,"TURNOVER"); n.team=def; if(g->ot) { Next m=ot_possession_end(g); if(m.stage==NS_OVER) return m; m.team=g->poss; snprintf(m.msg,sizeof m.msg,"TURNOVER"); return m; }
      g->clock_run=0; return after_quarter_check(g,n); }
    if(o->is_pass) so->pass+=(int)gain; else so->rush+=(int)gain;
    /* safety: offense tackled in own end zone */
    if(x_to_yl(o->spotX,off)<=0.0f){ g->score[def]+=2; n.stage=NS_FREEKICK; n.team=off; snprintf(n.msg,sizeof n.msg,"SAFETY"); stop=1; g->clock_run=0; if(g->ot){ g->over=1; n.stage=NS_OVER; return n; } return after_quarter_check(g,n); }
    g->los=o->spotX; if(o->oob) stop=1;
    if(dir*(g->los-g->fdx)>=0){ so->first++; first_and_ten(g); }
    else { g->ytg=dir*(g->fdx-g->los); g->down++; goto downs_nodown; }
    goto done; }
  case PO_TD: {
    int t=o->td_team; g->score[t]+=6; g->st[t].tds++; stop=1; snprintf(n.msg,sizeof n.msg,"TOUCHDOWN");
    if(o->turnover && t!=off){ /* defensive TD */ if(g->ot){ g->over=1; n.stage=NS_OVER; return n; } so->to++; }
    if(pt==PT_RUN||pt==PT_PASS){ float gain=dir*(o->spotX-g->los); if(t==off){ if(o->is_pass) so->pass+=(int)gain; else so->rush+=(int)gain; } }
    if(g->quarter==4&&!g->ot&&g->clock<=0.01f&&fabsf((float)lead(g))>2){ g->over=1; n.stage=NS_OVER; return n; }
    n.stage=NS_XP; n.team=t; g->xp_team=t; g->clock_run=0; return n; }
  case PO_TURNOVER_TD: break;
  case PO_XP_GOOD: g->score[g->xp_team]+=1; goto after_conv;
  case PO_2PT_GOOD: g->score[g->xp_team]+=2; goto after_conv;
  case PO_XP_MISS: case PO_2PT_FAIL: goto after_conv;
  case PO_FG_GOOD: g->score[off]+=3; g->st[off].fgs++; stop=1; snprintf(n.msg,sizeof n.msg,"FIELD GOAL IS GOOD"); n.stage=NS_KICKOFF; n.team=off; g->clock_run=0;
    if(g->ot){ Next m=ot_possession_end(g); if(m.stage==NS_OVER) return m; snprintf(m.msg,sizeof m.msg,"FIELD GOAL IS GOOD"); return m; }
    return after_quarter_check(g,n);
  case PO_FG_MISS: { stop=1; float yl=x_to_yl(g->los,off)-7; float dyl=100-yl; if(dyl<20) dyl=20; set_ball(g,def,yl_to_x(dyl,def)); n.team=def; snprintf(n.msg,sizeof n.msg,"FIELD GOAL NO GOOD"); g->clock_run=0;
    if(g->ot){ Next m=ot_possession_end(g); if(m.stage==NS_OVER) return m; snprintf(m.msg,sizeof m.msg,"FIELD GOAL NO GOOD"); return m; }
    return after_quarter_check(g,n); }
  case PO_PUNT: { stop=1; set_ball(g,def,o->spotX); g->clock_run=0; n.team=def; snprintf(n.msg,sizeof n.msg,"%s",o->desc); return after_quarter_check(g,n); }
  case PO_KICKOFF: { stop=1; if(o->retained){ set_ball(g,off,o->spotX); n.team=off; } else set_ball(g,def,o->spotX); g->clock_run=0; if(!o->retained) n.team=def; snprintf(n.msg,sizeof n.msg,"%s",o->desc); return after_quarter_check(g,n); }
  case PO_SAFETY: g->score[o->td_team]+=2; n.stage=NS_FREEKICK; n.team=off; stop=1; g->clock_run=0; snprintf(n.msg,sizeof n.msg,"SAFETY"); return after_quarter_check(g,n);
  default: break; }
  goto done;
downs:
downs_nodown:
  if(o->kind==PO_INCOMPLETE){ g->ytg=dir*(g->fdx-g->los); }
  if(g->down>4){ stop=1; sd->to+=0; g->st[off].to+=0; set_ball(g,def,g->los); n.team=def; snprintf(n.msg,sizeof n.msg,"TURNOVER ON DOWNS"); g->clock_run=0;
    if(g->ot){ Next m=ot_possession_end(g); if(m.stage==NS_OVER) return m; snprintf(m.msg,sizeof m.msg,"TURNOVER ON DOWNS"); return m; }
    return after_quarter_check(g,n); }
done:
  g->clock_run=!stop; n.stage=NS_SCRIM; n.team=g->poss;
  if(pt==PT_KNEEL){ g->clock_run=1; }
  return after_quarter_check(g,n);
after_conv: {
  int t=g->xp_team; (void)t; g->clock_run=0;
  if(g->ot){ Next m=ot_possession_end(g); if(m.stage==NS_OVER) return m; return m; }
  n.stage=NS_KICKOFF; n.team=g->xp_team; snprintf(n.msg,sizeof n.msg,"%s",o->kind==PO_XP_GOOD?"EXTRA POINT GOOD":o->kind==PO_2PT_GOOD?"TWO-POINT GOOD":"CONVERSION FAILED");
  if(g->quarter==4&&!g->ot&&g->clock<=0.01f){ if(g->score[0]!=g->score[1]){ g->over=1; n.stage=NS_OVER; return n; } }
  return after_quarter_check(g,n); }
}

Next rules_clock_expired(Game *g){ Next n={NS_SCRIM,g->poss,"",0}; return after_quarter_check(g,n); }
