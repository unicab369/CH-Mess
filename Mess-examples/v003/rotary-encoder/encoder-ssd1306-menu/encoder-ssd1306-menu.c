#include <stdint.h>
#include <stdio.h>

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

encoder_t encoder = {
	.wrap_at_limit = 1,
};

static int16_t pending_counts;
static const int8_t COUNTS_PER_ITEM = 4;

void FUN_ENCODER_ON_READ(const encoder_t *encoder_state) {
	// Accumulate quadrature edges until one full encoder detent is reached.
	pending_counts += encoder_state->delta;
	int16_t items_to_move = pending_counts / COUNTS_PER_ITEM;
	if (items_to_move) {
		pending_counts -= items_to_move * COUNTS_PER_ITEM;
		ssd1306_menu_move_wrap(&menu, items_to_move);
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
	fun_encoder_setup(&encoder);
	uint32_t last_poll_ticks = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();
		if (now - last_poll_ticks >= DELAY_MS_TIME) {
			fun_encoder_task(&encoder);
			last_poll_ticks = now;
		}
	}
}
