#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "ch32fun.h"

#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"
#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

#define I2C_SCL PC2
#define I2C_SDA PC1
#define SSD1306_ADDRESS 0x3C

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	if (length < 2) return 1;

	i2c_bb_sendstart(I2C_SCL, I2C_SDA);
	int r = i2c_bb_sendbyte(SSD1306_ADDRESS << 1, I2C_SCL, I2C_SDA);
	if(r) return r;
	i2c_bb_sendbyte(data[0] == 0x00 ? 0x00 : 0x44, I2C_SCL, I2C_SDA);

	for (int i = 1; i < length; ++i) {
		if (i2c_bb_sendbyte(data[i], I2C_SCL, I2C_SDA)) return 1;
	}

	i2c_bb_sendstop(I2C_SCL, I2C_SDA);
	return 0;
}

int main(void) {
	SystemInit();
	funGpioInitAll();
	i2c_bb_setup(I2C_SCL, I2C_SDA);
	if (ssd1306_setup(0x8F)) return 1;

	ssd1306_render_str("BIT-BANG I2C", &font_7x5, 28, 12, ROTATE_0);
	ssd1306_render_rect(8, 8, 112, 32);

	char count_text[] = "0";
	uint32_t last_update = funSysTick32();
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

	for (;;) {
		uint32_t now = funSysTick32();

		if ((uint32_t)(now - last_update) >= Ticks_from_Ms(1000)) {
			last_update += Ticks_from_Ms(1000);
			count_text[0] = (count_text[0] == '9') ? '0' : count_text[0] + 1;
			memset(frame_buffer[4], 0, SSD1306_W);
			ssd1306_render_str(count_text, &font_7x5, 38, 32, ROTATE_0);
			ssd1306_displayPages(4, 4);
		}
	}
}
