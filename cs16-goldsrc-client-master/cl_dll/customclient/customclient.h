#ifndef CS16_CUSTOMCLIENT_H
#define CS16_CUSTOMCLIENT_H

#include "cvardef.h"

#ifdef __cplusplus
extern "C" {
#endif

void CS16CC_Init(void);
void CS16CC_Frame(void);
float CS16CC_HudScale(void);

extern cvar_t* cc_hud_scale;
extern cvar_t* cc_hud_opacity;
extern cvar_t* cc_viewmodel_x;
extern cvar_t* cc_viewmodel_y;
extern cvar_t* cc_viewmodel_z;
extern cvar_t* cc_viewmodel_sway;
extern cvar_t* cc_crosshair_alpha;
extern cvar_t* cc_crosshair_dot_size;
extern cvar_t* cc_crosshair_outline;
extern cvar_t* cc_crosshair_outline_thickness;

#ifdef __cplusplus
}
#endif

#endif
