#include <stdint.h>
#include "ch32fun.h"

#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"
#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

// Default wiring: SCL on PC2, SDA on PC1. Use pull-up resistors on both lines.
#define I2C_SCL PC2
#define I2C_SDA PC1
#define SSD1306_ADDRESS 0x3Cu

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	uint8_t failed = 0;
	i2c_bb_sendstart(I2C_SCL, I2C_SDA);
	failed |= i2c_bb_sendbyte(SSD1306_ADDRESS << 1, I2C_SCL, I2C_SDA);
	for (int i = 0; i < length; ++i)
		failed |= i2c_bb_sendbyte(data[i], I2C_SCL, I2C_SDA);
	i2c_bb_sendstop(I2C_SCL, I2C_SDA);
	return failed;
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	funPinMode(I2C_SCL, GPIO_CFGLR_OUT_10Mhz_PP);
	funPinMode(I2C_SDA, GPIO_CFGLR_OUT_10Mhz_PP);
	funDigitalWrite(I2C_SCL, 1);
	funDigitalWrite(I2C_SDA, 1);

	if (ssd1306_setup(0x8F)) return 1;

	ssd1306_render_str("BIT-BANG I2C 4444", &font_7x5, 10, 12, ROTATE_0);
	ssd1306_render_rect(8, 8, 112, 32);
	ssd1306_render_str("CH32V003", &font_7x5, 32, 32, ROTATE_0);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

	for (;;) {}
}
