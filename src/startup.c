/* starlight-codi: reset entry, replacing the weak Reset_Handler of ST's startup file.
 *
 * The stock IAP bootloader jumps here with MSP already loaded from our vector
 * table, but with its own vector table still in VTOR and possibly with its
 * interrupts live. Interrupts stay masked until main() has cleaned up. */
#include "stm32l4xx.h"

extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss;
extern const uint32_t g_pfnVectors[];
extern void __libc_init_array(void);
extern int main(void);

void Reset_Handler(void)
{
	__disable_irq();
	SCB->VTOR = (uint32_t)g_pfnVectors;
	__DSB();
	__ISB();

	SystemInit();

	uint32_t *src = &_sidata;
	for (uint32_t *dst = &_sdata; dst < &_edata;)
		*dst++ = *src++;
	for (uint32_t *dst = &_sbss; dst < &_ebss;)
		*dst++ = 0;

	__libc_init_array();
	main();
	for (;;)
		;
}
