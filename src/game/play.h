#pragma once
#include "fb.h"
#include "../core/cfd.h"
extern Player g_P[22];                 /* 0..10 = team on offense/kicking, 11..21 = defense/receiving */
void play_prepare(const Game *g, PlayType pt, int form, int dform);   /* line players up (call again when formation changes) */
void play_begin(const Game *g, PlayType pt, const OCall *oc, const DCall *dc, int userOff, int userDef);
void play_snap(void);
int  play_update(const Pad *pad, float dt);     /* 1 = outcome ready (dead ball). Keep calling during the whistle phase. */
const Outcome *play_outcome(void);
float play_live_time(void);
int  play_snapped(void);
void play_draw(const Game *g);
void play_focus(float *x,float *z,float *lead);  /* camera focus point */
int  play_user_actor(void);
int  play_targets(int out[5]);                   /* eligible receiver actor ids for pass icons (button order) */
const char *play_status(void);
void play_set_difficulty(int d);                 /* 0 rookie, 1 varsity, 2 all-american: CPU rating offset */
void play_set_input_basis(float fx,float fz);    /* camera forward on ground (analog is camera-relative) */
int  play_phase_is_pass(void);
void play_apply_team_ratings(void);
void play_set_focus(int role,int nth);           /* Road to Glory: control only this role (-1 = off); team 0 only */
int  play_focus_index(void);
void play_stat_info(int *carrier,int *tackler,int *catcher,int *thrower,int *intBy);
void play_set_focus_auto(int a);               /* dev/assist: CPU plays the focus player too (stats still tracked) */
typedef struct { int kind,btn,n; float x[6],z[6]; } PlayLine;   /* kind 0 route, 1 block, 2 run path; btn 0-3 = X/O/SQ/TRI receiver, 4 other, 5 runner, 6 block */
int play_route_lines(const OPlay *op,PlayLine *out,int maxn);
