/* starlight-codi: frame timing for speed work (DWT cycle counter, 120 MHz).
 *
 * Per frame, from LVGL display events and the DSI interrupts:
 *   wait    FLUSH_WAIT_START..FINISH   waiting for the previous frame to go out
 *   sync    REFR_START..RENDER_START   minus wait: copying areas between buffers
 *   render  RENDER_START..RENDER_READY drawing the frame
 *   frame   REFR_START..REFR_READY     whole LVGL refresh
 *   te      DSI refresh start..TE      waiting for the panel's tearing-effect line
 *   xfer    TE..end of refresh         sending the frame over DSI
 * The host reads the sums with cmd 240; reading resets them. */
#include "board.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>

enum { S_WAIT, S_SYNC, S_RENDER, S_FRAME, S_TE, S_XFER, S_N };
static const char *const names[S_N] = {"wait", "sync", "render", "frame", "te", "xfer"};

static uint64_t sum[S_N];
static uint32_t max[S_N];
static uint32_t count[S_N];
static uint32_t t_refr, t_wait, t_render, t_dsi, t_te, waited;
static uint32_t window_start;

static inline uint32_t now(void)
{
	return DWT->CYCCNT;
}

static void add(int k, uint32_t cycles)
{
	sum[k] += cycles;
	count[k]++;
	if (cycles > max[k])
		max[k] = cycles;
}

void stats_init(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
	window_start = HAL_GetTick();
}

static void on_event(lv_event_t *e)
{
	uint32_t t = now();

	switch (lv_event_get_code(e)) {
	case LV_EVENT_REFR_START:
		t_refr = t;
		waited = 0;
		break;
	case LV_EVENT_FLUSH_WAIT_START:
		t_wait = t;
		break;
	case LV_EVENT_FLUSH_WAIT_FINISH:
		waited += t - t_wait;
		add(S_WAIT, t - t_wait);
		break;
	case LV_EVENT_RENDER_START:
		t_render = t;
		add(S_SYNC, t - t_refr - waited);
		break;
	case LV_EVENT_RENDER_READY:
		add(S_RENDER, t - t_render);
		break;
	case LV_EVENT_REFR_READY:
		add(S_FRAME, t - t_refr);
		break;
	default:
		break;
	}
}

void stats_attach(lv_display_t *d)
{
	lv_display_add_event_cb(d, on_event, LV_EVENT_ALL, NULL);
}

void stats_dsi_start(void)
{
	t_dsi = now();
}

void HAL_DSI_TearingEffectCallback(DSI_HandleTypeDef *h)
{
	(void)h;
	t_te = now();
	add(S_TE, t_te - t_dsi);
}

void stats_dsi_end(void)
{
	add(S_XFER, now() - t_te);
}

/* One text line: "ms=<window> wait=<n>/<avg us>/<max us> ..." */
int stats_report(char *buf, int size)
{
	uint32_t ms = HAL_GetTick() - window_start;
	int n = snprintf(buf, size, "ms=%lu", (unsigned long)ms);

	for (int k = 0; k < S_N && n < size; k++) {
		uint32_t avg = count[k] ? (uint32_t)(sum[k] / count[k]) : 0;
		n += snprintf(buf + n, size - n, " %s=%lu/%lu/%lu", names[k], (unsigned long)count[k],
			      (unsigned long)(avg / 120), (unsigned long)(max[k] / 120));
	}
	memset(sum, 0, sizeof(sum));
	memset(max, 0, sizeof(max));
	memset(count, 0, sizeof(count));
	window_start = HAL_GetTick();
	return n;
}
