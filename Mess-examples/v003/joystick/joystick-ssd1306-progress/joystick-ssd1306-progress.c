#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"
#include "../../../../Mess-libs/modules/fun_joystick.h"

#define SSD1306_SHARED_FRAME_BUFFER
#include "../../../../Mess-libs/i2c/fun_ssd1306_graphic.h"

i2c_device_t display = {
	.clkr = I2C_CLK_400KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

joystick_conf joystick;

static const uint8_t bar_x = 20, bar_width = 90, bar_height = 8;
static const uint8_t x_bar_y = 24, y_bar_y = 48;
static uint8_t x_progress, y_progress;
static uint8_t last_x_percent, last_y_percent;

void FUN_JOYSTICK_ON_READ(const joystick_conf *config, uint16_t x, uint16_t y) {
	(void)config;
	uint8_t x_percent = x;
	uint8_t y_percent = y;

	if (x_percent < last_x_percent)
		ssd1306_reset_progress(bar_x, x_bar_y, bar_width, bar_height, 1, &x_progress);
	if (y_percent < last_y_percent)
		ssd1306_reset_progress(bar_x, y_bar_y, bar_width, bar_height, 1, &y_progress);

	ssd1306_show_percent(bar_x, x_bar_y, bar_height, bar_width, x_percent, 1, &x_progress);
	ssd1306_show_percent(bar_x, y_bar_y, bar_height, bar_width, y_percent, 1, &y_progress);
	last_x_percent = x_percent;
	last_y_percent = y_percent;
}

int main(void) {
	SystemInit();
	funGpioInitAll();
	if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
		printf("SSD1306 not found at 0x%02X\n", display.addr);
		return 1;
	}
	if (ssd1306_setup(0x8F) != 0) {
		printf("SSD1306 setup failed\n");
		return 1;
	}

	memset(frame_buffer, 0, sizeof(frame_buffer));
	ssd1306_render_str_line("Joystick X/Y", 1, 0, 1);
	ssd1306_render_str_line("X", 3, 0, 1);
	ssd1306_render_str_line("Y", 6, 0, 1);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

	ssd1306_show_progress_outline(bar_x, x_bar_y, bar_width, bar_height);
	ssd1306_show_progress_outline(bar_x, y_bar_y, bar_width, bar_height);
	fun_joystick_setup(&joystick, 0, 100);

	uint32_t last_poll_ticks = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();
		if (now - last_poll_ticks >= DELAY_MS_TIME) {
			fun_joystick_task(&joystick);
			last_poll_ticks = now;
		}
	}
}
