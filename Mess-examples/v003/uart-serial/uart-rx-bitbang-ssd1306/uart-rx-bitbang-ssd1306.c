#include <string.h>
#include <stdio.h>
#include "ch32fun.h"

#include "../../../../Mess-libs/modules/fun_uart_bitbang.h"
#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"
#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

#define UART_RX_PIN PD6
#define UART_BAUD 115200

#define I2C_SCL PC2
#define I2C_SDA PC1
#define SSD1306_ADDRESS 0x3C

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_bb_write(SSD1306_ADDRESS, data, length, I2C_SCL, I2C_SDA);
}

int main(void) {
	uint32_t bit_ticks = (FUNCONF_SYSTEM_CORE_CLOCK + (UART_BAUD >> 1)) / UART_BAUD;
	char line[64];

	SystemInit();
	funGpioInitAll();
	i2c_bb_setup(I2C_SCL, I2C_SDA);
	funPinMode(UART_RX_PIN, GPIO_CNF_IN_FLOATING);
	if (ssd1306_setup(0x8F) != 0) return 1;
	printf("SSD1306 init.");

	ssd1306_render_str_line("UART RX", 0, 0, 1);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

	for (;;) {
		uint32_t line_len = uart_bitbang_rx_line(UART_RX_PIN, bit_ticks, line, sizeof(line));
		while (line_len && (line[line_len - 1] == '\n' || line[line_len - 1] == '\r')) {
			line[--line_len] = '\0';
		}

		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_str_line("UART RX", 0, 0, 1);
		ssd1306_render_wrapped_str(line, 1, 0, 1, 1);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	}
}
