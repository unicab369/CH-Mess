#include <stdint.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"

// Separate buses allow both displays to use the same I2C address.
#define LEFT_SCL  PD6
#define LEFT_SDA  PD4
#define RIGHT_SCL PD0
#define RIGHT_SDA PC0
#define DISPLAY_ADDRESS 0x3C

static int display_scl;
static int display_sda;

// The fun_ssd1306 header uses one transport callback and one framebuffer.
uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_bb_send_data(DISPLAY_ADDRESS, display_scl, display_sda, data, length);
}

#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

static void draw_display(int scl, int sda, const char *title, const char *label) {
	display_scl = scl;
	display_sda = sda;
	memset(frame_buffer, 0, sizeof(frame_buffer));
	ssd1306_render_str(title, &font_7x5, 28, 12, ROTATE_0);
	ssd1306_render_rect(8, 8, 112, 32);
	ssd1306_render_str(label, &font_7x5, 38, 32, ROTATE_0);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	// display_scl = LEFT_SCL;
	// display_sda = LEFT_SDA;
	// i2c_bb_setup(LEFT_SCL, LEFT_SDA);
	// Delay_Us(20);
	// ssd1306_setup(0x8F);

	display_scl = RIGHT_SCL;
	display_sda = RIGHT_SDA;
	i2c_bb_setup(RIGHT_SCL, RIGHT_SDA);
	// Delay_Us(10);
	ssd1306_setup(0x8F);

	// draw_display(LEFT_SCL, LEFT_SDA, "DISPLAY ONE", "LEFT 222");
	draw_display(RIGHT_SCL, RIGHT_SDA, "DISPLAY TWO", "RIGHT");

	for (;;) {}
}
