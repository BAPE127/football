#pragma once
#include <stdint.h>
#include "player.h"
/* ---------- shared football types ---------- */
typedef struct { Role r; float back, z; } FSlot;
extern const FSlot OFF_FORM[5][11], DEF_FORM[4][11], PUNT_FORM[11], FG_FORM[11], KO_KICK_FORM[11], KO_RECV_FORM[11];
extern const char *OFF_FORM_NAME[5], *DEF_FORM_NAME[4];
typedef struct { Kit kit; char abbr[8]; char name[24]; int ovr; int u; } Team;   /* u = index into g_univ/g_roster */
extern Team g_team[2];
extern const Kit KITS[6];
extern const char *KIT_ABBR[6];

typedef enum { PT_RUN, PT_PASS, PT_PUNT, PT_FG, PT_XP, PT_KICKOFF, PT_ONSIDE, PT_KNEEL, PT_SPIKE } PlayType;
typedef enum { RT_GO, RT_SLANT, RT_OUT, RT_CURL, RT_POST, RT_CORNER, RT_FLAT, RT_DRAG, RT_HITCH, RT_BLOCK, RT_SCREEN, RT_COUNT } RouteId;
typedef struct { const char *name; PlayType type; int runKind; int wr[3]; int te, rb; int fake; } OPlay;   /* runKind: 0 inside 1 outside 2 draw 3 sneak */
#define NOPLAYS 15
extern const OPlay OPLAYS[NOPLAYS];
typedef enum { DS_MAN, DS_COVER2, DS_COVER3, DS_BLITZ, DS_COUNT } DefScheme;
extern const char *DS_NAME[DS_COUNT];
typedef struct { int form; int scheme; } DCall;
typedef struct { int play; int form; } OCall;

/* ---------- play outcome & rules ---------- */
typedef enum { PO_SCRIM, PO_INCOMPLETE, PO_TD, PO_SAFETY, PO_FG_GOOD, PO_FG_MISS, PO_XP_GOOD, PO_XP_MISS, PO_2PT_GOOD, PO_2PT_FAIL,
               PO_PUNT, PO_KICKOFF, PO_PENALTY, PO_TURNOVER_TD } PlayOutcomeKind;
typedef struct {
  int kind; float spotX; int turnover; int oob;
  int td_team;                      /* team index that scored the TD */
  int pen_team, pen_yds, pen_auto_first, pen_type, pen_declined_play;  /* pen_type: 1 false start,2 offside,3 holding,4 DPI,5 delay */
  int is_pass; float yards;         /* net yards for stats */
  int touchback; int fairc; int retained;
  char desc[48];
} Outcome;
typedef struct { int plays, rush, pass, first, to, pen, penyds, tds, fgs; } TeamStats;
typedef struct {
  int quarter, ot; float clock; int poss; int down; float ytg, los, fdx; int score[2];
  int qlen; int clock_run; int over; int kick0;   /* kick0 = team that kicked off to start the game */
  int ot_first, ot_poss; int ot_possession_open;
  TeamStats st[2];
  int xp_team; int two_only;
  int last_play_clock_stop;
} Game;
typedef enum { NS_SCRIM, NS_KICKOFF, NS_XP, NS_OVER, NS_FREEKICK } NextStage;
typedef struct { NextStage stage; int team; /* kicking team or xp team or offense */ char msg[64]; int quarter_ended; } Next;
static inline int team_dir(int t){ return t==0?1:-1; }
static inline float x_to_yl(float x,int t){ return t==0? x+50: 50-x; }       /* yard line measured from t's own goal line */
static inline float yl_to_x(float yl,int t){ return t==0? yl-50: 50-yl; }
void rules_new(Game *g,int qlen_min,int kickTeam);
Next rules_apply(Game *g,const Outcome *o,PlayType pt);
void rules_setup_ot(Game *g);
Next rules_clock_expired(Game *g);
const char *ordinal(int n);
void fmt_spot(const Game *g,char *b,int n);   /* "OWN 25" etc */

/* CPU decisions (ai.c) */
void ai_seed(unsigned s);
OCall ai_call_offense(const Game *g,int team);
DCall ai_call_defense(const Game *g,int defTeam);
int ai_go_for_two(const Game *g,int team);
int ai_onside(const Game *g,int team);
