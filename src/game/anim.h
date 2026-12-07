#pragma once
/* Pose = joint angles (radians). Pitch values positive = swing FORWARD. */
enum { P_LEAN, P_TWIST, P_HEADYAW, P_HEADPITCH,
       P_ALSH, P_ALEL, P_ARSH, P_AREL, P_ALAB, P_ARAB,    /* arm shoulder pitch, elbow flex, abduction */
       P_LLHIP, P_LLKN, P_LRHIP, P_LRKN, P_LEGSPLIT,
       P_ROOTPITCH, P_ROOTROLL, P_ROOTLIFT, P_YAW, P_JUMP, P_COUNT };
typedef struct { float v[P_COUNT]; } Pose;

typedef enum { A_STAND, A_WALK, A_RUN, A_SPRINT, A_BACKPEDAL, A_STANCE3, A_QBDROP, A_THROW, A_CATCH,
               A_BLOCK, A_TACKLE, A_DIVE, A_JUKE, A_SPIN, A_CELEBRATE, A_FALL, A_GETUP, A_KICK, A_INTRO, A_COUNT } AnimId;
extern const char *anim_name[A_COUNT];
int anim_looping(AnimId a);
float anim_duration(AnimId a);
void anim_eval(AnimId a, float t, Pose *out);          /* t = seconds since clip start */
void pose_blend(Pose *cur, const Pose *tgt, float k);   /* cur += (tgt-cur)*k */
