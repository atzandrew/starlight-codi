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
extern uint16_t panel_fb2[PANEL_WIDTH * PANEL_HEIGHT];
void panel_init(void);
void panel_set_brightness(uint8_t level);
void panel_present(const void *fb);  /* queue a finished frame; see panel.c */
bool panel_refresh_busy(void);

#ifndef PANEL_TE_SYNC
#define PANEL_TE_SYNC 0
#endif

/* link.c */
void link_init(void);
void link_poll(void);

/* touch.c */
bool touch_init(void);
uint8_t touch_chip_id(void);
bool touch_read(uint16_t *x, uint16_t *y);  /* raw controller coordinates */

/* stats.c */
void stats_init(void);
void stats_dsi_start(void);
void stats_te(void);
void stats_present_wait(uint32_t cycles);
void stats_dsi_end(void);
int stats_report(char *buf, int size);
int stats_dump_log(char *buf, int size);

/* ui.c */
void ui_init(bool touch_ok);
void ui_bench_start(uint32_t seconds);

void fatal(void);

#endif
