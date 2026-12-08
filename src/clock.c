/* starlight-codi: system clocks, same values as the stock application
 * (SystemClock_Config 0x080bd9d8, LTDC clock in the LTDC MSP 0x080d8216):
 *   SYSCLK 120 MHz = MSI 4 MHz, PLL M1 N60 R2, voltage range 1 boost, 5 wait states
 *   LTDC   21 MHz  = PLLSAI2 (MSI, M1 N84 R/4) / 4
 *   LPUART1 on HSI16. HSE (16 MHz crystal) is started later by the DSI MSP. */
#include "board.h"

void clock_init(void)
{
	RCC_OscInitTypeDef osc = {0};
	RCC_ClkInitTypeDef clk = {0};
	RCC_PeriphCLKInitTypeDef per = {0};

	__HAL_RCC_PWR_CLK_ENABLE();
	if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST) != HAL_OK)
		fatal();

	osc.OscillatorType = RCC_OSCILLATORTYPE_MSI | RCC_OSCILLATORTYPE_HSI;
	osc.MSIState = RCC_MSI_ON;
	osc.MSIClockRange = RCC_MSIRANGE_6;
	osc.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
	osc.HSIState = RCC_HSI_ON;
	osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	osc.PLL.PLLState = RCC_PLL_ON;
	osc.PLL.PLLSource = RCC_PLLSOURCE_MSI;
	osc.PLL.PLLM = 1;
	osc.PLL.PLLN = 60;
	osc.PLL.PLLP = RCC_PLLP_DIV7;
	osc.PLL.PLLQ = RCC_PLLQ_DIV2;
	osc.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&osc) != HAL_OK)
		fatal();

	/* Above 80 MHz the AHB must pass through /2 first (RM0432 6.2.7). */
	clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
			RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	clk.AHBCLKDivider = RCC_SYSCLK_DIV2;
	clk.APB1CLKDivider = RCC_HCLK_DIV1;
	clk.APB2CLKDivider = RCC_HCLK_DIV1;
	if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK)
		fatal();
	for (volatile int i = 0; i < 100; i++)
		;
	clk.ClockType = RCC_CLOCKTYPE_HCLK;
	clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
	if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK)
		fatal();

	per.PeriphClockSelection = RCC_PERIPHCLK_LTDC | RCC_PERIPHCLK_LPUART1;
	per.Lpuart1ClockSelection = RCC_LPUART1CLKSOURCE_HSI;
	per.PLLSAI2.PLLSAI2Source = RCC_PLLSOURCE_MSI;
	per.PLLSAI2.PLLSAI2M = 1;
	per.PLLSAI2.PLLSAI2N = 84;
	per.PLLSAI2.PLLSAI2P = RCC_PLLP_DIV7;
	per.PLLSAI2.PLLSAI2Q = RCC_PLLQ_DIV2;
	per.PLLSAI2.PLLSAI2R = RCC_PLLR_DIV4;
	per.PLLSAI2.PLLSAI2ClockOut = RCC_PLLSAI2_LTDCCLK;
	per.LtdcClockSelection = RCC_LTDCCLKSOURCE_PLLSAI2_DIV4;
	if (HAL_RCCEx_PeriphCLKConfig(&per) != HAL_OK)
		fatal();
}
