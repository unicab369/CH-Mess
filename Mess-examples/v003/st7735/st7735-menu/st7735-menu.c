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

typedef struct {
	const char *const *items;
	uint8_t total_count;
	uint8_t visible_count;
	uint8_t position;
} TFT_Menu;

static void draw_menu_header(void) {
	textStyle_t text_style = { &font_8x8, ST_CYAN, ST_BLACK, ROTATE_0 };
	tft_draw_str("MAIN MENU", &text_style, 8, 4);
	tft_draw_hLine(8, 14, TFT_WIDTH - 16, ST_WHITE);
}

static uint8_t first_visible_item(const TFT_Menu *menu) {
	return menu->position >= menu->visible_count
		? menu->position - menu->visible_count + 1 : 0;
}

static void draw_menu_item(
	const TFT_Menu *menu, uint8_t row, uint8_t item_index, uint8_t selected
) {
	uint8_t y = 20 + row * 10;
	uint16_t background = selected ? ST_BLUE : ST_BLACK;
	tft_draw_rect_fill(8, y - 1, TFT_WIDTH - 16, 9, background);
	tft_set_background(background);
	textStyle_t text_style = { &font_8x8, ST_WHITE, background, ROTATE_0 };

	if (item_index < menu->total_count)
		tft_draw_str(menu->items[item_index], &text_style, 14, y);
}

static void draw_menu(const TFT_Menu *menu) {
	uint8_t first_item = first_visible_item(menu);
	for (uint8_t row = 0; row < menu->visible_count; ++row) {
		uint8_t item_index = first_item + row;
		draw_menu_item(menu, row, item_index,
					 item_index < menu->total_count && item_index == menu->position);
	}
	tft_set_background(ST_BLACK);
}

static void move_menu(TFT_Menu *menu, int8_t step) {
	if (!menu || !menu->total_count || !menu->visible_count || !step) return;

	uint8_t previous_position = menu->position;
	uint8_t previous_first = first_visible_item(menu);
	int16_t next_position = ((int16_t)menu->position + step) % menu->total_count;
	if (next_position < 0) next_position += menu->total_count;
	menu->position = next_position;

	uint8_t next_first = first_visible_item(menu);
	if (previous_first != next_first) {
		draw_menu(menu);
	} else {
		draw_menu_item(menu, previous_position - previous_first, previous_position, 0);
		draw_menu_item(menu, menu->position - next_first, menu->position, 1);
		tft_set_background(ST_BLACK);
	}
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	SPI_INIT();
	SPI_CONFIGURE_PINS(TFT_RESET, TFT_DC);
	SPI_RESET(TFT_RESET, 1);
	st7735_init(160, 80, TFT_CS);

	st7735_fill(ST_BLACK);
	draw_menu_header();

	uint32_t report_start = funSysTick32();
	uint32_t redraw_ticks_total = 0;
	uint32_t redraw_count = 0;
	TFT_Menu menu = {
		.items = menu_items,
		.total_count = sizeof(menu_items) / sizeof(menu_items[0]),
		.visible_count = 5,
		.position = 0
	};
	draw_menu(&menu);

	for (;;) {
		uint32_t start_ticks = funSysTick32();
		move_menu(&menu, 1);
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
