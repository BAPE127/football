#pragma once
#include <stdint.h>
#define SCR_W 480
#define SCR_H 272
#define BUF_W 512
typedef struct { uint32_t pressed, held, released; int8_t lx, ly; } Pad; /* lx,ly in -127..127 w/ deadzone */

/* core */
extern volatile int g_running;
extern uint32_t g_frame;
const char *cfd_asset_path(const char *rel);   /* disc0: if on ISO, else host0/ms0 dev path */

/* gfx */
void gfx_init(void);
void gfx_begin(void);
void gfx_end(void);   /* swap */
void gfx_rect(float x,float y,float w,float h,uint32_t abgr);
void gfx_line(float x0,float y0,float x1,float y1,float w,uint32_t abgr);
void gfx_tri(float x0,float y0,float x1,float y1,float x2,float y2,uint32_t abgr);
void gfx_rect_grad(float x,float y,float w,float h,uint32_t top,uint32_t bot);
void gfx_text(float x,float y,uint32_t abgr,const char *s);
int  gfx_text_width(const char *s);
void gfx_font_bind(void);
int  gfx_glyph_adv(int c);
void gfx_2d_begin(void);
#define RGBA(r,g,b,a) ((uint32_t)(r)|((uint32_t)(g)<<8)|((uint32_t)(b)<<16)|((uint32_t)(a)<<24))

/* input */
void input_poll(Pad *p);

/* audio (procedural, no asset files) */
void audio_init(void);
void audio_play(int sfx);
enum { SFX_BLIP, SFX_WHISTLE, SFX_THUD, SFX_CROWD };
