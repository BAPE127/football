/* Rosters, uniform overrides and user edits (teams/conferences) + simple persistence file on the memory stick. */
#include <stdio.h>
#include <string.h>
#include <pspiofilemgr.h>
#include "custom.h"
#include "../core/cfd.h"
const Role SLOT_ROLE[NSLOT]={R_QB,R_RB,R_FB,R_WR,R_WR,R_WR,R_TE,R_OL,R_OL,R_OL,R_OL,R_OL,R_DL,R_DL,R_DL,R_DL,R_LB,R_LB,R_LB,R_CB,R_CB,R_CB,R_S,R_S,R_K};
RPlayer g_roster[MAX_UNIV][NSLOT]; UniOvr g_uni[MAX_UNIV][2]; int g_custom_loaded;
static const char *SUR[]={"Johnson","Williams","Brown","Davis","Miller","Wilson","Moore","Taylor","Anderson","Thomas","Jackson","White","Harris","Martin","Thompson","Garcia","Martinez","Robinson","Clark","Lewis","Lee","Walker","Hall","Allen","Young","King","Wright","Scott","Green","Baker","Adams","Nelson","Hill","Campbell","Mitchell","Carter","Roberts","Turner","Phillips","Evans","Parker","Collins","Edwards","Stewart","Morris","Murphy","Cook","Rogers","Morgan","Cooper","Reed","Bailey","Bell","Kelly","Howard","Ward","Cox","Diaz","Richardson","Wood","Watson"};
#define NSUR (int)(sizeof SUR/sizeof *SUR)
int sur_count(void){ return NSUR; }
const char *sur_name(int i){ return SUR[((i%NSUR)+NSUR)%NSUR]; }
void rname(char *dst,unsigned r){ snprintf(dst,14,"%c. %.10s",'A'+(r>>8)%26,SUR[(r>>3)%NSUR]); }
static const int NUMLO[R_COUNT]={1,20,40,80,84,60,90,50,20,30,90};
void roster_gen(int u){
  unsigned r=(unsigned)u*2654435761u+12345u; Univ *U=&g_univ[u]; int cnt[R_COUNT]={0};
  for(int k=0;k<NSLOT;k++){
    r=r*1664525u+1013904223u; unsigned a=r>>8; r=r*1664525u+1013904223u; unsigned b=r>>8; r=r*1664525u+1013904223u; unsigned c=r>>8; r=r*1664525u+1013904223u; unsigned d=r>>8;
    RPlayer *p=&g_roster[u][k]; memset(p,0,sizeof *p); Role ro=SLOT_ROLE[k];
    snprintf(p->name,14,"%c. %.10s",'A'+a%26,SUR[b%NSUR]); p->num=NUMLO[ro]+cnt[ro]*3+c%3; cnt[ro]++; if(p->num>99) p->num=99;
    int o=U->ovr+(int)(d%13)-6; p->ovr=o<35?35:o>99?99:o; p->hgt=2; p->wgt=2; p->skin=(d>>4)%6; if((d>>4)%6>4) p->skin=2;
  }
}
int roster_slot(Role r,int nth){ int n=0,last=0; for(int k=0;k<NSLOT;k++) if(SLOT_ROLE[k]==r){ last=k; if(n==nth) return k; n++; } return last; }
int univ_add(const Univ *t){ if(g_nuniv>=MAX_UNIV) return -1; int i=g_nuniv++; g_univ[i]=*t; roster_gen(i); memset(g_uni[i],0,sizeof g_uni[i]); return i; }

#define SAVEDIR "ms0:/PSP/SAVEDATA/CFDCUSTOM"
#define SAVEFILE SAVEDIR "/CUSTOM.DAT"
#define MAGIC 0x43464435u
#define VER 1
int custom_save(void){
  sceIoMkdir("ms0:/PSP",0777); sceIoMkdir("ms0:/PSP/SAVEDATA",0777); sceIoMkdir(SAVEDIR,0777);
  FILE *f=fopen(SAVEFILE,"wb"); if(!f){ printf("[CUSTOM] save FAILED\n"); return 0; }
  uint32_t h[4]={MAGIC,VER,(uint32_t)g_nuniv,(uint32_t)g_nconf}; fwrite(h,sizeof h,1,f);
  fwrite(g_conf,sizeof g_conf,1,f); fwrite(g_univ,sizeof(Univ),g_nuniv,f); fwrite(g_roster,sizeof(RPlayer)*NSLOT,g_nuniv,f); fwrite(g_uni,sizeof(UniOvr)*2,g_nuniv,f);
  int ok=!ferror(f); fclose(f); printf("[CUSTOM] saved %d schools ok=%d\n",g_nuniv,ok); return ok;
}
static int load_file(void){
  FILE *f=fopen(SAVEFILE,"rb"); if(!f) return 0; uint32_t h[4]; int ok=0;
  if(fread(h,sizeof h,1,f)==1&&h[0]==MAGIC&&h[1]==VER&&h[2]>=2&&h[2]<=MAX_UNIV&&h[3]>=1&&h[3]<=MAX_CONF){
    int n=h[2]; ok=fread(g_conf,sizeof g_conf,1,f)==1&&fread(g_univ,sizeof(Univ),n,f)==(size_t)n&&fread(g_roster,sizeof(RPlayer)*NSLOT,n,f)==(size_t)n&&fread(g_uni,sizeof(UniOvr)*2,n,f)==(size_t)n;
    if(ok){ g_nuniv=n; g_nconf=h[3]; } }
  fclose(f); return ok;
}
void custom_reset(void){ sceIoRemove(SAVEFILE); g_custom_loaded=0; }
void custom_init(void){
  if(load_file()){ g_custom_loaded=1; printf("[CUSTOM] loaded saved edits (%d schools, %d conferences)\n",g_nuniv,g_nconf); return; }
  /* load_file may have partially overwritten globals on a corrupt file: reload defaults */
  extern void teams_load(void); teams_load();
  for(int u=0;u<g_nuniv;u++){ roster_gen(u); memset(g_uni[u],0,sizeof g_uni[u]); }
  g_custom_loaded=0; printf("[CUSTOM] no saved edits; generated %d default rosters\n",g_nuniv);
}
