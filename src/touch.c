/* starlight-codi: FocalTech FT6x06 touch controller.
 *
 * Settings copied from the stock application V1.1.1.16:
 *   I2C2 on PH4 (SCL) / PH5 (SDA), AF4, open drain, pull-up    MSP 0x080cdbc0
 *   I2C2 kernel clock SYSCLK, TIMINGR 0xC080242F (~100 kHz)     init 0x080cdd52
 *   8-bit address 0x70; chip ID at 0xA8 = 0x11 or 0x79         0x080d7c08
 *   start: 0xD0 = 0x00, 0xA4 = 0x00; interrupt on: 0xA4 = 0x01 0x080d7c1c, 0x080d7cc2
 *   INT on PC9, falling edge, pull-up                          0x080ce832
 *   touch count 0x02 & 0x0F; point 1 = 4 bytes at 0x03         0x080d7c36, 0x080d7c6e
 * There is no touch reset GPIO. */
#include "board.h"

#define FT_ADDR 0x70

static I2C_HandleTypeDef hi2c;
static volatile bool irq_seen;
static bool pressed;
static uint16_t last_x, last_y;
static uint8_t chip_id;
static bool present;

void HAL_I2C_MspInit(I2C_HandleTypeDef *h)
{
	GPIO_InitTypeDef g = {0};
	RCC_PeriphCLKInitTypeDef per = {0};
	(void)h;

	per.PeriphClockSelection = RCC_PERIPHCLK_I2C2;
	per.I2c2ClockSelection = RCC_I2C2CLKSOURCE_SYSCLK;
	if (HAL_RCCEx_PeriphCLKConfig(&per) != HAL_OK)
		fatal();

	__HAL_RCC_GPIOH_CLK_ENABLE();
	g.Pin = GPIO_PIN_4 | GPIO_PIN_5;
	g.Mode = GPIO_MODE_AF_OD;
	g.Pull = GPIO_PULLUP;
	g.Speed = GPIO_SPEED_FREQ_MEDIUM;
	g.Alternate = GPIO_AF4_I2C2;
	HAL_GPIO_Init(GPIOH, &g);

	__HAL_RCC_I2C2_CLK_ENABLE();
}

static bool wr(uint8_t reg, uint8_t val)
{
	return HAL_I2C_Mem_Write(&hi2c, FT_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &val, 1, 20) == HAL_OK;
}

static bool rd(uint8_t reg, uint8_t *buf, uint16_t n)
{
	return HAL_I2C_Mem_Read(&hi2c, FT_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, n, 20) == HAL_OK;
}

bool touch_init(void)
{
	GPIO_InitTypeDef g = {0};

	hi2c.Instance = I2C2;
	hi2c.Init.Timing = 0xC080242F;
	hi2c.Init.OwnAddress1 = 0;
	hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
	hi2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
	hi2c.Init.OwnAddress2 = 0;
	hi2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
	hi2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
	if (HAL_I2C_Init(&hi2c) != HAL_OK)
		return false;

	if (!rd(0xA8, &chip_id, 1) || (chip_id != 0x11 && chip_id != 0x79))
		return false;
	wr(0xD0, 0x00);
	wr(0xA4, 0x00);

	__HAL_RCC_GPIOC_CLK_ENABLE();
	g.Pin = GPIO_PIN_9;
	g.Mode = GPIO_MODE_IT_FALLING;
	g.Pull = GPIO_PULLUP;
	g.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(GPIOC, &g);
	HAL_NVIC_SetPriority(EXTI9_5_IRQn, 15, 0);
	HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

	wr(0xA4, 0x01);
	present = true;
	return true;
}

uint8_t touch_chip_id(void)
{
	return chip_id;
}

void EXTI9_5_IRQHandler(void)
{
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_9);
}

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
	if (pin == GPIO_PIN_9)
		irq_seen = true;
}

/* Read the controller only after an interrupt or while a finger is down. */
bool touch_read(uint16_t *x, uint16_t *y)
{
	uint8_t n, p[4];

	if (present && (irq_seen || pressed)) {
		irq_seen = false;
		if (rd(0x02, &n, 1)) {
			n &= 0x0F;
			if (n >= 1 && n <= 2 && rd(0x03, p, 4)) {
				last_x = (uint16_t)((p[0] & 0x0F) << 8 | p[1]);
				last_y = (uint16_t)((p[2] & 0x0F) << 8 | p[3]);
				pressed = true;
			} else {
				pressed = false;
			}
		}
	}
	*x = last_x;
	*y = last_y;
	return pressed;
}
