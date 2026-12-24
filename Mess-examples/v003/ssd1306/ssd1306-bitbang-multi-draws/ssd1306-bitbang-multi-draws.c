#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"

#define SHARED_SCL PD6
#define SDA_LOADING PD4
#define SDA_MENU PD3
#define SDA_PLOT PD5
#define SDA_POLY PC0
#define DISPLAY_ADDRESS 0x3C

static int selected_sda;

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	if (length < 1) return 1;
	i2c_bb_sendstart(SHARED_SCL, selected_sda);
	if (i2c_bb_sendbyte(DISPLAY_ADDRESS << 1, SHARED_SCL, selected_sda)) return 1;
	for (int i = 0; i < length; ++i)
		if (i2c_bb_sendbyte(data[i], SHARED_SCL, selected_sda)) return 1;
	i2c_bb_sendstop(SHARED_SCL, selected_sda);
	return 0;
}

#include "../../../../Mess-libs/i2c/fun_ssd1306_graphic.h"

static void select_display(int sda) {
	selected_sda = sda;
	i2c_bb_setup(SHARED_SCL, sda);
	ssd1306_setup(0x8F);
	memset(frame_buffer, 0, sizeof(frame_buffer));
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	uint8_t loading_percent = 0;
	static const char *const items[] = { "START", "SETTINGS", "STATUS", "ABOUT", "EXIT" };
	menu_t menu = { .items = items, .total_count = 5, .start_page = 1, .position = 2, .visible_count = 5 };
	T_SSD1306_Plot plot = {
		.x_label = "X", .y_label = "PLOT", .origin_x = 8, .origin_y = 8,
		.x_max = 120, .y_max = 56, .x_tick_interval = 20, .y_tick_interval = 10,
	};
	T_Point samples[] = { { 12, 14 }, { 30, 34 }, { 48, 21 }, { 66, 44 }, { 84, 31 }, { 108, 45 } };
	T_Point triangles[5][3] = {
		{ { 64, 4 }, { 38, 52 }, { 90, 52 } },
		{ { 64, 4 }, { 90, 52 }, { 38, 52 } },
		{ { 90, 12 }, { 50, 58 }, { 30, 12 } },
		{ { 90, 52 }, { 38, 4 }, { 64, 58 } },
		{ { 38, 12 }, { 98, 34 }, { 38, 56 } },
	};
	uint8_t poly_step = 0;
	uint32_t next_update = funSysTick32();

	for (;;) {
		if ((int32_t)(funSysTick32() - next_update) < 0) continue;
		next_update += Ticks_from_Ms(100);

		select_display(SDA_LOADING);
		loading_percent = (loading_percent >= 100u) ? 0u : loading_percent + 10u;
		uint8_t progress_pixels = 0;
		ssd1306_render_str("LOADING BAR", &font_7x5, 26, 0, ROTATE_0);
		ssd1306_show_percent(12, 24, 16, 104, loading_percent, 1, &progress_pixels);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

		select_display(SDA_MENU);
		ssd1306_menu_move_wrap(&menu, 1);
		ssd1306_display_menu(&menu);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

		select_display(SDA_PLOT);
		for (uint8_t i = 0; i < sizeof(samples) / sizeof(samples[0]); ++i)
			samples[i].y = (uint8_t)(1u + ((samples[i].y + 7u) % 48u));
		ssd1306_render_plot_layout(&plot);
		ssd1306_render_graph_line(&plot, samples, sizeof(samples) / sizeof(samples[0]), 1);
		ssd1306_render_graph_markers(&plot, samples, sizeof(samples) / sizeof(samples[0]), 2);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

		select_display(SDA_POLY);
		ssd1306_render_poly_filled(triangles[poly_step], 3);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		poly_step = (poly_step + 1u) % 5u;
	}
}
