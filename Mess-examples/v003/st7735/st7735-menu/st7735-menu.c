#include <stdint.h>
#include <stdio.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/spi/spi_port.h"
#include "../../../../Mess-libs/spi/fun_st7735.h"

#define TFT_CS    PA1
#define TFT_DC    PD4
#define TFT_RESET PA2

static const char *const menu_items[] = {
	"Status",
	"Sensors",
	"Settings",
	"Display",
	"Network",
	"Storage",
	"About",
	"Restart"
};

int main(void) {
	SystemInit();
	funGpioInitAll();

	SPI_INIT();
	SPI_CONFIGURE_PINS(TFT_RESET, TFT_DC);
	SPI_RESET(TFT_RESET, 1);
	st7735_init(160, 80, TFT_CS, ST_BLACK);
	// tft_set_mode(3);
	textStyle_t header_style = { &font_8x8, ST_CYAN, ST_BLACK, ROTATE_0 };

	uint32_t report_start = funSysTick32();
	uint32_t redraw_ticks_total = 0;
	uint32_t redraw_count = 0;

	TFT_Menu menu = {
		.items = menu_items,
		.style = { &font_8x8, ST_WHITE, ST_BLACK, ROTATE_0 },
		.row_spacing = 2,
		.total_count = sizeof(menu_items) / sizeof(menu_items[0]),
		.visible_count = 5,
		.index = 0,
		.selected_color = ST_BLUE
	};
	tft_draw_menu_header("MAIN MENU", &header_style, 8, 4);
	tft_draw_menu(&menu);

	for (;;) {
		uint32_t start_ticks = funSysTick32();
		tft_move_menu(&menu, 1);
		uint32_t ticks = funSysTick32() - start_ticks;
		redraw_ticks_total += ticks;
		++redraw_count;

		uint32_t now = funSysTick32();
		if ((uint32_t)(now - report_start) >= FUNCONF_SYSTEM_CORE_CLOCK / 2) {
			printf("menu redraw: %lu ticks avg, %lu redraws/s\n",
				(unsigned long)(redraw_ticks_total / redraw_count),
				(unsigned long)(redraw_count * 4));
			redraw_ticks_total = 0;
			redraw_count = 0;
			report_start = now;
		}

		Delay_Ms(250);
	}
}
