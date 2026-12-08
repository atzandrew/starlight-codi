/* starlight-codi: B3 bring-up image.
 * Clocks, panel and host link set up as the stock application does; a simple
 * touch test screen; replies to protocol/version queries. No watchdog, no sleep,
 * and none of the stock non-display duties yet. */
#include "board.h"
#include "lvgl.h"

void fatal(void)
{
	__disable_irq();
	for (;;)
		;
}

/* The IAP bootloader may leave interrupts, SysTick and clocks configured. */
static void cleanup_after_bootloader(void)
{
	SysTick->CTRL = 0;
	SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
	for (unsigned i = 0; i < 8; i++) {
		NVIC->ICER[i] = 0xFFFFFFFF;
		NVIC->ICPR[i] = 0xFFFFFFFF;
	}
	HAL_RCC_DeInit();
}

int main(void)
{
	cleanup_after_bootloader();
	__enable_irq();

	HAL_Init();
	stats_init();
	clock_init();
	link_init();
	panel_init();
	panel_set_brightness(0x80);
	bool touch_ok = touch_init();
	ui_init(touch_ok);

	for (;;) {
		link_poll();
		lv_timer_handler();
	}
}

void SysTick_Handler(void)
{
	HAL_IncTick();
}

void HardFault_Handler(void)
{
	fatal();
}
