/* University database loader. Reads data/teams.csv from the disc (moddable); falls back to the embedded copy. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "teams.h"
#include "teams_data.h"
#include "../core/cfd.h"
Univ g_univ[MAX_UNIV]; int g_nuniv; char g_conf[MAX_CONF][24]; int g_nconf; int g_teams_from_disc;

static uint32_t hexcol(const char *s){ unsigned v=(unsigned)strtoul(s,0,16); return RGBA((v>>16)&255,(v>>8)&255,v&255,255); }
static int conf_id(const char *n){ for(int i=0;i<g_nconf;i++) if(!strcmp(g_conf[i],n)) return i; if(g_nconf>=MAX_CONF) return MAX_CONF-1; snprintf(g_conf[g_nconf],24,"%s",n); return g_nconf++; }
static int parse(char *buf){
  g_nuniv=0; g_nconf=0; char *save=0;
  for(char *ln=strtok_r(buf,"\n",&save); ln; ln=strtok_r(0,"\n",&save)){
    size_t L=strlen(ln); while(L&&(ln[L-1]=='\r'||ln[L-1]==' ')) ln[--L]=0;
    if(!*ln||*ln=='#') continue;
    char *f[8]; int n=0; char *p=ln; f[n++]=p; while(*p&&n<8){ if(*p=='|'){ *p=0; f[n++]=p+1; } p++; }
    if(n<8||g_nuniv>=MAX_UNIV) continue;
    Univ *u=&g_univ[g_nuniv++]; snprintf(u->name,28,"%s",f[0]); snprintf(u->mascot,20,"%s",f[1]); snprintf(u->abbr,8,"%s",f[2]);
    u->conf=conf_id(f[3]); u->c1=hexcol(f[4]); u->c2=hexcol(f[5]); u->ovr=atoi(f[6]); u->stad=atoi(f[7])&3;
    if(u->ovr<30) u->ovr=30; if(u->ovr>99) u->ovr=99;
  }
  return g_nuniv;
}
void teams_load(void){
  char *buf=0; FILE *f=fopen(cfd_asset_path("data/teams.csv"),"rb");
  if(f){ fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); if(n>0&&n<200000){ buf=malloc(n+1); if(buf&&fread(buf,1,n,f)==(size_t)n) buf[n]=0; else { free(buf); buf=0; } } fclose(f); }
  if(buf&&parse(buf)>=2){ g_teams_from_disc=1; free(buf); }
  else { free(buf); g_teams_from_disc=0; size_t n=sizeof TEAMS_EMBEDDED; buf=malloc(n+1); memcpy(buf,TEAMS_EMBEDDED,n); buf[n]=0; parse(buf); free(buf); }
  printf("[TEAMS] loaded %d universities, %d conferences (source=%s)\n",g_nuniv,g_nconf,g_teams_from_disc?"disc teams.csv":"embedded");
}
