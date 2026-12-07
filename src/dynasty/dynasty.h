#pragma once
#include <stdint.h>
#include "../data/custom.h"
#define NWK 14
#define MAXPS 80
#define NPROS 36
#define MAXH 40
typedef struct { int16_t opp; int8_t home, played; int16_t pf, pa; } SG;
typedef struct { int16_t a, b; int8_t round, played, bowl, pad; int16_t sa, sb; } PG;   /* round: 0 CCG,1 CFP R1,2 bowl,3 QF,4 SF,5 final */
typedef struct { char name[14]; uint8_t role, stars, ovr, pot; int8_t offered, status; } Prospect;   /* status 0 open, 1 signed with user, 2 elsewhere */
typedef struct { int16_t year, champ, runner; int16_t uw, ul; char res[30]; } Hist;
typedef struct {
  uint32_t magic, ver; int year, stage, user, qlen_i, diff, autop; uint32_t rng; int nuniv, nconf;
  uint8_t ovr[MAX_UNIV], prest[MAX_UNIV], conf[MAX_UNIV]; char confname[MAX_CONF][24];
  int8_t w[MAX_UNIV], l[MAX_UNIV], cw[MAX_UNIV], cl[MAX_UNIV]; int16_t pf[MAX_UNIV], pa[MAX_UNIV]; int16_t titles[MAX_UNIV];
  SG sch[MAX_UNIV][NWK];
  PG ps[MAXPS]; int nps; int16_t champ[MAX_CONF]; int16_t cfp[12];
  Prospect pros[NPROS]; int points;
  Hist hist[MAXH]; int nh;
  RPlayer ros[MAX_UNIV][NSLOT];
} Dyn;
extern Dyn D;
extern int dyn_active;
int  dyn_exists(void);
int  dyn_load(void);
int  dyn_save(void);
void dyn_new(int user,int year);
void dyn_enter(void);                 /* swap dynasty rosters/ratings/conferences into the global game data */
void dyn_exit(void);                  /* swap the exhibition data back */
const char *dyn_stage_name(int st);
float dyn_rate(int u);                /* ranking rating */
int  dyn_rank(int out[],int n);       /* top-n teams by rating, returns count */
int  dyn_user_game(int *opp,int *home,int *pgi);   /* 1 if user has an unplayed game this stage */
void dyn_record_user(int us,int os);
void dyn_finish_stage(void);          /* sim all remaining games of the stage, advance */
void dyn_sim_stage(void);             /* sim including the user's game */
void dyn_sim_season(void);            /* sim until the season summary (stage 19) */
void dyn_make_prospects(void);
void dyn_sign_toggle(int i);          /* offer / withdraw offer */
void dyn_finish_recruiting(void);     /* resolve signings, progression, graduation, new season */
float dyn_team_rating(int u);
void dyn_standings(int c,int out[],int *n);
int  dyn_games(int st,PG out[],int max);
const char *dyn_round_name(int r);
