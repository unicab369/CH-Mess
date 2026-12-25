#include <stdint.h>
#include <stdio.h>

#include "ch32fun.h"
#define SSD1306_128X64
#include "../../../../Mess-libs/i2c/lib_i2c.h"
#include "../../../../Mess-libs/i2c/fun_ssd1306_mini.h"

static i2c_device_t display = {
	.clkr = I2C_CLK_100KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = SSD1306_MINI_ADDRESS,
	.regb = 1,
};

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

int main(void) {
	SystemInit();

	if (i2c_init(&display) != I2C_OK) return 1;
	if (ssd1306_mini_init()) {
		printf("SSD1306 init failed\n");
		return 1;
	}

	for (;;) {
		// Render text directly to page 0 with one blank column between letters.
		ssd1306_mini_clear();
		ssd1306_mini_str_line("HELLO SSD1306", 0, 8, 1);
		Delay_Ms(1000);

		// Clear the previous drawing before showing the next shape.
		ssd1306_mini_clear();
		// Draw a horizontal line across the middle of the display.
		ssd1306_mini_horLine(32, 8, 119);
		Delay_Ms(1000);

		ssd1306_mini_clear();
		// Draw a vertical line down the middle of the display.
		ssd1306_mini_verLine(64, 8, 55);
		Delay_Ms(1000);

		ssd1306_mini_clear();
		// Draw an outline rectangle.
		ssd1306_mini_rect(24, 12, 80, 40);
		Delay_Ms(1000);

		ssd1306_mini_clear();
		// Draw a filled rectangle.
		ssd1306_mini_rect_fill(32, 16, 64, 32);
		Delay_Ms(1000);

		ssd1306_mini_clear();
		// Draw a diagonal line from lower left to upper right.
		ssd1306_mini_line(12, 52, 116, 12);
		Delay_Ms(1000);
	}
}
