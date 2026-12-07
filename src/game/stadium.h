#pragma once
#include <stdint.h>
#include "../gfx/gfx3d.h"
enum { WX_CLEAR, WX_CLOUDY, WX_RAIN, WX_COUNT };
typedef struct { int tmpl; int night; int weather; uint32_t colA, colB; char abbrA[8], abbrB[8]; int scoreA, scoreB; } StadiumCfg;
extern const char *stadium_tmpl_name[4];
extern const char *weather_name[WX_COUNT];
void stadium_configure(const StadiumCfg *c);   /* rebuilds crowd texture + lighting */
void stadium_draw_sky(void);                    /* 2D gradient, call before g3_begin */
void stadium_draw(const Cam *cam, float time);  /* field, stands, props; leaves depth test on */
void stadium_draw_weather(const Cam *cam, float time);
void stadium_set_score(int a,int b);
