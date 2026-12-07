#pragma once
#include <stdint.h>
typedef struct { char name[28], mascot[20], abbr[8]; int conf; uint32_t c1, c2; int ovr, stad; } Univ;
#define MAX_UNIV 256
#define MAX_CONF 16
extern Univ g_univ[MAX_UNIV]; extern int g_nuniv;
extern char g_conf[MAX_CONF][24]; extern int g_nconf;
extern int g_teams_from_disc;           /* 1 if teams.csv was read from the disc (moddable path), 0 = embedded fallback */
void teams_load(void);
