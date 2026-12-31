#pragma once
#include <stdint.h>
#include "plat.h"
#define APP_NAME "HUNT"
#define APP_SPLASH_RGB RGB(184,238,112)
#define APP_BLOCK 256u
#define APP_CANVAS_PX (240u * 240u)
#define APP_TOUCH
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_HUNT, OBJ_NOBJ };
/* Keep the calibration and settings IDs and offsets unchanged. */
#define HUNT_STORE_BASE 0xA1000u
#define APP_STORE_MAP {0xB9000u, 0xDC000u, HUNT_STORE_BASE}
#define APP_STORE_BOUNCE 1
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *,const char *);
#define APP_HOST_EXPECT
int app_expect(const char *, int *);
