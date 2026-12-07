#pragma once
#include <stdint.h>
#include "anim.h"
#include "../gfx/mat.h"
typedef enum { R_QB,R_RB,R_FB,R_WR,R_TE,R_OL,R_DL,R_LB,R_CB,R_S,R_K,R_COUNT } Role;
extern const char *role_name[R_COUNT];
typedef struct { uint32_t helmet, jersey, pants, accent, number, sock, glove, mask; const char *name; } Kit;
typedef struct {
  float x,z, vx,vz, face;          /* world position (yards), velocity, facing yaw (0 = +Z, pi/2 = +X) */
  Role role; int number; int team; char nm[14];
  float hs, ws, ds;                /* height/width/depth scale from body type + per-player variation */
  uint32_t skin;
  AnimId clip; float clipT; int forced;   /* forced = clip pinned by user/script */
  Pose pose; int hasBall;
  M4 handR;                        /* world matrix of right hand (for ball attach), valid after draw */
} Player;
void player_init(Player *p, Role r, int number, int team, float x, float z, float face, unsigned seed);
void player_set_clip(Player *p, AnimId a);
void player_update(Player *p, float dt);
void player_draw(Player *p, const Kit *kit);
void player_draw_shadow(const Player *p, float alpha);
