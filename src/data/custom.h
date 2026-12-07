#pragma once
#include <stdint.h>
#include "teams.h"
#include "../game/player.h"
#define NSLOT 25
extern const Role SLOT_ROLE[NSLOT];
typedef struct { char name[14]; uint8_t num, ovr, hgt, wgt, skin, custom, cls, pot; } RPlayer;   /* cls 0..3 = FR..SR (dynasty), pot = potential */   /* hgt/wgt 0..4 (2 = neutral), skin 0..5 */
typedef struct { uint32_t col[7]; uint8_t set, pad[3]; } UniOvr;   /* helmet,jersey,pants,number,accent,sock,mask */
extern RPlayer g_roster[MAX_UNIV][NSLOT];
extern UniOvr g_uni[MAX_UNIV][2];     /* [team][0=home,1=away] */
extern int g_custom_loaded;
void roster_gen(int u);               /* regenerate default roster for school u from its OVR */
int  roster_slot(Role r,int nth);     /* nth player of role r -> slot index */
void custom_init(void);               /* after teams_load: load saved edits or generate defaults */
int  custom_save(void);
void custom_reset(void);              /* delete saved edits, back to teams.csv + generated rosters */
void rname(char *dst,unsigned r);    /* random original player name "A. Surname" */
int  univ_add(const Univ *tpl);       /* append a new school (copy of tpl), returns index or -1 */
int sur_count(void); const char *sur_name(int i);
