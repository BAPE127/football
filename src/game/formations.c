#include "fb.h"
#include "../core/cfd.h"
const FSlot OFF_FORM[5][11]={
 /*SHOTGUN*/{{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_WR,.6f,-17},{R_WR,1.6f,-11},{R_WR,.6f,12},{R_QB,5,0},{R_RB,5.5f,1.8f}},
 /*I-FORM*/ {{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_WR,.6f,-17},{R_WR,.6f,16},{R_QB,1.4f,0},{R_FB,4.5f,0},{R_RB,7.5f,0}},
 /*SINGLEBACK*/{{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_TE,.6f,-3.6f},{R_WR,.6f,-16},{R_WR,.6f,16},{R_QB,1.4f,0},{R_RB,6,0}},
 /*PISTOL*/ {{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_WR,.6f,-17},{R_WR,.6f,17},{R_WR,1.6f,10},{R_QB,3.8f,0},{R_RB,6.5f,0}},
 /*SPREAD*/ {{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_WR,.6f,-18},{R_WR,1.6f,-10},{R_WR,1.6f,10},{R_WR,.6f,18},{R_QB,5,0},{R_RB,5.5f,-1.8f}},
};
const char *OFF_FORM_NAME[5]={"SHOTGUN","I-FORM","SINGLEBACK","PISTOL","SPREAD"};
const FSlot DEF_FORM[4][11]={
 /*4-3*/   {{R_DL,.6f,-3.4f},{R_DL,.6f,-1.1f},{R_DL,.6f,1.1f},{R_DL,.6f,3.4f},{R_LB,4,-5.5f},{R_LB,4,0},{R_LB,4,5.5f},{R_CB,6,-17},{R_CB,6,17},{R_S,12,-6},{R_S,12,6}},
 /*3-4*/   {{R_DL,.6f,-2.8f},{R_DL,.6f,0},{R_DL,.6f,2.8f},{R_LB,3.8f,-8},{R_LB,3.8f,-3},{R_LB,3.8f,3},{R_LB,3.8f,8},{R_CB,6,-17},{R_CB,6,17},{R_S,12,-6},{R_S,12,6}},
 /*NICKEL*/ {{R_DL,.6f,-3.4f},{R_DL,.6f,-1.1f},{R_DL,.6f,1.1f},{R_DL,.6f,3.4f},{R_LB,4,-3.5f},{R_LB,4,3.5f},{R_CB,6,-17},{R_CB,6,17},{R_CB,5,10},{R_S,12,-6},{R_S,12,6}},
 /*DIME*/   {{R_DL,.6f,-3.4f},{R_DL,.6f,-1.1f},{R_DL,.6f,1.1f},{R_DL,.6f,3.4f},{R_LB,4,0},{R_CB,6,-17},{R_CB,6,17},{R_CB,5,-10},{R_CB,5,10},{R_S,12,-7},{R_S,12,7}},
};
const char *DEF_FORM_NAME[4]={"4-3","3-4","NICKEL","DIME"};
/* special teams: back = yards behind LOS (offense/kicking side) or ahead (defense/return side) */
const FSlot PUNT_FORM[11]={{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_TE,.6f,-3.6f},{R_WR,.6f,-20},{R_WR,.6f,20},{R_FB,4,0},{R_K,14,0}};
const FSlot FG_FORM[11]={{R_OL,.6f,-2.3f},{R_OL,.6f,-1.15f},{R_OL,.6f,0},{R_OL,.6f,1.15f},{R_OL,.6f,2.3f},{R_TE,.6f,3.6f},{R_TE,.6f,-3.6f},{R_FB,.6f,5},{R_FB,.6f,-5},{R_QB,7,0},{R_K,8.5f,0.6f}};
const FSlot KO_KICK_FORM[11]={{R_WR,0,-24},{R_S,0,-19},{R_LB,0,-14},{R_LB,0,-9},{R_S,0,-4},{R_S,0,4},{R_LB,0,9},{R_LB,0,14},{R_S,0,19},{R_WR,0,24},{R_K,5,0}};
const FSlot KO_RECV_FORM[11]={{R_DL,20,-18},{R_DL,20,-9},{R_DL,20,0},{R_DL,20,9},{R_DL,20,18},{R_LB,33,-12},{R_LB,33,0},{R_LB,33,12},{R_S,45,-15},{R_S,45,15},{R_CB,58,0}};   /* x offsets = yards beyond kicking spot toward return side (deep=big) */

Team g_team[2];
const Kit KITS[6]={
 {RGBA(150,20,30,255),RGBA(170,25,35,255),RGBA(235,235,235,255),RGBA(255,255,255,255),RGBA(255,255,255,255),RGBA(235,235,235,255),RGBA(240,240,240,255),RGBA(210,210,210,255),"CRIMSON/WHITE"},
 {RGBA(20,30,80,255),RGBA(25,40,105,255),RGBA(225,175,40,255),RGBA(235,185,40,255),RGBA(235,185,40,255),RGBA(25,40,105,255),RGBA(235,185,40,255),RGBA(210,210,210,255),"NAVY/GOLD"},
 {RGBA(240,110,20,255),RGBA(240,110,20,255),RGBA(20,60,150,255),RGBA(20,60,150,255),RGBA(255,255,255,255),RGBA(240,110,20,255),RGBA(20,60,150,255),RGBA(210,210,210,255),"ORANGE/BLUE"},
 {RGBA(20,90,50,255),RGBA(25,105,55,255),RGBA(235,235,235,255),RGBA(255,255,255,255),RGBA(255,255,255,255),RGBA(235,235,235,255),RGBA(240,240,240,255),RGBA(210,210,210,255),"FOREST/WHITE"},
 {RGBA(25,25,28,255),RGBA(235,235,235,255),RGBA(30,30,34,255),RGBA(200,170,60,255),RGBA(20,20,24,255),RGBA(30,30,34,255),RGBA(200,170,60,255),RGBA(200,170,60,255),"WHITE/BLACK"},
 {RGBA(90,30,130,255),RGBA(100,35,145,255),RGBA(235,190,50,255),RGBA(235,190,50,255),RGBA(235,190,50,255),RGBA(100,35,145,255),RGBA(235,190,50,255),RGBA(210,210,210,255),"PURPLE/GOLD"},
};
const char *KIT_ABBR[6]={"CRM","NVY","ORG","FOR","BLK","PUR"};
const char *DS_NAME[DS_COUNT]={"MAN (COVER 1)","COVER 2 ZONE","COVER 3 ZONE","ALL-OUT BLITZ"};
/* name, type, runKind, wr routes, te route, rb route, fake(play-action/draw) */
const OPlay OPLAYS[NOPLAYS]={
 {"QUICK SLANTS",PT_PASS,0,{RT_SLANT,RT_SLANT,RT_SLANT},RT_HITCH,RT_FLAT,0},
 {"DEEP GO",PT_PASS,0,{RT_GO,RT_GO,RT_CURL},RT_CURL,RT_FLAT,0},
 {"FLOOD",PT_PASS,0,{RT_CORNER,RT_OUT,RT_DRAG},RT_FLAT,RT_FLAT,0},
 {"MESH DRAGS",PT_PASS,0,{RT_DRAG,RT_DRAG,RT_HITCH},RT_OUT,RT_FLAT,0},
 {"POST CURL",PT_PASS,0,{RT_POST,RT_CURL,RT_OUT},RT_DRAG,RT_FLAT,0},
 {"PLAY ACTION",PT_PASS,0,{RT_POST,RT_GO,RT_CURL},RT_OUT,RT_BLOCK,1},
 {"SCREEN PASS",PT_PASS,0,{RT_GO,RT_GO,RT_GO},RT_BLOCK,RT_SCREEN,0},
 {"INSIDE RUN",PT_RUN,0,{RT_BLOCK,RT_BLOCK,RT_BLOCK},RT_BLOCK,RT_BLOCK,0},
 {"OUTSIDE RUN",PT_RUN,1,{RT_BLOCK,RT_BLOCK,RT_BLOCK},RT_BLOCK,RT_BLOCK,0},
 {"DRAW",PT_RUN,2,{RT_GO,RT_GO,RT_GO},RT_BLOCK,RT_BLOCK,1},
 {"QB SNEAK",PT_RUN,3,{RT_BLOCK,RT_BLOCK,RT_BLOCK},RT_BLOCK,RT_BLOCK,0},
 {"PUNT",PT_PUNT,0,{0,0,0},0,0,0},
 {"FIELD GOAL",PT_FG,0,{0,0,0},0,0,0},
 {"KNEEL",PT_KNEEL,0,{0,0,0},0,0,0},
 {"SPIKE",PT_SPIKE,0,{0,0,0},0,0,0},
};
