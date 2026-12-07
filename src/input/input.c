#include <pspctrl.h>
#include "../core/cfd.h"
static uint32_t prev;
void input_poll(Pad *p){
  static int inited; if(!inited){ sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG); inited=1; }
  SceCtrlData d; sceCtrlPeekBufferPositive(&d,1);
  p->held=d.Buttons; p->pressed=d.Buttons&~prev; p->released=prev&~d.Buttons; prev=d.Buttons;
  int x=(int)d.Lx-128, y=(int)d.Ly-128; if(x>-24&&x<24) x=0; if(y>-24&&y<24) y=0;
  p->lx=(int8_t)(x>127?127:x); p->ly=(int8_t)(y>127?127:y);
}
