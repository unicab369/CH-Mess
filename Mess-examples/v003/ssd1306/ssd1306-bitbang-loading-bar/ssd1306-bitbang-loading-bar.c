#include <stdint.h>
#include <stdio.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"

#define I2C_SCL PC2
#define I2C_SDA PC1
#define SSD1306_ADDRESS 0x3Cu
#define BENCH_ROUNDS 3u

#include "../../../../Mess-libs/i2c/fun_ssd1306_graphic.h"

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	if (length < 1) return 1;
	i2c_bb_sendstart(I2C_SCL, I2C_SDA);
	if (i2c_bb_sendbyte(SSD1306_ADDRESS << 1, I2C_SCL, I2C_SDA)) return 1;
	for (int i = 0; i < length; ++i)
		if (i2c_bb_sendbyte(data[i], I2C_SCL, I2C_SDA)) return 1;
	i2c_bb_sendstop(I2C_SCL, I2C_SDA);
	return 0;
}

int main(void) {
	SystemInit();
	funGpioInitAll();
	i2c_bb_setup(I2C_SCL, I2C_SDA);
	Delay_Ms(1);
	if (ssd1306_setup(0x8F)) {
		printf("SSD1306 setup failed at 0x%02X\n", SSD1306_ADDRESS);
		return 1;
	}

	const uint8_t x = 12, y = 6, height = 13, width = 104;
	const uint8_t y_bar_x = 52, y_bar_y = 0, y_bar_height = SSD1306_H, y_bar_width = 24;
	uint8_t x_progress = 0, y_progress = 0;

	for (;;) {
		uint32_t horizontal_ticks = 0;
		for (uint8_t round = 0; round < BENCH_ROUNDS; ++round) {
			ssd1306_reset_progress(x, y, width, height, 1, &x_progress);
			uint32_t start_ticks = funSysTick32();

			for (uint8_t percent = 0; percent <= 100u; ++percent) {
				ssd1306_show_percent(x, y, height, width, percent, 1, &x_progress);
				Delay_Us(100);
			}
			horizontal_ticks += (uint32_t)(funSysTick32() - start_ticks);
		}
		printf("Bitbang landscape update: %lu SysTick ticks\n",
			(unsigned long)(horizontal_ticks / BENCH_ROUNDS));
		ssd1306_reset_progress(x, y, width, height, 1, &x_progress);

		uint32_t vertical_ticks = 0;
		for (uint8_t round = 0; round < BENCH_ROUNDS; ++round) {
			ssd1306_reset_progress(y_bar_x, y_bar_y, y_bar_width, y_bar_height, 0, &y_progress);
			uint32_t start_ticks = funSysTick32();

			for (uint8_t percent = 0; percent <= 100u; ++percent) {
				ssd1306_show_percent(y_bar_x, y_bar_y, y_bar_height, y_bar_width, percent, 0, &y_progress);
				Delay_Us(100);
			}

			vertical_ticks += (uint32_t)(funSysTick32() - start_ticks);
		}
		printf("Bitbang portrait update:   %lu SysTick ticks\n",
			(unsigned long)(vertical_ticks / BENCH_ROUNDS));
		ssd1306_reset_progress(y_bar_x, y_bar_y, y_bar_width, y_bar_height, 0, &y_progress);
	}
}
