#include <math.h>
#include <string.h>
#include "anim.h"
#include "../gfx/mat.h"

const char *anim_name[A_COUNT]={"STAND","WALK","RUN","SPRINT","BACKPEDAL","3-PT STANCE","QB DROPBACK","THROW","CATCH",
  "BLOCK","TACKLE","DIVE","JUKE","SPIN","CELEBRATE","FALL","GET UP","KICK","INTRO"};
static const float dur[A_COUNT]={0,0,0,0,0,0,0,0.75f,0.8f,0,0.9f,0.9f,0.5f,0.6f,0,0,1.0f,0.9f,0};
static const int loop[A_COUNT]={1,1,1,1,1,1,1,0,0,1,0,0,0,0,1,1,0,0,1};
int anim_looping(AnimId a){ return loop[a]; }
float anim_duration(AnimId a){ return dur[a]; }

static void cycle(Pose *p,float t,float freq,float hipAmp,float knee,float armAmp,float elbow,float lean){
  float ph=t*freq*6.2832f, s=sinf(ph), c=cosf(ph);
  p->v[P_LLHIP]=hipAmp*s;  p->v[P_LRHIP]=-hipAmp*s;
  p->v[P_LLKN]=knee*(0.5f-0.5f*c)+0.15f; p->v[P_LRKN]=knee*(0.5f+0.5f*c)+0.15f;   /* flex trailing leg */
  p->v[P_ALSH]=-armAmp*s; p->v[P_ARSH]=armAmp*s; p->v[P_ALEL]=elbow; p->v[P_AREL]=elbow;
  p->v[P_LEAN]=lean; p->v[P_TWIST]=0.12f*s*(armAmp>0.5f?1:0.4f);
}
void anim_eval(AnimId a,float t,Pose *o){
  memset(o,0,sizeof *o); float *v=o->v; o->v[P_ROOTLIFT]=-1;
  switch(a){
  case A_STAND: { float b=sinf(t*2.0f)*0.02f; v[P_LEAN]=0.04f+b; v[P_ALSH]=0.05f; v[P_ARSH]=0.05f; v[P_ALEL]=0.25f; v[P_AREL]=0.25f; v[P_ALAB]=0.1f; v[P_ARAB]=0.1f; v[P_LLKN]=0.03f; v[P_LRKN]=0.03f; v[P_LEGSPLIT]=0.05f; v[P_HEADYAW]=sinf(t*0.7f)*0.15f; break; }
  case A_WALK: cycle(o,t,0.9f,0.45f,0.7f,0.35f,0.3f,0.06f); v[P_ALAB]=v[P_ARAB]=0.08f; break;
  case A_RUN: cycle(o,t,1.45f,0.95f,1.5f,0.85f,1.55f,0.22f); break;
  case A_SPRINT: cycle(o,t,1.8f,1.15f,1.9f,1.05f,1.6f,0.36f); break;
  case A_BACKPEDAL: cycle(o,t,1.1f,-0.5f,0.9f,0.45f,1.2f,-0.05f); v[P_LEAN]=0.0f; v[P_LEGSPLIT]=0.15f; v[P_HEADYAW]=sinf(t*2)*0.1f; break;
  case A_STANCE3: v[P_LEAN]=1.05f; v[P_LLHIP]=1.0f; v[P_LRHIP]=0.35f; v[P_LLKN]=1.5f; v[P_LRKN]=0.95f; v[P_ALSH]=0.9f; v[P_ALEL]=0.15f; v[P_ARSH]=0.5f; v[P_AREL]=0.6f; v[P_LEGSPLIT]=0.25f; v[P_HEADPITCH]=-0.7f; v[P_ROOTLIFT]=-1; break;
  case A_QBDROP: cycle(o,t,1.5f,-0.55f,1.0f,0.1f,1.3f,0.0f); v[P_ALSH]=0.6f; v[P_ARSH]=0.6f; v[P_ALEL]=1.5f; v[P_AREL]=1.5f; v[P_ALAB]=-0.1f; v[P_ARAB]=-0.1f; v[P_TWIST]=0; v[P_HEADYAW]=sinf(t*3)*0.4f; break;
  case A_THROW: { float u=t/0.75f; float wind=smooth01(u/0.4f), rel=smooth01((u-0.4f)/0.2f), fol=smooth01((u-0.6f)/0.4f);
      v[P_TWIST]=lerpf(0,-0.7f,wind)+lerpf(0,1.3f,rel)-0.3f*fol; v[P_ARSH]=lerpf(0.6f,-2.2f,wind)+lerpf(0,3.8f,rel)-0.6f*fol; v[P_AREL]=lerpf(1.5f,1.7f,wind)-1.3f*rel+0.6f*fol; v[P_ARAB]=0.6f*wind;
      v[P_ALSH]=0.9f-0.3f*rel; v[P_ALEL]=1.1f; v[P_LEAN]=0.05f+0.35f*rel; v[P_LLHIP]=0.4f*wind-0.4f*rel; v[P_LRHIP]=-0.25f*wind+0.3f*rel; v[P_LLKN]=0.3f+0.4f*rel; v[P_LRKN]=0.3f; v[P_LEGSPLIT]=0.15f; v[P_HEADYAW]=0; break; }
  case A_CATCH: { float u=smooth01(t/0.25f); v[P_ALSH]=2.5f*u; v[P_ARSH]=2.5f*u; v[P_ALEL]=0.3f; v[P_AREL]=0.3f; v[P_ALAB]=-0.15f; v[P_ARAB]=-0.15f;
      float j=sinf(clampf(t/dur[A_CATCH],0,1)*3.14159f); v[P_JUMP]=0.5f*j; v[P_LEAN]=-0.1f; v[P_LLHIP]=0.5f*j; v[P_LRHIP]=-0.2f*j; v[P_LLKN]=0.9f*j; v[P_LRKN]=0.5f*j; break; }
  case A_BLOCK: { float b=sinf(t*6)*0.05f; v[P_LEAN]=0.55f+b; v[P_LLHIP]=0.5f; v[P_LRHIP]=0.35f; v[P_LLKN]=0.9f; v[P_LRKN]=0.9f; v[P_LEGSPLIT]=0.3f; v[P_ALSH]=1.5f; v[P_ARSH]=1.5f; v[P_ALEL]=1.1f; v[P_AREL]=1.1f; v[P_ALAB]=0.35f; v[P_ARAB]=0.35f; v[P_HEADPITCH]=-0.35f; break; }
  case A_TACKLE: { float u=t/0.9f, lunge=smooth01(u/0.35f), fall=smooth01((u-0.35f)/0.65f);
      v[P_LEAN]=lerpf(0.2f,1.2f,lunge); v[P_ALSH]=lerpf(0.5f,2.0f,lunge); v[P_ARSH]=v[P_ALSH]; v[P_ALEL]=0.4f; v[P_AREL]=0.4f; v[P_LLHIP]=lerpf(0.6f,-0.6f,lunge); v[P_LRHIP]=lerpf(-0.5f,0.8f,lunge); v[P_LLKN]=1.2f*(1-lunge); v[P_LRKN]=0.4f;
      v[P_ROOTPITCH]=fall*1.45f; v[P_ROOTLIFT]=lerpf(-1,0.28f,fall); if(fall<=0.001f) v[P_ROOTLIFT]=-1; break; }
  case A_DIVE: { float u=t/0.9f, fly=smooth01(u/0.4f), land=smooth01((u-0.4f)/0.6f);
      v[P_ROOTPITCH]=1.35f*fly; v[P_ALSH]=2.9f*fly; v[P_ARSH]=2.9f*fly; v[P_ALEL]=0.2f; v[P_AREL]=0.2f; v[P_LLHIP]=-0.4f*fly; v[P_LRHIP]=-0.3f*fly; v[P_LLKN]=0.5f*fly; v[P_LRKN]=0.7f*fly;
      v[P_ROOTLIFT]=lerpf(-1,0.5f,fly); if(land>0) v[P_ROOTLIFT]=lerpf(0.5f,0.25f,land); if(fly<=0.001f) v[P_ROOTLIFT]=-1; break; }
  case A_JUKE: { float u=t/0.5f; float s=sinf(u*3.14159f); cycle(o,t,1.8f,1.0f,1.7f,0.9f,1.5f,0.3f); v[P_ROOTROLL]=-0.5f*s; v[P_TWIST]+=0.5f*s; break; }
  case A_SPIN: { float u=clampf(t/0.6f,0,1); cycle(o,t,1.8f,1.0f,1.6f,0.4f,1.4f,0.25f); v[P_YAW]=6.2832f*smooth01(u); v[P_ALSH]=0.8f; v[P_ARSH]=0.8f; v[P_ALAB]=0.5f; v[P_ARAB]=0.5f; break; }
  case A_CELEBRATE: { float h=fabsf(sinf(t*5)); v[P_JUMP]=0.35f*h; v[P_ALSH]=2.9f; v[P_ARSH]=2.9f; v[P_ALAB]=0.5f; v[P_ARAB]=0.5f; v[P_ALEL]=0.2f; v[P_AREL]=0.2f; v[P_LLHIP]=0.3f*h; v[P_LRHIP]=-0.3f*h; v[P_LLKN]=0.5f*h; v[P_LRKN]=0.5f*h; v[P_LEAN]=-0.12f; v[P_HEADPITCH]=0.3f; break; }
  case A_FALL: v[P_ROOTPITCH]=1.5f; v[P_ROOTLIFT]=0.28f; v[P_ALSH]=0.4f; v[P_ARSH]=0.3f; v[P_ALAB]=0.5f; v[P_ARAB]=0.5f; v[P_LLHIP]=0.1f; v[P_LRHIP]=-0.1f; v[P_LEGSPLIT]=0.2f; break;
  case A_GETUP: { float u=smooth01(t/1.0f); v[P_ROOTPITCH]=1.5f*(1-u); v[P_ROOTLIFT]=(u<0.98f)?lerpf(0.28f,0.85f,u):-1; v[P_LEAN]=0.6f*sinf(u*3.14159f); v[P_LLHIP]=0.9f*sinf(u*3.14159f); v[P_LLKN]=1.4f*sinf(u*3.14159f); v[P_ALSH]=0.8f*sinf(u*3.14159f); v[P_ARSH]=0.8f*sinf(u*3.14159f); break; }
  case A_KICK: { float u=t/0.9f, back=smooth01(u/0.45f), sw=smooth01((u-0.45f)/0.2f), fol=smooth01((u-0.65f)/0.35f);
      v[P_LRHIP]=lerpf(0,-1.0f,back)+lerpf(0,2.5f,sw)-0.5f*fol; v[P_LRKN]=lerpf(0.2f,1.8f,back)-1.7f*sw+0.3f*fol; v[P_LLHIP]=-0.1f; v[P_LLKN]=0.2f;
      v[P_LEAN]=-0.1f*sw+0.1f; v[P_ALSH]=0.9f*sw; v[P_ARSH]=-0.6f*sw; v[P_ALAB]=0.5f*sw; v[P_ARAB]=0.5f; v[P_ALEL]=0.5f; v[P_AREL]=0.5f; break; }
  case A_INTRO: { float b=sinf(t*2.4f); v[P_ALSH]=0.9f; v[P_ARSH]=0.9f; v[P_ALEL]=2.2f; v[P_AREL]=2.2f; v[P_ALAB]=0.25f; v[P_ARAB]=0.25f; v[P_LEAN]=0.05f; v[P_LEGSPLIT]=0.18f; v[P_JUMP]=0.05f*fabsf(b); v[P_HEADYAW]=0.3f*b; break; }
  default: break; }
}
void pose_blend(Pose *c,const Pose *t,float k){ for(int i=0;i<P_COUNT;i++){ float tv=t->v[i]; if(i==P_ROOTLIFT){ /* -1 = auto; blend only between like modes */ if(tv<0||c->v[i]<0){ c->v[i]=tv; continue; } } c->v[i]+= (tv-c->v[i])*k; } }
