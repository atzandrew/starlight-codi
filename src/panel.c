/* starlight-codi: cover display panel (240x536 AMOLED, MIPI DSI command mode).
 *
 * Every value here is copied from the stock application V1.1.1.16:
 *   power/reset GPIOs   0x080bcb02
 *   LTDC, DSI, DCS init 0x080bcc68 (layer 0x080bcbfe)
 *   DSI MSP             0x080d82ba, LTDC MSP 0x080d8216
 * The only intended difference is the LTDC layer format: RGB565 instead of
 * RGB888, to halve the frame buffer. The DSI link stays RGB888 as in stock. */
#include "board.h"

DSI_HandleTypeDef hdsi;
LTDC_HandleTypeDef hltdc;
uint16_t panel_fb[PANEL_WIDTH * PANEL_HEIGHT] __attribute__((section(".framebuffer"), aligned(8)));
uint16_t panel_fb2[PANEL_WIDTH * PANEL_HEIGHT] __attribute__((section(".framebuffer2"), aligned(8)));

static volatile bool refresh_busy;
static const void *volatile pending;   /* frame waiting for the next TE */

static void dcs1(uint8_t reg, uint8_t val)
{
	if (HAL_DSI_ShortWrite(&hdsi, 0, DSI_DCS_SHORT_PKT_WRITE_P1, reg, val) != HAL_OK)
		fatal();
}

static void panel_power_on(void)
{
	GPIO_InitTypeDef g = {0};

	__HAL_RCC_GPIOB_CLK_ENABLE();
	g.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8;
	g.Mode = GPIO_MODE_OUTPUT_PP;
	g.Pull = GPIO_NOPULL;
	g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	HAL_GPIO_Init(GPIOB, &g);

	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);
	HAL_Delay(20);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);
	HAL_Delay(20);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);
	HAL_Delay(20);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
	HAL_Delay(20);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);
	HAL_Delay(20);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_RESET);
	HAL_Delay(20);
	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_7, GPIO_PIN_SET);

	__HAL_RCC_GPIOC_CLK_ENABLE();
	g.Pin = GPIO_PIN_8;
	HAL_GPIO_Init(GPIOC, &g);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET);
	HAL_Delay(2);
	HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET);
	HAL_Delay(120);
}

void HAL_DSI_MspInit(DSI_HandleTypeDef *h)
{
	GPIO_InitTypeDef g = {0};
	(void)h;

	__HAL_RCC_DSI_CLK_ENABLE();
	__HAL_RCC_DSI_FORCE_RESET();
	__HAL_RCC_DSI_RELEASE_RESET();

	if (!(RCC->CR & RCC_CR_HSERDY)) {
		RCC_OscInitTypeDef osc = {0};

		__HAL_RCC_GPIOH_CLK_ENABLE();
		g.Pin = GPIO_PIN_0;
		g.Mode = GPIO_MODE_OUTPUT_PP;
		g.Pull = GPIO_NOPULL;
		g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
		HAL_GPIO_Init(GPIOH, &g);
		HAL_GPIO_WritePin(GPIOH, GPIO_PIN_0, GPIO_PIN_RESET);

		osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
		osc.HSEState = RCC_HSE_ON;
		osc.PLL.PLLState = RCC_PLL_NONE;
		if (HAL_RCC_OscConfig(&osc) != HAL_OK)
			fatal();
	}

	__HAL_RCC_GPIOF_CLK_ENABLE();
	g.Pin = GPIO_PIN_11;
	g.Mode = GPIO_MODE_AF_PP;
	g.Pull = GPIO_NOPULL;
	g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	g.Alternate = GPIO_AF11_DSI;
	HAL_GPIO_Init(GPIOF, &g);

	HAL_NVIC_SetPriority(DSI_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(DSI_IRQn);
}

void HAL_LTDC_MspInit(LTDC_HandleTypeDef *h)
{
	(void)h;
	__HAL_RCC_LTDC_CLK_ENABLE();
	__HAL_RCC_LTDC_FORCE_RESET();
	__HAL_RCC_LTDC_RELEASE_RESET();
}

static void ltdc_init(void)
{
	LTDC_LayerCfgTypeDef l = {0};

	hltdc.Instance = LTDC;
	HAL_LTDC_DeInit(&hltdc);
	hltdc.Init.HSPolarity = LTDC_HSPOLARITY_AL;
	hltdc.Init.VSPolarity = LTDC_VSPOLARITY_AL;
	hltdc.Init.DEPolarity = LTDC_DEPOLARITY_AL;
	hltdc.Init.PCPolarity = LTDC_PCPOLARITY_IPC;
	hltdc.Init.HorizontalSync = 20;
	hltdc.Init.VerticalSync = 4;
	hltdc.Init.AccumulatedHBP = 60;
	hltdc.Init.AccumulatedVBP = 16;
	hltdc.Init.AccumulatedActiveW = 300;
	hltdc.Init.AccumulatedActiveH = 552;
	hltdc.Init.TotalWidth = 320;
	hltdc.Init.TotalHeigh = 572;
	hltdc.Init.Backcolor.Red = 0;
	hltdc.Init.Backcolor.Green = 0;
	hltdc.Init.Backcolor.Blue = 0;
	if (HAL_LTDC_Init(&hltdc) != HAL_OK)
		fatal();

	l.WindowX0 = 0;
	l.WindowX1 = PANEL_WIDTH;
	l.WindowY0 = 0;
	l.WindowY1 = PANEL_HEIGHT;
	l.PixelFormat = LTDC_PIXEL_FORMAT_RGB565;
	l.Alpha = 0xFF;
	l.Alpha0 = 0;
	l.BlendingFactor1 = LTDC_BLENDING_FACTOR1_PAxCA;
	l.BlendingFactor2 = LTDC_BLENDING_FACTOR2_PAxCA;
	l.FBStartAdress = (uint32_t)panel_fb;
	l.ImageWidth = PANEL_WIDTH;
	l.ImageHeight = PANEL_HEIGHT;
	if (HAL_LTDC_ConfigLayer(&hltdc, &l, 0) != HAL_OK)
		fatal();
}

static void dsi_init(void)
{
	DSI_PLLInitTypeDef pll = {0};
	DSI_PHY_TimerTypeDef phy = {0};
	DSI_HOST_TimeoutTypeDef to = {0};
	DSI_LPCmdTypeDef lp = {0};
	DSI_CmdCfgTypeDef cmd = {0};

	hdsi.Instance = DSI;
	hdsi.Init.AutomaticClockLaneControl = DSI_AUTO_CLK_LANE_CTRL_DISABLE;
	hdsi.Init.TXEscapeCkdiv = 4;
	hdsi.Init.NumberOfLanes = DSI_ONE_DATA_LANE;
	pll.PLLNDIV = 100;
	pll.PLLIDF = DSI_PLL_IN_DIV5;
	pll.PLLODF = DSI_PLL_OUT_DIV1;
	if (HAL_DSI_Init(&hdsi, &pll) != HAL_OK)
		fatal();

	phy.ClockLaneHS2LPTime = 0x21;
	phy.ClockLaneLP2HSTime = 0x1E;
	phy.DataLaneHS2LPTime = 0x0B;
	phy.DataLaneLP2HSTime = 0x15;
	phy.DataLaneMaxReadTime = 0;
	phy.StopWaitTime = 7;
	if (HAL_DSI_ConfigPhyTimer(&hdsi, &phy) != HAL_OK)
		fatal();

	to.TimeoutCkdiv = 1;
	if (HAL_DSI_ConfigHostTimeouts(&hdsi, &to) != HAL_OK)
		fatal();

	lp.LPGenShortWriteNoP = DSI_LP_GSW0P_ENABLE;
	lp.LPGenShortWriteOneP = DSI_LP_GSW1P_ENABLE;
	lp.LPGenShortWriteTwoP = DSI_LP_GSW2P_ENABLE;
	lp.LPGenShortReadNoP = DSI_LP_GSR0P_ENABLE;
	lp.LPGenShortReadOneP = DSI_LP_GSR1P_ENABLE;
	lp.LPGenShortReadTwoP = DSI_LP_GSR2P_ENABLE;
	lp.LPGenLongWrite = DSI_LP_GLW_DISABLE;
	lp.LPDcsShortWriteNoP = DSI_LP_DSW0P_ENABLE;
	lp.LPDcsShortWriteOneP = DSI_LP_DSW1P_ENABLE;
	lp.LPDcsShortReadNoP = DSI_LP_DSR0P_ENABLE;
	lp.LPDcsLongWrite = DSI_LP_DLW_DISABLE;
	lp.LPMaxReadPacket = DSI_LP_MRDP_DISABLE;
	lp.AcknowledgeRequest = DSI_ACKNOWLEDGE_DISABLE;
	if (HAL_DSI_ConfigCommand(&hdsi, &lp) != HAL_OK)
		fatal();

	cmd.VirtualChannelID = 0;
	cmd.ColorCoding = DSI_RGB888;
	cmd.CommandSize = PANEL_HEIGHT;     /* stock value (0x218) */
	cmd.TearingEffectSource = DSI_TE_EXTERNAL;
	cmd.TearingEffectPolarity = DSI_TE_FALLING_EDGE;
	cmd.HSPolarity = DSI_HSYNC_ACTIVE_HIGH;
	cmd.VSPolarity = DSI_VSYNC_ACTIVE_HIGH;
	cmd.DEPolarity = DSI_DATA_ENABLE_ACTIVE_HIGH;
	cmd.VSyncPol = DSI_VSYNC_FALLING;
	cmd.AutomaticRefresh = DSI_AR_DISABLE;
	cmd.TEAcknowledgeRequest = DSI_TE_ACKNOWLEDGE_ENABLE;
	if (HAL_DSI_ConfigAdaptedCommandMode(&hdsi, &cmd) != HAL_OK)
		fatal();
}

void panel_init(void)
{
	/* DMA2D clock on and reset, as stock does before touching the panel. */
	__HAL_RCC_DMA2D_CLK_ENABLE();
	__HAL_RCC_DMA2D_FORCE_RESET();
	__HAL_RCC_DMA2D_RELEASE_RESET();

	for (unsigned i = 0; i < PANEL_WIDTH * PANEL_HEIGHT; i++)
		panel_fb[i] = panel_fb2[i] = 0;

	panel_power_on();
	ltdc_init();
	dsi_init();

	__HAL_DSI_ENABLE(&hdsi);

	/* Stock DCS sequence, in order. */
	dcs1(0xFE, 0x04);
	dcs1(0x6A, 0x00);
	dcs1(0xFE, 0x05);
	dcs1(0x05, 0x00);
	dcs1(0xFE, 0x07);
	dcs1(0x07, 0x4F);
	dcs1(0xFE, 0x01);
	dcs1(0x27, 0x18);
	dcs1(0x28, 0x18);
	dcs1(0x2A, 0x02);
	dcs1(0x2B, 0x73);
	dcs1(0xFE, 0x0A);
	dcs1(0x29, 0x10);
	dcs1(0xFE, 0x00);
	dcs1(0x35, 0x00);   /* tearing effect on, V-blank only */
	dcs1(0x11, 0x00);   /* sleep out */
	HAL_Delay(120);
	dcs1(0x29, 0x00);   /* display on */
	HAL_Delay(50);

	__HAL_DSI_WRAPPER_ENABLE(&hdsi);
}

void panel_set_brightness(uint8_t level)
{
	dcs1(0x51, level);
}

/* Start sending fb. Called with no transfer in progress (LTDC idle).
 * Buffer switch as the stock application does it (emWin hook 0x080bd448,
 * case 9): DSI wrapper off, layer change, wrapper on, LTDC immediate reload,
 * then refresh. Without the wrapper toggle the new address is not used and
 * LTDC keeps reading the old buffer. */
static void start_refresh(const void *fb)
{
	refresh_busy = true;
	__HAL_DSI_WRAPPER_DISABLE(&hdsi);
	LTDC_Layer1->CFBAR = (uint32_t)fb;
	__HAL_DSI_WRAPPER_ENABLE(&hdsi);
	LTDC->SRCR = LTDC_SRCR_IMR;
	stats_dsi_start();
	if (HAL_DSI_Refresh(&hdsi) != HAL_OK)
		refresh_busy = false;
}

/* Queue a finished frame for the panel and return as soon as the caller may
 * draw into the other buffer. With two buffers that is the moment no
 * transfer is running or waiting: from then on only fb is (or will be) read
 * by LTDC.
 *   PANEL_TE_SYNC 0: start the transfer at once.
 *   PANEL_TE_SYNC 1: start it at the next tearing-effect pulse, so the
 *                    10.3 ms write stays ahead of the 17.3 ms panel scan. */
void panel_present(const void *fb)
{
	uint32_t t0 = DWT->CYCCNT;

	while (refresh_busy || pending)
		;
	stats_present_wait(DWT->CYCCNT - t0);
#if PANEL_TE_SYNC
	pending = fb;
#else
	start_refresh(fb);
#endif
}

bool panel_refresh_busy(void)
{
	return refresh_busy || pending;
}

void HAL_DSI_TearingEffectCallback(DSI_HandleTypeDef *h)
{
	(void)h;
	stats_te();
	if (pending && !refresh_busy) {
		const void *fb = pending;
		pending = NULL;
		start_refresh(fb);
	}
}

void HAL_DSI_EndOfRefreshCallback(DSI_HandleTypeDef *h)
{
	(void)h;
	stats_dsi_end();
	refresh_busy = false;
}

/* LVGL's DMA2D unit polls for completion; only clear stray flags here. */
void DMA2D_IRQHandler(void)
{
	DMA2D->IFCR = 0x3F;
}

void DSI_IRQHandler(void)
{
	HAL_DSI_IRQHandler(&hdsi);
}
