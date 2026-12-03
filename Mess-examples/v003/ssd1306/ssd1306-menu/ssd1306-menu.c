#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define SSD1306_SHARED_FRAME_BUFFER

i2c_device_t display = {
	.clkr = I2C_CLK_600KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

#include "../../../../Mess-libs/i2c/fun_ssd1306_graphic.h"

uint8_t SSD1306_CMD(uint8_t command) {
	uint8_t packet[] = { 0x00, command };
	return i2c_write_raw(&display, packet, sizeof(packet));
}

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

int main(void) {
	static const char *const items[] = {
		"START", "SETTINGS", "ABOUT", "DISPLAY", "SOUND",
		"NETWORK", "TOOLS", "STATUS", "HELP", "EXIT",
	};
	static const char *const other_items[] = {
		"HOME", "STATUS", "SENSORS", "BATTERY", "TEMPERATURE",
		"FIRMWARE", "DIAGNOSTICS", "ABOUT",
	};
	T_Menu menus[] = {
		{
			.items = items,
			.total_count = sizeof(items) / sizeof(items[0]),
			.start_page = 1,
			.position = 0,
			.visible_count = 6,
		},
		{
			.items = other_items,
			.total_count = sizeof(other_items) / sizeof(other_items[0]),
			.start_page = 1,
			.position = 0,
			.visible_count = 6,
		},
	};

	uint8_t active_menu = 0;
	uint8_t completed_rounds = 0;
	T_Menu *menu = &menus[active_menu];

	SystemInit();
	if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
		printf("SSD1306 not found at 0x%02X\n", display.addr);
		return 1;
	}

	ssd1306_setup(0xFF);
	ssd1306_display_menu(menu);

	for (;;) {
		Delay_Ms(200);
		uint8_t at_last_item = menu->position == menu->total_count - 1u;
		int8_t offset = at_last_item ? -(int8_t)menu->position : 1;

		uint32_t start_ticks = funSysTick32();
		ssd1306_menu_move(menu, offset);
		uint32_t elapsed_ticks = (uint32_t)(funSysTick32() - start_ticks);
		printf("Menu move: %lu SysTick ticks\n", (unsigned long)elapsed_ticks);

		if (at_last_item) ++completed_rounds;
		if (completed_rounds == 1u && menu->position >= menu->total_count / 2u) {
			active_menu ^= 1u;
			completed_rounds = 0;
			menu = &menus[active_menu];
			menu->position = 0;
			ssd1306_display_menu(menu);
		}
	}
}
