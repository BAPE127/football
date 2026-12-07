#pragma once
#include <math.h>
/* Column-major 4x4 (layout-compatible with ScePspFMatrix4): m[col*4+row]; v' = M*v */
typedef struct { float m[16]; } M4;
static inline M4 m4_id(void){ M4 r={{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}}; return r; }
static inline M4 m4_mul(const M4*a,const M4*b){ M4 r; for(int c=0;c<4;c++)for(int rw=0;rw<4;rw++){ float s=0; for(int k=0;k<4;k++) s+=a->m[k*4+rw]*b->m[c*4+k]; r.m[c*4+rw]=s; } return r; }
static inline M4 m4_t(float x,float y,float z){ M4 r=m4_id(); r.m[12]=x; r.m[13]=y; r.m[14]=z; return r; }
static inline M4 m4_s(float x,float y,float z){ M4 r=m4_id(); r.m[0]=x; r.m[5]=y; r.m[10]=z; return r; }
static inline M4 m4_rx(float a){ float c=cosf(a),s=sinf(a); M4 r=m4_id(); r.m[5]=c; r.m[6]=s; r.m[9]=-s; r.m[10]=c; return r; }
static inline M4 m4_ry(float a){ float c=cosf(a),s=sinf(a); M4 r=m4_id(); r.m[0]=c; r.m[2]=-s; r.m[8]=s; r.m[10]=c; return r; }
static inline M4 m4_rz(float a){ float c=cosf(a),s=sinf(a); M4 r=m4_id(); r.m[0]=c; r.m[1]=s; r.m[4]=-s; r.m[5]=c; return r; }
/* parent * T * Rx * Ry * Rz helper for joints */
static inline M4 m4_joint(const M4*p,float tx,float ty,float tz,float rx,float ry,float rz){
  M4 t=m4_t(tx,ty,tz); M4 a=m4_mul(p,&t);
  if(rx!=0){ M4 r=m4_rx(rx); a=m4_mul(&a,&r);} if(ry!=0){ M4 r=m4_ry(ry); a=m4_mul(&a,&r);} if(rz!=0){ M4 r=m4_rz(rz); a=m4_mul(&a,&r);} return a; }
static inline float lerpf(float a,float b,float t){ return a+(b-a)*t; }
static inline float clampf(float x,float a,float b){ return x<a?a:(x>b?b:x); }
static inline float smooth01(float x){ x=clampf(x,0,1); return x*x*(3-2*x); }
