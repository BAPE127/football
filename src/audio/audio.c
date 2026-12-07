/* Procedural audio: no asset files, no licensing. One mixing thread, 44.1kHz mono->stereo. */
#include <pspkernel.h>
#include <pspaudio.h>
#include <math.h>
#include <string.h>
#include "../core/cfd.h"
#define N 512
static volatile int sfx=-1, pos=0;
static short buf[2][N*2] __attribute__((aligned(64)));
static unsigned rng=12345;
static int rnd(void){ rng=rng*1664525u+1013904223u; return (int)(rng>>16)&0x7fff; }
static float gen(int s,int t){
  float tt=t/44100.0f, env;
  switch(s){
    case SFX_BLIP:    env=expf(-tt*18); return sinf(6.2832f*880*tt)*env*0.4f;
    case SFX_WHISTLE: env=(tt<0.4f)?1.f:0.f; return sinf(6.2832f*(2900+60*sinf(tt*60))*tt)*env*0.3f;
    case SFX_THUD:    env=expf(-tt*14); return (sinf(6.2832f*70*tt)*0.7f+((rnd()-16384)/32768.f)*0.5f)*env*0.6f;
    case SFX_CROWD:   env=(tt<1.5f)?(tt<0.3f?tt/0.3f:1.f):0.f; return ((rnd()-16384)/32768.f)*0.15f*env;
  } return 0;
}
static int thread(SceSize a,void*b){
  int ch=sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL,N,PSP_AUDIO_FORMAT_STEREO), cur=0;
  while(g_running){
    short *o=buf[cur]; int s=sfx;
    for(int i=0;i<N;i++){
      float f=0; if(s>=0){ f=gen(s,pos+i); }
      short v=(short)(f*30000); o[2*i]=o[2*i+1]=v;
    }
    if(s>=0){ pos+=N; if(pos>44100*2) sfx=-1; }
    sceAudioOutputPannedBlocking(ch,PSP_AUDIO_VOLUME_MAX,PSP_AUDIO_VOLUME_MAX,o);
    cur^=1;
  }
  return 0;
}
void audio_init(void){ int t=sceKernelCreateThread("audio",thread,0x12,0x10000,0,NULL); if(t>=0) sceKernelStartThread(t,0,NULL); }
void audio_play(int s){ pos=0; sfx=s; }
