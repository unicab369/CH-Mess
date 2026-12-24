#include <stdint.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"
#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

i2c_device_t display = {
	.clkr = I2C_CLK_100KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

int main(void) {
	SystemInit();
	if (i2c_init(&display) != I2C_OK) return 1;
	if (ssd1306_setup(0x8F)) return 1;

	ssd1306_render_str("SSD1306 BASIC 444", &font_7x5, 18, 12, ROTATE_0);
	ssd1306_render_rect(8, 8, 112, 32);
	ssd1306_render_str("CH32V003", &font_7x5, 32, 32, ROTATE_0);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

	for (;;) {}
}
