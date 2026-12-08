/* starlight-codi: board-level declarations for the Cosmo cover display MCU. */
#ifndef BOARD_H
#define BOARD_H

#include "stm32l4xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

#define PANEL_WIDTH  240
#define PANEL_HEIGHT 536

/* clock.c */
void clock_init(void);

/* panel.c */
extern DSI_HandleTypeDef hdsi;
extern LTDC_HandleTypeDef hltdc;
extern uint16_t panel_fb[PANEL_WIDTH * PANEL_HEIGHT];
void panel_init(void);
void panel_set_brightness(uint8_t level);
void panel_refresh(void);            /* start one frame transfer (waits for TE) */
bool panel_refresh_busy(void);
void panel_refresh_done_hook(void);  /* called from the DSI end-of-refresh IRQ */

/* link.c */
void link_init(void);
void link_poll(void);

/* ui.c */
void ui_init(void);

void fatal(void);

#endif
