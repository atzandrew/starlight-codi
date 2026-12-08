/* starlight-codi: host link on LPUART1 (PG7 TX, PG8 RX, AF8), 115200 8N1, HSI16 clock,
 * as in the stock application (UART init 0x080bd824, MSP 0x080d212a).
 *
 * Frame format (all integers big-endian, as used by the stock firmware):
 *   "X!X!" | u32 total length | u32 command | u32 sequence | payload
 * Strings are u32 length + bytes + NUL. Frames from the MCU carry sequence 0.
 *
 * Answers:
 *   cmd 0 (protocol version)  -> cmd 3, u8 major 0, u8 minor 1 (stock values)
 *   cmd 1 (firmware version)  -> cmd 2, string "CODI:starlight-B4c2"
 *   cmd 240 (timing, debug)   -> cmd 240, text line from stats_report()
 *   cmd 241 (DSI log, debug)  -> cmd 241, text from stats_dump_log()
 *   cmd 242 (scripted drag)   -> cmd 242 ack; u32 seconds, default 30 */
#include "board.h"
#include <string.h>

static UART_HandleTypeDef huart;

#define RX_SIZE 1024
static volatile uint8_t rx_ring[RX_SIZE];
static volatile uint16_t rx_head;
static uint16_t rx_tail;

static uint8_t frame[256];
static uint16_t frame_len;

void HAL_UART_MspInit(UART_HandleTypeDef *h)
{
	GPIO_InitTypeDef g = {0};
	(void)h;

	__HAL_RCC_PWR_CLK_ENABLE();
	HAL_PWREx_EnableVddIO2();       /* port G is powered from VddIO2 */
	__HAL_RCC_LPUART1_CLK_ENABLE();
	__HAL_RCC_GPIOG_CLK_ENABLE();

	g.Pin = GPIO_PIN_7 | GPIO_PIN_8;
	g.Mode = GPIO_MODE_AF_PP;
	g.Pull = GPIO_PULLUP;
	g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	g.Alternate = GPIO_AF8_LPUART1;
	HAL_GPIO_Init(GPIOG, &g);

	HAL_NVIC_SetPriority(LPUART1_IRQn, 0, 1);
	HAL_NVIC_EnableIRQ(LPUART1_IRQn);
}

void link_init(void)
{
	huart.Instance = LPUART1;
	huart.Init.BaudRate = 115200;
	huart.Init.WordLength = UART_WORDLENGTH_8B;
	huart.Init.StopBits = UART_STOPBITS_1;
	huart.Init.Parity = UART_PARITY_NONE;
	huart.Init.Mode = UART_MODE_TX_RX;
	huart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart) != HAL_OK)
		fatal();

	/* Receive by hand: one byte per RXNE interrupt into a ring buffer. */
	__HAL_UART_ENABLE_IT(&huart, UART_IT_RXNE);
}

void LPUART1_IRQHandler(void)
{
	uint32_t isr = LPUART1->ISR;

	if (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE))
		LPUART1->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
	if (isr & USART_ISR_RXNE_RXFNE) {
		uint8_t b = (uint8_t)LPUART1->RDR;
		uint16_t next = (rx_head + 1) % RX_SIZE;
		if (next != rx_tail) {
			rx_ring[rx_head] = b;
			rx_head = next;
		}
	}
}

static void put32(uint8_t *p, uint32_t v)
{
	p[0] = v >> 24;
	p[1] = v >> 16;
	p[2] = v >> 8;
	p[3] = v;
}

static uint32_t get32(const uint8_t *p)
{
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void send(uint32_t cmd, const uint8_t *payload, uint32_t len)
{
	uint8_t hdr[16];

	memcpy(hdr, "X!X!", 4);
	put32(hdr + 4, 16 + len);
	put32(hdr + 8, cmd);
	put32(hdr + 12, 0);
	HAL_UART_Transmit(&huart, hdr, sizeof(hdr), 100);
	if (len)
		HAL_UART_Transmit(&huart, (uint8_t *)payload, len, 500);
}

static void send_string(uint32_t cmd, const char *s)
{
	uint8_t buf[64];
	uint32_t n = strlen(s);

	put32(buf, n);
	memcpy(buf + 4, s, n + 1);
	send(cmd, buf, 4 + n + 1);
}

static void handle(uint32_t cmd, const uint8_t *payload, uint32_t len)
{
	switch (cmd) {
	case 0: {
		static const uint8_t ver[2] = {0, 1};
		send(3, ver, sizeof(ver));
		break;
	}
	case 1:
		send_string(2, "CODI:starlight-B4c2");
		break;
	case 240: {
		static char line[200];
		int n = stats_report(line, sizeof(line));
		send(240, (const uint8_t *)line, n);
		break;
	}
	case 242:   /* scripted drag; optional u32 seconds, default 30 */
		ui_bench_start(len >= 4 ? get32(payload) : 30);
		send(242, NULL, 0);
		break;
	case 241: {
		static char line[900];
		int n = stats_dump_log(line, sizeof(line));
		send(241, (const uint8_t *)line, n);
		break;
	}
	default:
		break;
	}
}

/* Collect bytes into frame[]; resynchronise on the magic. */
void link_poll(void)
{
	while (rx_tail != rx_head) {
		uint8_t b = rx_ring[rx_tail];
		rx_tail = (rx_tail + 1) % RX_SIZE;

		if (frame_len < 4) {
			if (b == (uint8_t)"X!X!"[frame_len])
				frame[frame_len++] = b;
			else
				frame_len = (b == 'X') ? 1 : 0;
			continue;
		}
		frame[frame_len++] = b;
		if (frame_len < 16)
			continue;

		uint32_t total = get32(frame + 4);
		if (total < 16 || total > sizeof(frame)) {
			frame_len = 0;   /* too long or bogus: drop and resync */
			continue;
		}
		if (frame_len == total) {
			handle(get32(frame + 8), frame + 16, total - 16);
			frame_len = 0;
		}
	}
}
