#include <stdint.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"

// Separate buses allow both displays to use the same I2C address.
#define LEFT_SCL  PD6
#define LEFT_SDA  PD4
#define RIGHT_SCL PD0
#define RIGHT_SDA PC0
#define DISPLAY_ADDRESS 0x3C

static int selected_scl;
static int selected_sda;

// The fun_ssd1306 header uses one transport callback and one framebuffer.
uint8_t SSD1306_DATA(uint8_t *data, int length) {
	if (length < 2) return 1;
	i2c_bb_sendstart(selected_scl, selected_sda);
	int r = i2c_bb_sendbyte(DISPLAY_ADDRESS << 1, selected_scl, selected_sda);
	if(r) return r;

	i2c_bb_sendbyte(data[0] == 0x00 ? 0x00 : 0x44, selected_scl, selected_sda);
	for (int i = 1; i < length; ++i) {
		if (i2c_bb_sendbyte(data[i], selected_scl, selected_sda)) return 1;
	}

	i2c_bb_sendstop(selected_scl, selected_sda);
	return 0;
}

#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

static void draw_display(int scl, int sda, const char *title, const char *label) {
	selected_scl = scl;
	selected_sda = sda;
	memset(frame_buffer, 0, sizeof(frame_buffer));
	ssd1306_render_str(title, &font_7x5, 28, 12, ROTATE_0);
	ssd1306_render_rect(8, 8, 112, 32);
	ssd1306_render_str(label, &font_7x5, 38, 32, ROTATE_0);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	// selected_scl = LEFT_SCL;
	// selected_sda = LEFT_SDA;
	// i2c_bb_setup(LEFT_SCL, LEFT_SDA);
	// Delay_Ms(1);
	// if (ssd1306_setup(0x8F)) return 1;

	selected_scl = RIGHT_SCL;
	selected_sda = RIGHT_SDA;
	i2c_bb_setup(RIGHT_SCL, RIGHT_SDA);
	Delay_Ms(1);
	if (ssd1306_setup(0x8F)) return 1;

	// draw_display(LEFT_SCL, LEFT_SDA, "DISPLAY ONE", "LEFT");
	draw_display(RIGHT_SCL, RIGHT_SDA, "DISPLAY TWO", "RIGHT");

	for (;;) {}
}
