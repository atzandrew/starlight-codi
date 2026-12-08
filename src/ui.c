/* starlight-codi: B1 bring-up screen. Black background, a small title and an
 * uptime counter that changes once a second. LVGL renders straight into the
 * panel frame buffer; each finished frame is pushed with one DSI refresh. */
#include "board.h"
#include "lvgl.h"
#include <stdio.h>

static lv_display_t *disp;
static lv_obj_t *uptime;

void panel_refresh_done_hook(void)
{
	if (disp)
		lv_display_flush_ready(disp);
}

static void flush(lv_display_t *d, const lv_area_t *area, uint8_t *px)
{
	(void)area;
	(void)px;
	if (lv_display_flush_is_last(d))
		panel_refresh();          /* flush_ready comes from the end-of-refresh IRQ */
	else
		lv_display_flush_ready(d);
}

static void tick(lv_timer_t *t)
{
	char buf[16];
	uint32_t s = HAL_GetTick() / 1000;
	(void)t;

	snprintf(buf, sizeof(buf), "%02lu:%02lu", (unsigned long)(s / 60 % 100), (unsigned long)(s % 60));
	lv_label_set_text(uptime, buf);
}

void ui_init(void)
{
	lv_init();
	lv_tick_set_cb(HAL_GetTick);

	disp = lv_display_create(PANEL_WIDTH, PANEL_HEIGHT);
	lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
	lv_display_set_buffers(disp, panel_fb, NULL, sizeof(panel_fb), LV_DISPLAY_RENDER_MODE_DIRECT);
	lv_display_set_flush_cb(disp, flush);

	lv_obj_t *scr = lv_screen_active();
	lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

	lv_obj_t *title = lv_label_create(scr);
	lv_label_set_text(title, "starlight-codi B1");
	lv_obj_set_style_text_color(title, lv_color_hex(0x808080), 0);
	lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
	lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 40);

	uptime = lv_label_create(scr);
	lv_obj_set_style_text_color(uptime, lv_color_hex(0xC0C0C0), 0);
	lv_obj_set_style_text_font(uptime, &lv_font_montserrat_48, 0);
	lv_obj_align(uptime, LV_ALIGN_CENTER, 0, 0);

	tick(NULL);
	lv_timer_create(tick, 1000, NULL);
}
