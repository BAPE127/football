#include <pspctrl.h>
#include <stdio.h>
#include "../core/cfd.h"
static uint32_t prev;
extern int g_qa_kick;
int g_qa_fwd=0; /* QA: 1 = emulated human always pushes toward the opponent goal (with weave) */
void input_poll(Pad *p){
  static int inited; if(!inited){ sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG); inited=1; }
  SceCtrlData d; sceCtrlPeekBufferPositive(&d,1);
  p->held=d.Buttons; p->pressed=d.Buttons&~prev; p->released=prev&~d.Buttons; prev=d.Buttons;
  int x=(int)d.Lx-128, y=(int)d.Ly-128; if(x>-24&&x<24) x=0; if(y>-24&&y<24) y=0;
  /* QA hook: if ms0:/PSP/CFDTEST/STICK.TXT exists ("lx ly"), hold that analog value so headless runs can emulate a human holding the stick. */
  static int hk=-1,hx,hy,hf,hk2; if(hk<0){ hk=0; FILE *f=fopen("ms0:/PSP/CFDTEST/STICK.TXT","r"); if(f){ if(fscanf(f,"%d %d %d %d",&hx,&hy,&hf,&hk2)>=2) hk=1; g_qa_fwd=hf; g_qa_kick=hk2; fclose(f); printf("[QA] stick hook %d %d %d\n",hk,hx,hy); } }
  if(hk){ x=hx; y=hy; }
  p->lx=(int8_t)(x>127?127:x); p->ly=(int8_t)(y>127?127:y);
}
