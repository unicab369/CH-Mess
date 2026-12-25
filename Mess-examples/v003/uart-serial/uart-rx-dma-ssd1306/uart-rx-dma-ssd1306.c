#include <string.h>
#include <stdio.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_uart.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"
#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

#define UART_BAUD 115200

i2c_device_t display = {
	.clkr = I2C_CLK_100KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

static char received_line[RX_BUF_LEN + 1];
static uint8_t line_pending;

void UART_RX_ON_RECEIVE(const u8 *buf, u32 len) {
	if (len > RX_BUF_LEN) len = RX_BUF_LEN;
	while (len && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) len--;
	memcpy(received_line, buf, len);
	received_line[len] = '\0';
	line_pending = 1;
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	if (i2c_init(&display) != I2C_OK) return 1;
	printf("I2C init\r\n");
	if (ssd1306_setup(0x8F) != 0) return 1;
	printf("SSD1306 setup\r\n");

	ssd1306_render_str_line("RX RECEIVER", 0, 0, 1);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

	uart_setup(UART_BAUD);
	uart_dma_rx_setup();

	for (;;) {
		uart_dma_rx_task();

		if (line_pending) {
			memset(frame_buffer, 0, sizeof(frame_buffer));
			ssd1306_render_wrapped_str(received_line, 1, 0, 1, 1);
			ssd1306_displayPages(1, SSD1306_MAX_PAGE_IDX);
			line_pending = 0;
		}
	}
}
