/* Phase 5 editors: Team Creator, Player Creator, Roster Editor, Uniform Creator, Realignment. Data persists via custom_save(). */
#include <pspctrl.h>
#include <pspgu.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../core/cfd.h"
#include "../gfx/gfx3d.h"
#include "../data/custom.h"
#include "stadium.h"
#include "fb.h"

void teamselect_open(int st,int first,int current); int teamselect_update(const Pad*,int*); void teamselect_draw(void); void emblem_draw(float,float,float,const Univ*);
void kit_defaults(int u,int away,uint32_t col[7]);

enum { M_TEAM,M_PLAYER,M_ROSTER,M_UNI,M_REALIGN };
enum { SC_MENU,SC_PICK,SC_FORM,SC_ROSTER,SC_REALIGN,SC_TEXT,SC_COLOR,SC_CONFIRM };
enum { FK_TEAM,FK_PLAYER,FK_UNI };
enum { F_TEXT,F_NUM,F_COLOR,F_CHOICE,F_ACT };
typedef struct { const char *label; int type; void *ptr; int w,lo,hi,act; const char *(*nm)(int); } Field;
static int mode, sc, fk, ed_u, ed_slot, ed_var, pickFor;     /* pickFor: 0 edit, 1 new-team template */
static int stk[8], nstk; static Field F[16]; static int nF, fsel, ftop;
static int menuSel, rosSel, rosTop; static char msg[64]; static int msgT;
static Player pv; static float pvT; static int pvInit; static Kit pvKit;

static void push(void){ if(nstk<8) stk[nstk++]=sc*4+fk; }
static void pop(void){ if(nstk>0){ int v=stk[--nstk]; sc=v/4; fk=v%4; fsel=0; ftop=0; } }
static void say(const char *s){ snprintf(msg,sizeof msg,"%s",s); msgT=120; }
static int rep(const Pad *p,uint32_t m){ static int hold[16]; int b=0; while(!((m>>b)&1)) b++; int id=b&15; if(p->pressed&m){ hold[id]=0; return 1; } if(p->held&m){ hold[id]++; return hold[id]>14&&(hold[id]%3)==0; } return 0; }
static int getv(const Field *f){ return f->w==1?*(uint8_t*)f->ptr:*(int*)f->ptr; }
static void setv(const Field *f,int v){ if(f->w==1) *(uint8_t*)f->ptr=v; else *(int*)f->ptr=v; }
static void addf(const char *l,int t,void *ptr,int w,int lo,int hi,int act,const char *(*nm)(int)){ Field *f=&F[nF++]; *f=(Field){l,t,ptr,w,lo,hi,act,nm}; }
static const char *conf_nm(int i){ return g_conf[i%g_nconf]; }
static const char *stad_nm(int i){ return stadium_tmpl_name[i&3]; }
static const char *var_nm(int i){ return i?"AWAY":"HOME"; }
static const char *skin_nm(int i){ static const char *n[6]={"LIGHT","FAIR","TAN","BROWN","DARK","DEEP"}; return n[i%6]; }
static const char *sz_nm(int i){ static const char *n[5]={"XS","SMALL","AVERAGE","LARGE","XL"}; return n[i%5]; }

/* ---- modal text / color ---- */
static const char CH[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.'-&";
static char tbuf[32]; static int tlen, tmax, tcur; static Field *tfield;
static void text_open(Field *f){ tfield=f; tmax=f->hi; snprintf(tbuf,sizeof tbuf,"%s",(char*)f->ptr); tlen=strlen(tbuf); tcur=tlen?0:0; sc=SC_TEXT; }
static int chidx(char c){ for(int i=0;CH[i];i++) if(CH[i]==c) return i; return 0; }
static uint32_t *cptr; static int cch; static uint32_t cbak; static int *cdirty; static int cset;
static void color_open(Field *f){ cptr=(uint32_t*)f->ptr; cbak=*cptr; cch=0; sc=SC_COLOR; }
static const uint32_t PAL[16]={0xff1e1e1e,0xffffffff,0xff3c3cc8,0xff1e1e96,0xff2878f0,0xff28c8f0,0xff28aa28,0xff3c6e1e,0xffc88c28,0xff96321e,0xff8c2878,0xff788c96,0xff2850a0,0xffbebebe,0xff4b2d14,0xff5a82c8};

/* ---- forms ---- */
static void build_form(void){
  nF=0; Univ *U=&g_univ[ed_u];
  if(fk==FK_TEAM){
    addf("NAME",F_TEXT,U->name,1,0,24,0,0); addf("MASCOT",F_TEXT,U->mascot,1,0,16,0,0); addf("ABBREVIATION",F_TEXT,U->abbr,1,0,5,0,0);
    addf("CONFERENCE",F_CHOICE,&U->conf,4,0,g_nconf-1,0,conf_nm); addf("PRIMARY COLOR",F_COLOR,&U->c1,4,0,0,0,0); addf("SECONDARY COLOR",F_COLOR,&U->c2,4,0,0,0,0);
    addf("OVERALL",F_NUM,&U->ovr,4,30,99,0,0); addf("STADIUM",F_CHOICE,&U->stad,4,0,3,0,stad_nm);
    addf("UNIFORMS >",F_ACT,0,0,0,0,1,0); addf("ROSTER >",F_ACT,0,0,0,0,2,0); addf("REGENERATE ROSTER FROM OVR",F_ACT,0,0,0,0,3,0); addf("SAVE",F_ACT,0,0,0,0,4,0);
  } else if(fk==FK_PLAYER){
    RPlayer *r=&g_roster[ed_u][ed_slot];
    addf("NAME",F_TEXT,r->name,1,0,12,0,0); addf("NUMBER",F_NUM,&r->num,1,0,99,0,0); addf("OVERALL",F_NUM,&r->ovr,1,35,99,0,0);
    addf("HEIGHT",F_CHOICE,&r->hgt,1,0,4,0,sz_nm); addf("WEIGHT",F_CHOICE,&r->wgt,1,0,4,0,sz_nm); addf("SKIN TONE",F_CHOICE,&r->skin,1,0,5,0,skin_nm);
    addf("RESET TO GENERATED",F_ACT,0,0,0,0,5,0); addf("SAVE",F_ACT,0,0,0,0,4,0);
  } else {
    UniOvr *o=&g_uni[ed_u][ed_var];
    if(!o->set&&!o->col[0]){ kit_defaults(ed_u,ed_var,o->col); }
    addf("VARIANT",F_CHOICE,&ed_var,4,0,1,6,var_nm); addf("HELMET",F_COLOR,&o->col[0],4,0,0,0,0); addf("JERSEY",F_COLOR,&o->col[1],4,0,0,0,0); addf("PANTS",F_COLOR,&o->col[2],4,0,0,0,0);
    addf("NUMBERS",F_COLOR,&o->col[3],4,0,0,0,0); addf("TRIM / GLOVES",F_COLOR,&o->col[4],4,0,0,0,0); addf("SOCKS",F_COLOR,&o->col[5],4,0,0,0,0); addf("FACEMASK",F_COLOR,&o->col[6],4,0,0,0,0);
    addf("RESET TO AUTO",F_ACT,0,0,0,0,7,0); addf("SAVE",F_ACT,0,0,0,0,4,0);
  }
}
static void open_form(int kind){ fk=kind; sc=SC_FORM; fsel=0; ftop=0; build_form(); }
static void preview_update_kit(void){
  Univ *U=&g_univ[ed_u];
  if(fk==FK_UNI||fk==FK_PLAYER||fk==FK_TEAM){
    uint32_t c[7]; int v=(fk==FK_UNI)?ed_var:0; UniOvr *o=&g_uni[ed_u][v];
    if(o->set||o->col[0]) memcpy(c,o->col,sizeof c); else kit_defaults(ed_u,v,c);
    if(fk==FK_TEAM&&!o->set){ kit_defaults(ed_u,0,c); }
    pvKit=(Kit){c[0],c[1],c[2],c[4],c[3],c[5],c[4],c[6],U->name};
  }
}
static void do_action(int a){
  Univ *U=&g_univ[ed_u];
  if(a==1){ push(); ed_var=0; open_form(FK_UNI); }
  else if(a==2){ push(); sc=SC_ROSTER; rosSel=0; rosTop=0; }
  else if(a==3){ roster_gen(ed_u); say("ROSTER REGENERATED"); }
  else if(a==4){ custom_save(); say("SAVED"); }
  else if(a==5){ RPlayer *r=&g_roster[ed_u][ed_slot]; RPlayer keep=*r; roster_gen(ed_u); RPlayer fresh=g_roster[ed_u][ed_slot]; (void)keep; for(int k=0;k<NSLOT;k++) if(k!=ed_slot) g_roster[ed_u][k]=(k==ed_slot)?fresh:g_roster[ed_u][k]; say("PLAYER RESET"); build_form(); }
  else if(a==6){ build_form(); }
  else if(a==7){ g_uni[ed_u][ed_var].set=0; g_uni[ed_u][ed_var].col[0]=0; build_form(); say("UNIFORM RESET TO AUTO"); }
  (void)U;
}

/* ---- public ---- */
void editors_open(int m){
  mode=m; nstk=0; menuSel=0; msg[0]=0; fk=FK_TEAM; pvInit=0;
  StadiumCfg c={0}; c.tmpl=0; c.night=0; c.weather=0; c.colA=c.colB=RGBA(60,60,60,255); strcpy(c.abbrA,"A"); strcpy(c.abbrB,"B"); stadium_configure(&c);
  if(m==M_REALIGN){ sc=SC_REALIGN; } else if(m==M_TEAM) sc=SC_MENU; else { sc=SC_PICK; teamselect_open(2,0,ed_u<g_nuniv?ed_u:0); }
}
static int rcSel,rcTop,rtSel,rtTop,rcol,moving,movDest;     /* realign state */
static int conf_count(int c){ int n=0; for(int i=0;i<g_nuniv;i++) if(g_univ[i].conf==c) n++; return n; }
static int nth_in_conf(int c,int k){ for(int i=0;i<g_nuniv;i++) if(g_univ[i].conf==c&&k--==0) return i; return -1; }
static Field rf;
/* returns 1 when editors should exit to menu */
int editors_update(const Pad *p){
  if(msgT>0) msgT--;
  pvT+=1.f/30;
  if(sc==SC_TEXT){
    if(p->pressed&PSP_CTRL_CIRCLE){ sc=SC_FORM; return 0; }
    if(p->pressed&PSP_CTRL_CROSS){ while(tlen&&tbuf[tlen-1]==' ') tbuf[--tlen]=0; snprintf((char*)tfield->ptr,tmax+1,"%s",tbuf); sc=SC_FORM; build_form(); return 0; }
    if(rep(p,PSP_CTRL_LEFT)&&tcur>0) tcur--; if(rep(p,PSP_CTRL_RIGHT)&&tcur<tmax-1){ tcur++; if(tcur>tlen){ tbuf[tlen++]=' '; tbuf[tlen]=0; } }
    if(tcur>=tlen){ tbuf[tcur]=' '; tlen=tcur+1; tbuf[tlen]=0; }
    int d=0; if(rep(p,PSP_CTRL_UP)) d=1; if(rep(p,PSP_CTRL_DOWN)) d=-1; if(d){ int n=(int)strlen(CH); tbuf[tcur]=CH[(chidx(tbuf[tcur])+n+d)%n]; }
    if(p->pressed&PSP_CTRL_SQUARE){ memmove(tbuf+tcur,tbuf+tcur+1,tlen-tcur); if(tlen>0) tlen--; tbuf[tlen]=0; if(tcur>=tlen&&tcur>0) tcur=tlen-1<0?0:tlen-1; }
    if(p->pressed&PSP_CTRL_TRIANGLE&&tlen<tmax){ memmove(tbuf+tcur+1,tbuf+tcur,tlen-tcur+1); tbuf[tcur]=' '; tlen++; }
    return 0; }
  if(sc==SC_COLOR){
    if(p->pressed&PSP_CTRL_CIRCLE){ *cptr=cbak; sc=SC_FORM; return 0; }
    if(p->pressed&PSP_CTRL_CROSS){ sc=SC_FORM; if(fk==FK_UNI){ g_uni[ed_u][ed_var].set=1; } build_form(); return 0; }
    if(p->pressed&PSP_CTRL_UP) cch=(cch+2)%3; if(p->pressed&PSP_CTRL_DOWN) cch=(cch+1)%3;
    int d=0; if(rep(p,PSP_CTRL_RIGHT)) d=8; if(rep(p,PSP_CTRL_LEFT)) d=-8; if(rep(p,PSP_CTRL_RTRIGGER)) d=32; if(rep(p,PSP_CTRL_LTRIGGER)) d=-32;
    if(d){ int sh=cch*8; int v=(int)((*cptr>>sh)&255)+d; v=v<0?0:v>255?255:v; *cptr=(*cptr&~(255u<<sh))|((uint32_t)v<<sh); }
    if(p->pressed&PSP_CTRL_SQUARE){ static int pi; *cptr=PAL[pi++&15]; }
    return 0; }
  if(sc==SC_MENU){
    if(p->pressed&PSP_CTRL_CIRCLE) return 1;
    if(p->pressed&PSP_CTRL_DOWN) menuSel=(menuSel+1)%3; if(p->pressed&PSP_CTRL_UP) menuSel=(menuSel+2)%3;
    if(p->pressed&PSP_CTRL_CROSS){ audio_play(SFX_BLIP);
      if(menuSel==2){ custom_reset(); extern void teams_load(void); teams_load(); for(int u=0;u<g_nuniv;u++){ roster_gen(u); memset(g_uni[u],0,sizeof g_uni[u]); } say("ALL EDITS RESET TO DEFAULTS"); }
      else { pickFor=(menuSel==0); sc=SC_PICK; push(); sc=SC_PICK; teamselect_open(2,0,ed_u<g_nuniv?ed_u:0); } }
    return 0; }
  if(sc==SC_PICK){
    int o; int r=teamselect_update(p,&o);
    if(r<0){ if(mode==M_TEAM){ nstk=0; sc=SC_MENU; } else return 1; }
    else if(r>0){ ed_u=o;
      if(mode==M_TEAM){ if(pickFor){ Univ t=g_univ[o]; snprintf(t.name,28,"NEW TEAM"); snprintf(t.mascot,20,"Mascots"); snprintf(t.abbr,8,"NEW"); int n=univ_add(&t); if(n<0){ say("SCHOOL LIMIT REACHED"); sc=SC_MENU; return 0; } ed_u=n; say("NEW TEAM CREATED (COPY OF TEMPLATE)"); }
        push(); open_form(FK_TEAM); }
      else if(mode==M_UNI){ ed_var=0; push(); open_form(FK_UNI); }
      else { push(); sc=SC_ROSTER; rosSel=0; rosTop=0; } }
    return 0; }
  if(sc==SC_ROSTER){
    if(p->pressed&PSP_CTRL_CIRCLE){ if(nstk) pop(); else sc=SC_PICK; if(sc==SC_PICK) teamselect_open(2,0,ed_u); return 0; }
    if(rep(p,PSP_CTRL_DOWN)) rosSel=(rosSel+1)%NSLOT; if(rep(p,PSP_CTRL_UP)) rosSel=(rosSel+NSLOT-1)%NSLOT;
    if(rosSel<rosTop) rosTop=rosSel; if(rosSel>rosTop+9) rosTop=rosSel-9;
    if(p->pressed&PSP_CTRL_CROSS){ ed_slot=rosSel; if(mode==M_PLAYER&&!g_roster[ed_u][ed_slot].custom){ RPlayer *r=&g_roster[ed_u][ed_slot]; snprintf(r->name,14,"NEW PLAYER"); r->ovr=60; r->custom=1; } push(); open_form(FK_PLAYER); }
    return 0; }
  if(sc==SC_REALIGN){
    if(p->pressed&PSP_CTRL_CIRCLE){ if(moving){ moving=0; return 0; } custom_save(); return 1; }
    if(moving){
      if(p->pressed&PSP_CTRL_RIGHT) movDest=(movDest+1)%g_nconf; if(p->pressed&PSP_CTRL_LEFT) movDest=(movDest+g_nconf-1)%g_nconf;
      if(p->pressed&PSP_CTRL_CROSS){ int u=nth_in_conf(rcSel,rtSel); if(u>=0){ g_univ[u].conf=movDest; custom_save(); say("TEAM MOVED"); } moving=0; if(rtSel>=conf_count(rcSel)) rtSel=conf_count(rcSel)?conf_count(rcSel)-1:0; }
      return 0; }
    if(rcol==0){
      if(p->pressed&PSP_CTRL_DOWN){ rcSel=(rcSel+1)%g_nconf; rtSel=0; rtTop=0; } if(p->pressed&PSP_CTRL_UP){ rcSel=(rcSel+g_nconf-1)%g_nconf; rtSel=0; rtTop=0; }
      if(p->pressed&PSP_CTRL_RIGHT&&conf_count(rcSel)) rcol=1;
      if(p->pressed&PSP_CTRL_SQUARE){ if(g_nconf<MAX_CONF){ snprintf(g_conf[g_nconf],24,"NEW CONFERENCE"); rcSel=g_nconf++; custom_save(); say("CONFERENCE ADDED"); } }
      if(p->pressed&PSP_CTRL_CROSS){ rf=(Field){"",F_TEXT,g_conf[rcSel],1,0,20,0,0}; text_open(&rf); }
    } else {
      int n=conf_count(rcSel); if(p->pressed&PSP_CTRL_LEFT) rcol=0;
      if(rep(p,PSP_CTRL_DOWN)&&n) rtSel=(rtSel+1)%n; if(rep(p,PSP_CTRL_UP)&&n) rtSel=(rtSel+n-1)%n;
      if(rtSel<rtTop) rtTop=rtSel; if(rtSel>rtTop+10) rtTop=rtSel-10;
      if(p->pressed&PSP_CTRL_CROSS&&n){ moving=1; movDest=rcSel; }
    }
    return 0; }
  /* SC_FORM */
  if(p->pressed&PSP_CTRL_CIRCLE){ custom_save(); if(nstk) pop(); else sc=SC_MENU; if(sc==SC_PICK) teamselect_open(2,0,ed_u); if(sc==SC_FORM) build_form(); return 0; }
  if(rep(p,PSP_CTRL_DOWN)) fsel=(fsel+1)%nF; if(rep(p,PSP_CTRL_UP)) fsel=(fsel+nF-1)%nF;
  if(fsel<ftop) ftop=fsel; if(fsel>ftop+9) ftop=fsel-9;
  Field *f=&F[fsel]; int d=0; if(rep(p,PSP_CTRL_RIGHT)) d=1; if(rep(p,PSP_CTRL_LEFT)) d=-1;
  if(f->type==F_NUM&&d){ int big=(p->held&PSP_CTRL_RTRIGGER)?5:1; int v=getv(f)+d*big; if(v<f->lo) v=f->lo; if(v>f->hi) v=f->hi; setv(f,v); }
  if(f->type==F_CHOICE&&d){ int n=f->hi-f->lo+1; int v=getv(f)+d; v=f->lo+((v-f->lo)%n+n)%n; setv(f,v); if(f->act==6) build_form(); }
  if(p->pressed&PSP_CTRL_CROSS){ if(f->type==F_TEXT) text_open(f); else if(f->type==F_COLOR) color_open(f); else if(f->type==F_ACT) do_action(f->act); }
  return 0;
}

/* ---- drawing ---- */
static void ground(void){
  G3V v[4]; uint32_t g=RGBA(26,92,40,255); v[0]=(G3V){g,-14,0,-14}; v[1]=(G3V){g,14,0,-14}; v[2]=(G3V){g,-14,0,14}; v[3]=(G3V){g,14,0,14}; g3_prim(GU_TRIANGLE_STRIP,v,4);
}
static void preview(float ox){
  stadium_draw_sky(); static Cam cam; cam=(Cam){{0.0f,1.5f,7.2f},{ox*1.7f,0.95f,0},30};
  g3_begin(&cam); ground();
  if(!pvInit){ player_init(&pv,SC_ROSTER==sc||fk==FK_PLAYER?SLOT_ROLE[ed_slot]:R_QB,12,0,0,0,0,7); pvInit=1; }
  Role ro=(fk==FK_PLAYER)?SLOT_ROLE[ed_slot]:(fk==FK_UNI?R_WR:R_QB);
  player_init(&pv,ro,12,0,0,0,0.6f+pvT*0.8f,7); pv.face=0.6f+pvT*0.8f; 
  if(fk==FK_PLAYER){ RPlayer *r=&g_roster[ed_u][ed_slot]; pv.number=r->num; pv.hs*=0.94f+0.03f*r->hgt; pv.ws*=0.88f+0.06f*r->wgt; pv.ds*=0.9f+0.05f*r->wgt; static const uint32_t SK[6]={0xff8cb8e8,0xff6f9ad0,0xff4f7ab0,0xff3a5c8c,0xff2a4468,0xff1d2f4a}; pv.skin=SK[r->skin%6]; }
  preview_update_kit(); pv.number=(fk==FK_PLAYER)?g_roster[ed_u][ed_slot].num:12;
  player_draw_shadow(&pv,0.5f); player_draw(&pv,&pvKit); g3_end(); sceGuEnable(GU_BLEND);
}
static void bar(const char *t){ gfx_rect(0,0,480,24,RGBA(0,0,0,200)); gfx_rect(0,24,480,2,RGBA(255,196,0,255)); gfx_text(8,5,RGBA(255,214,0,255),t); }
static void footer(const char *a){ gfx_rect(0,250,480,22,RGBA(0,0,0,190)); gfx_text(6,254,RGBA(210,210,210,255),a); if(msgT>0){ gfx_rect(0,232,480,16,RGBA(0,50,20,230)); gfx_text(8,233,RGBA(120,255,150,255),msg); } }
static void fmtval(const Field *f,char *b,int n){
  b[0]=0; if(f->type==F_TEXT) snprintf(b,n,"%s",(char*)f->ptr); else if(f->type==F_NUM) snprintf(b,n,"%d",getv(f)); else if(f->type==F_CHOICE) snprintf(b,n,"%s",f->nm(getv(f)));
}
void editors_draw(void){
  if(sc==SC_PICK){ teamselect_draw(); return; }
  if(sc==SC_MENU){
    gfx_rect_grad(0,0,480,272,RGBA(10,16,36,255),RGBA(4,6,16,255)); bar("TEAM CREATOR");
    const char *it[3]={"NEW TEAM (COPY A TEMPLATE)","EDIT EXISTING TEAM","RESET ALL EDITS TO DEFAULTS"};
    for(int i=0;i<3;i++){ float y=60+i*30; if(i==menuSel) gfx_rect_grad(60,y,360,26,RGBA(255,196,0,255),RGBA(205,145,0,255)); gfx_text(76,y+6,i==menuSel?RGBA(10,10,10,255):RGBA(235,235,235,255),it[i]); }
    char b[64]; snprintf(b,sizeof b,"%d schools  %d conferences  %s",g_nuniv,g_nconf,g_custom_loaded?"(saved edits loaded)":"(defaults)"); gfx_text(60,170,RGBA(170,180,200,255),b);
    footer("UP/DOWN select  X choose  O back"); return; }
  if(sc==SC_REALIGN||(sc==SC_TEXT&&mode==M_REALIGN)){
    gfx_rect_grad(0,0,480,272,RGBA(10,16,36,255),RGBA(4,6,16,255)); bar("REALIGNMENT");
    for(int i=0;i<g_nconf&&i<MAX_CONF;i++){ float y=30+i*13.5f; int s=(i==rcSel); if(s) gfx_rect(4,y,176,13,rcol==0?RGBA(255,196,0,255):RGBA(150,120,30,255)); if(moving&&i==movDest) gfx_rect(4,y,176,13,RGBA(80,200,255,255));
      char b[48]; snprintf(b,sizeof b,"%s",g_conf[i]); gfx_text(8,y-1,(s||(moving&&i==movDest))?RGBA(10,10,10,255):RGBA(230,230,230,255),b); snprintf(b,sizeof b,"%d",conf_count(i)); gfx_text(176-gfx_text_width(b),y-1,(s||(moving&&i==movDest))?RGBA(10,10,10,255):RGBA(150,160,180,255),b); }
    int n=conf_count(rcSel); gfx_rect(188,30,288,216,RGBA(0,0,0,150));
    for(int r=0;r<11;r++){ int k=rtTop+r; if(k>=n) break; int u=nth_in_conf(rcSel,k); float y=32+r*19; int s=(rcol==1&&k==rtSel); if(s) gfx_rect(190,y,284,18,RGBA(255,196,0,255)); gfx_rect(192,y+2,6,14,g_univ[u].c1); gfx_rect(198,y+2,3,14,g_univ[u].c2); gfx_text(206,y+2,s?RGBA(10,10,10,255):RGBA(235,235,235,255),g_univ[u].name); }
    if(moving){ char b[96]; snprintf(b,sizeof b,"MOVE %s TO: < %s >  (X confirm, O cancel)",g_univ[nth_in_conf(rcSel,rtSel)].name,g_conf[movDest]); gfx_rect(0,226,480,22,RGBA(0,40,70,235)); gfx_text(8,230,RGBA(255,255,255,255),b); }
    footer(rcol==0?"UP/DN conf  RIGHT teams  X rename  SQ new  O exit":"UP/DN team  X move  LEFT back  O exit");
  } else if(sc==SC_ROSTER||(sc==SC_TEXT&&0)){
    preview(-1.4f); bar(""); char b[64]; snprintf(b,sizeof b,"%s ROSTER (%s)",g_univ[ed_u].name,mode==M_PLAYER?"PLAYER CREATOR":"EDITOR"); gfx_text(8,5,RGBA(255,214,0,255),b);
    gfx_rect(4,28,300,222,RGBA(0,0,0,180));
    for(int r=0;r<10;r++){ int k=rosTop+r; if(k>=NSLOT) break; RPlayer *pl=&g_roster[ed_u][k]; float y=30+r*21.5f; int s=k==rosSel; if(s) gfx_rect(6,y,296,20,RGBA(255,196,0,255));
      uint32_t c=s?RGBA(10,10,10,255):RGBA(235,235,235,255); gfx_text(10,y+3,c,role_name[SLOT_ROLE[k]]); snprintf(b,sizeof b,"#%d",pl->num); gfx_text(46,y+3,c,b); gfx_text(86,y+3,c,pl->name); snprintf(b,sizeof b,"%d",pl->ovr); gfx_text(298-gfx_text_width(b),y+3,c,b); if(pl->custom) gfx_text(250,y+3,c,"*"); }
    { fk=FK_PLAYER; int sv=ed_slot; ed_slot=rosSel; /* preview for highlighted slot */ ed_slot=sv; }
    footer("UP/DOWN select  X edit player  O back   (* = custom player)");
  } else {
    int pk=fk; if(fk==FK_PLAYER){} preview(-1.55f); bar(fk==FK_TEAM?"TEAM CREATOR":fk==FK_PLAYER?"PLAYER EDITOR":"UNIFORM CREATOR");
    gfx_rect(4,28,300,222,RGBA(0,0,0,180));
    for(int r=0;r<10;r++){ int k=ftop+r; if(k>=nF) break; Field *f=&F[k]; float y=30+r*21.5f; int s=k==fsel; if(s) gfx_rect(6,y,296,20,RGBA(255,196,0,255));
      uint32_t c=s?RGBA(10,10,10,255):RGBA(235,235,235,255); gfx_text(10,y+3,c,f->label);
      if(f->type==F_COLOR){ uint32_t cc=*(uint32_t*)f->ptr; gfx_rect(240,y+3,56,14,RGBA(255,255,255,255)); gfx_rect(241,y+4,54,12,cc); }
      else if(f->type!=F_ACT){ char b[48]; fmtval(f,b,48); int w=gfx_text_width(b); gfx_text(296-w,y+3,c,b); } }
    if(fk==FK_TEAM) emblem_draw(330,160,48,&g_univ[ed_u]);
    if(fk==FK_UNI){ gfx_text(330,32,RGBA(255,255,255,255),g_univ[ed_u].abbr); }
    char b[64]; if(fk==FK_PLAYER){ snprintf(b,sizeof b,"%s #%d %s",role_name[SLOT_ROLE[ed_slot]],g_roster[ed_u][ed_slot].num,g_univ[ed_u].name); gfx_text(310,32,RGBA(255,214,0,255),b); }
    footer(F[fsel].type==F_NUM?"LEFT/RIGHT change (hold R = x5)  O back (auto-saves)":F[fsel].type==F_CHOICE?"LEFT/RIGHT change  O back (auto-saves)":"X edit/choose  UP/DOWN select  O back (auto-saves)");
    (void)pk;
  }
  if(sc==SC_TEXT){
    gfx_rect(0,0,480,272,RGBA(0,0,0,150)); gfx_rect(60,90,360,90,RGBA(14,20,40,250)); gfx_rect(60,90,360,3,RGBA(255,196,0,255)); gfx_text(72,98,RGBA(255,214,0,255),"ENTER TEXT");
    int x=72; for(int i=0;i<tlen||i<=tcur;i++){ char s[2]={i<tlen?tbuf[i]:' ',0}; int w=gfx_text_width(s); if(i==tcur) gfx_rect(x-1,118,w+2,18,RGBA(255,196,0,255)); gfx_text(x,119,i==tcur?RGBA(10,10,10,255):RGBA(255,255,255,255),s); x+=w; if(x>400) break; }
    gfx_text(72,150,RGBA(180,190,210,255),"UP/DN char  L/R move  SQ delete  TRI insert"); gfx_text(72,164,RGBA(180,190,210,255),"X accept   O cancel");
  }
  if(sc==SC_COLOR){
    gfx_rect(0,0,480,272,RGBA(0,0,0,120)); gfx_rect(230,60,240,150,RGBA(14,20,40,250)); gfx_rect(230,60,240,3,RGBA(255,196,0,255)); gfx_text(240,68,RGBA(255,214,0,255),"COLOR");
    const char *cn[3]={"R","G","B"}; for(int i=0;i<3;i++){ int v=(int)((*cptr>>(i*8))&255); float y=92+i*24; gfx_text(240,y,i==cch?RGBA(255,214,0,255):RGBA(230,230,230,255),cn[i]); gfx_rect(260,y+2,150,10,RGBA(255,255,255,40)); gfx_rect(260,y+2,150.f*v/255,10,i==cch?RGBA(255,196,0,255):RGBA(180,180,200,255)); char b[8]; snprintf(b,8,"%d",v); gfx_text(416,y,RGBA(255,255,255,255),b); }
    gfx_rect(240,168,60,30,RGBA(255,255,255,255)); gfx_rect(242,170,56,26,*cptr); gfx_text(306,170,RGBA(180,190,210,255),"U/D chan  L/R 8"); gfx_text(306,184,RGBA(180,190,210,255),"LT/RT 32  SQ pal"); gfx_text(306,198,RGBA(180,190,210,255),"X ok  O cancel");
  }
}
