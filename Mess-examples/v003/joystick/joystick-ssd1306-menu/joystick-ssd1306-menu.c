#include <stdint.h>
#include <stdio.h>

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

static const char *const menu_items[] = {
	"START", "SETTINGS", "ABOUT", "DISPLAY", "SOUND",
	"NETWORK", "TOOLS", "STATUS", "HELP", "EXIT",
};

static menu_t menu = {
	.items = menu_items,
	.total_count = sizeof(menu_items) / sizeof(menu_items[0]),
	.start_page = 1,
	.position = 0,
	.visible_count = 6,
};

static joystick_conf joystick;
static uint8_t x_neutral = 1, y_neutral = 1;

void FUN_JOYSTICK_ON_READ(const joystick_conf *config, uint16_t x, uint16_t y) {
	(void)config;

	// Move once per axis when the stick leaves center; return to re-arm that axis.
	if (x_neutral && x < 30) {
		ssd1306_menu_move_wrap(&menu, -1);
		x_neutral = 0;
	} else if (x_neutral && x > 70) {
		ssd1306_menu_move_wrap(&menu, 1);
		x_neutral = 0;
	} else if (x >= 40 && x <= 60) {
		x_neutral = 1;
	}

	if (y_neutral && y < 30) {
		ssd1306_menu_move_wrap(&menu, -1);
		y_neutral = 0;
	} else if (y_neutral && y > 70) {
		ssd1306_menu_move_wrap(&menu, 1);
		y_neutral = 0;
	} else if (y >= 40 && y <= 60) {
		y_neutral = 1;
	}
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

	ssd1306_display_menu(&menu);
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
