/* starlight-codi: test screen (B2 layout; DMA2D + double buffer; scripted drag).
 * - title and a touch read-out (chip ID, raw x/y) at the top
 * - a scrollable list of 40 rows to drag with a finger (smoothness test)
 * - a ring that follows the raw touch point (mapping test)
 * - LVGL's FPS/CPU overlay in the bottom right corner
 * LVGL renders straight into one of two frame buffers (direct mode); each
 * finished frame is shown by pointing LTDC at it and doing one DSI refresh,
 * while LVGL draws the next frame into the other buffer. */
#include "board.h"
#include "lvgl.h"
#include <stdio.h>

static lv_display_t *disp;
void stats_attach(lv_display_t *d);
static lv_obj_t *touch_label;
static lv_obj_t *cursor;

void panel_refresh_done_hook(void)
{
	if (disp)
		lv_display_flush_ready(disp);
}

static void flush(lv_display_t *d, const lv_area_t *area, uint8_t *px)
{
	(void)area;
		if (lv_display_flush_is_last(d))
		panel_refresh(px);        /* flush_ready comes from the end-of-refresh IRQ */
	else
		lv_display_flush_ready(d);
}

/* Scripted drag for repeatable speed measurements (host cmd 242): a finger
 * pressed at x=120, y=400 moves up 300 px and back at 600 px/s, without
 * lifting, until the time is up. Real touch is ignored meanwhile. */
static uint32_t bench_start, bench_ms;

void ui_bench_start(uint32_t seconds)
{
	bench_start = HAL_GetTick();
	bench_ms = seconds * 1000;
}

static bool bench_point(uint16_t *x, uint16_t *y)
{
	uint32_t t = HAL_GetTick() - bench_start;

	if (bench_ms == 0)
		return false;
	if (t >= bench_ms) {
		bench_ms = 0;
		return false;
	}
	uint32_t phase = t % 1000;   /* 500 ms up, 500 ms down */
	uint32_t off = phase < 500 ? phase * 300 / 500 : (1000 - phase) * 300 / 500;
	*x = 120;
	*y = (uint16_t)(400 - off);
	return true;
}

static void indev_read(lv_indev_t *indev, lv_indev_data_t *data)
{
	static uint16_t shown_x = 0xFFFF, shown_y = 0xFFFF;
	static bool was_bench;
	uint16_t x, y;
	bool down;
	(void)indev;

	if (bench_point(&x, &y)) {
		down = true;
		was_bench = true;
	} else if (was_bench) {
		down = false;   /* lift the scripted finger once */
		x = shown_x;
		y = shown_y;
		was_bench = false;
	} else {
		down = touch_read(&x, &y);
	}

	if (x >= PANEL_WIDTH)
		x = PANEL_WIDTH - 1;
	if (y >= PANEL_HEIGHT)
		y = PANEL_HEIGHT - 1;
	data->point.x = x;
	data->point.y = y;
	data->state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;

	if (down && (x != shown_x || y != shown_y)) {
		char buf[40];
		snprintf(buf, sizeof(buf), "touch %02X  x %3u  y %3u", touch_chip_id(), x, y);
		lv_label_set_text(touch_label, buf);
		lv_obj_set_pos(cursor, x - 20, y - 20);
		shown_x = x;
		shown_y = y;
	}
	if (down)
		lv_obj_set_hidden(cursor, false);
	else
		lv_obj_set_hidden(cursor, true);
}

void ui_init(bool touch_ok)
{
	char buf[40];

	lv_init();
	lv_tick_set_cb(HAL_GetTick);

	disp = lv_display_create(PANEL_WIDTH, PANEL_HEIGHT);
	lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
	lv_display_set_buffers(disp, panel_fb, panel_fb2, sizeof(panel_fb), LV_DISPLAY_RENDER_MODE_DIRECT);
	lv_display_set_flush_cb(disp, flush);
	stats_attach(disp);

	lv_obj_t *scr = lv_screen_active();
	lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
	lv_obj_set_style_text_color(scr, lv_color_hex(0xC0C0C0), 0);

	lv_obj_t *title = lv_label_create(scr);
	lv_label_set_text(title, "starlight-codi B3t3");
	lv_obj_set_style_text_color(title, lv_color_hex(0x808080), 0);
	lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 12);

	touch_label = lv_label_create(scr);
	if (touch_ok)
		snprintf(buf, sizeof(buf), "touch %02X  ready", touch_chip_id());
	else
		snprintf(buf, sizeof(buf), "touch NOT FOUND (id %02X)", touch_chip_id());
	lv_label_set_text(touch_label, buf);
	lv_obj_align(touch_label, LV_ALIGN_TOP_MID, 0, 36);

	lv_obj_t *list = lv_obj_create(scr);
	lv_obj_set_size(list, PANEL_WIDTH, PANEL_HEIGHT - 70);
	lv_obj_align(list, LV_ALIGN_BOTTOM_MID, 0, 0);
	lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_bg_color(list, lv_color_black(), 0);
	lv_obj_set_style_border_width(list, 0, 0);
	lv_obj_set_style_pad_row(list, 6, 0);
	for (int i = 1; i <= 40; i++) {
		lv_obj_t *row = lv_obj_create(list);
		lv_obj_set_size(row, lv_pct(100), 48);
		lv_obj_set_style_bg_color(row, lv_color_hex(i % 2 ? 0x202838 : 0x182030), 0);
		lv_obj_set_style_border_width(row, 0, 0);
		lv_obj_set_style_radius(row, 8, 0);
		lv_obj_set_scrollable(row, false);
		lv_obj_t *t = lv_label_create(row);
		snprintf(buf, sizeof(buf), "Row %d", i);
		lv_label_set_text(t, buf);
		lv_obj_center(t);
	}

	cursor = lv_obj_create(lv_layer_top());
	lv_obj_set_size(cursor, 40, 40);
	lv_obj_set_style_radius(cursor, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_opa(cursor, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_color(cursor, lv_color_hex(0x40A0FF), 0);
	lv_obj_set_style_border_width(cursor, 3, 0);
	lv_obj_set_clickable(cursor, false);
	lv_obj_set_hidden(cursor, true);

	if (touch_ok) {
		lv_indev_t *in = lv_indev_create();
		lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
		lv_indev_set_read_cb(in, indev_read);
	}
}
