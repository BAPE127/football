#include <pspkernel.h>
#include <pspctrl.h>
#include <psptypes.h>
#include <stdio.h>
#include <pspdisplay.h>
#include "cfd.h"
#include "../gfx/gfx3d.h"

PSP_MODULE_INFO("CFDYNASTY", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1024);   /* leave 1 MB for system; use the rest as heap */

volatile int g_running=1;
uint32_t g_frame;

static int exit_cb(int a,int b,void*c){ g_running=0; sceKernelExitGame(); return 0; }
static int cb_thread(SceSize a,void*b){ int id=sceKernelCreateCallback("exit",exit_cb,NULL); sceKernelRegisterExitCallback(id); sceKernelSleepThreadCB(); return 0; }

const char *cfd_asset_path(const char *rel){
  static char p[256];
  /* On the ISO the executable runs from disc0:/PSP_GAME/SYSDIR; assets live in USRDIR. Dev EBOOT uses cwd. */
  snprintf(p,sizeof p,"disc0:/PSP_GAME/USRDIR/%s",rel);
  /* ISO9660 level-1 names are stored uppercase and disc0: lookups are case-sensitive: always request uppercase (mod authors: use 8.3 UPPERCASE file names). */
  for(char *c=p+23;*c;c++) if(*c>='a'&&*c<='z') *c-=32;
  return p;
}

void game_init(void); void game_update(const Pad*); void game_draw(void);

int main(void){
  int t=sceKernelCreateThread("cb",cb_thread,0x11,0xFA0,0,NULL); if(t>=0) sceKernelStartThread(t,0,NULL);
  gfx_init(); audio_init();
  game_init();
  Pad pad;
  while(g_running){
    static unsigned lastV, nfr, late, maxd, maxTris; static unsigned long long t0; static unsigned long long sumTris;
    unsigned v0=sceDisplayGetVcount();
    input_poll(&pad);
    game_update(&pad);
    gfx_begin(); game_draw(); unsigned tr=g3_tris; gfx_end();
    unsigned v1=sceDisplayGetVcount(); if(lastV){ unsigned d=v1-lastV; nfr++; if(d>2) late++; if(d>maxd) maxd=d; } lastV=v1; (void)v0;
    sumTris+=tr; if(tr>maxTris) maxTris=tr;
    g_frame++;
    if((g_frame%600)==0){ { unsigned long long tn=sceKernelGetSystemTimeWide(); printf("[PERF] 600 frames in %.2f s virtual = %.1f fps | frames>2 vblanks=%u max=%u | tris avg=%u max=%u\n",(tn-t0)/1e6,600/((tn-t0)/1e6),late,maxd,(unsigned)(sumTris/600),maxTris); t0=tn; } nfr=late=maxd=maxTris=0; sumTris=0; }
    if((g_frame%60)==0) printf("[CFD] frame=%u\n",(unsigned)g_frame);
  }
  sceKernelExitGame();
  return 0;
}
