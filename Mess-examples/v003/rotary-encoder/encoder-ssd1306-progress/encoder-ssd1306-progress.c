#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"
#include "../../../../Mess-libs/modules/fun_encoder.h"

#define SSD1306_SHARED_FRAME_BUFFER
#include "../../../../Mess-libs/i2c/fun_ssd1306_graphic.h"

i2c_device_t display = {
	.clkr = I2C_CLK_400KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

// Send SSD1306 commands and framebuffer data over the configured I2C bus.
uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

encoder_t encoder = {
	.wrap_at_limit = 1,
};

// The progress bar leaves a one-pixel border around its fill area.
static const uint8_t bar_x = 12, bar_y = 38, bar_width = 90, bar_height = 12;
static uint8_t bar_progress = 0;
static uint8_t last_percent = 0;

void FUN_ENCODER_ON_READ(const encoder_t *encoder_state) {
	uint8_t percent = fun_encoder_position(encoder_state, ENC_0_TO_100);
	// show_progress only adds fill, so clear the old fill when turning backward.
	if (percent < last_percent)
		ssd1306_reset_progress(bar_x, bar_y, bar_width, bar_height, 1, &bar_progress);
	ssd1306_show_percent(bar_x, bar_y, bar_height, bar_width, percent, 1, &bar_progress);
	// Save the latest percentage for detecting reverse movement next time.
	last_percent = percent;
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

	// Draw the fixed label and outline once; progress updates redraw only the bar.
	memset(frame_buffer, 0, sizeof(frame_buffer));
	ssd1306_render_str_line("Encoder position", 1, 0, 1);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

	fun_encoder_setup(&encoder);
	ssd1306_show_progress_outline(bar_x, bar_y, bar_width, bar_height);
	ssd1306_show_percent(bar_x, bar_y, bar_height, bar_width, last_percent, 1, &bar_progress);
	uint32_t last_poll_ticks = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();
		// TIM2 counts edges in hardware; poll every millisecond to report changes.
		if (now - last_poll_ticks >= DELAY_MS_TIME) {
			fun_encoder_task(&encoder);
			last_poll_ticks = now;
		}
	}
}
