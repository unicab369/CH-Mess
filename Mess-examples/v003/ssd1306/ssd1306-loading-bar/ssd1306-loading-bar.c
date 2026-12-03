#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define SSD1306_SHARED_FRAME_BUFFER
#define BENCH_ROUNDS 3u

i2c_device_t display = {
	.clkr = I2C_CLK_100KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

#include "../../../../Mess-libs/i2c/fun_ssd1306_graphic.h"

uint8_t SSD1306_CMD(uint8_t command) {
	uint8_t packet[] = { 0x00, command };
	return i2c_write_raw(&display, packet, sizeof(packet));
}

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

int main(void) {
	SystemInit();
	if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
		printf("SSD1306 not found at 0x%02X\n", display.addr);
		return 1;
	}

	ssd1306_setup(0x8F);
	const uint8_t x = 12, y = 6, height = 13, width = 104;
	const uint8_t y_bar_x = 52, y_bar_y = 0, y_bar_height = SSD1306_H, y_bar_width = 24;
	uint8_t x_progress = 0, y_progress = 0;

	for (;;) {
		uint32_t horizontal_ticks = 0;
		for (uint8_t round = 0; round < BENCH_ROUNDS; ++round) {
			ssd1306_reset_progress(x, y, width, height, 1, &x_progress);
			uint32_t start_ticks = funSysTick32();
			for (uint8_t percent = 0; percent <= 100u; ++percent)
				ssd1306_show_percent(x, y, height, width, percent, 1, &x_progress);
			horizontal_ticks += (uint32_t)(funSysTick32() - start_ticks);
		}
		printf("Landscape loading bar: %lu SysTick ticks\n",
			(unsigned long)(horizontal_ticks / BENCH_ROUNDS));
		ssd1306_reset_progress(x, y, width, height, 1, &x_progress);

		uint32_t vertical_ticks = 0;
		for (uint8_t round = 0; round < BENCH_ROUNDS; ++round) {
			ssd1306_reset_progress(y_bar_x, y_bar_y, y_bar_width, y_bar_height, 0, &y_progress);
			uint32_t start_ticks = funSysTick32();
			for (uint8_t percent = 0; percent <= 100u; ++percent)
				ssd1306_show_percent(y_bar_x, y_bar_y, y_bar_height, y_bar_width,
					percent, 0, &y_progress);
			vertical_ticks += (uint32_t)(funSysTick32() - start_ticks);
		}
		printf("Portrait loading bar:   %lu SysTick ticks\n",
			(unsigned long)(vertical_ticks / BENCH_ROUNDS));
		ssd1306_reset_progress(y_bar_x, y_bar_y, y_bar_width, y_bar_height, 0, &y_progress);
	}
}
