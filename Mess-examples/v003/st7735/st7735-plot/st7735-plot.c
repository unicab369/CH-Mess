#include <stdint.h>
#include <stdio.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/spi/spi_port.h"
#include "../../../../Mess-libs/spi/fun_st7735.h"

#define TFT_CS    PA1
#define TFT_DC    PD4
#define TFT_RESET PA2

static const uint8_t plot_values[] = {
	0, 1, 3, 8, 15, 22, 31, 40,
	50, 60, 69, 78, 85, 92, 97, 99,
	100, 99, 97, 92, 85, 78, 69, 60,
	50, 40, 31, 22, 15, 8, 3, 1,
	0
};

typedef struct {
	uint16_t x;
	uint16_t y; // Origin height measured upward from the bottom of the display.
	uint16_t max_x_value;
	uint16_t max_y_value;
	uint16_t x_interval;
	uint16_t y_interval;
	const char *x_label;
	const char *y_label;
} PlotLayout;

// Draw a string rotated 90 degrees clockwise using the supplied font.
static void plot_print_vertical(
	const char *str, const font_t *font, uint16_t x, uint16_t y, uint16_t color
) {
	if (!str || !font || !font->width || !font->height) return;

	uint8_t glyph_bytes = font->row_major ? font->height : font->width;
	TFT_CS_LOW();
	while (*str) {
		uint8_t c = (uint8_t)*str++;
		if (c < 32 || c > 126) c = '.';
		const unsigned char *glyph = font->data + (uint16_t)(c - 32) * glyph_bytes;
		for (uint8_t glyph_y = 0; glyph_y < font->height; ++glyph_y) {
			for (uint8_t glyph_x = 0; glyph_x < font->width; ++glyph_x) {
				uint8_t row = font->row_major ? glyph[glyph_y] : glyph[glyph_x];
				uint8_t mask = font->row_major
					? (uint8_t)(0b10000000 >> glyph_x)
					: (uint8_t)(1 << glyph_y);
				if (row & mask)
					tft_render_pixel(x + font->height - 1 - glyph_y,
						y + glyph_x, color);
			}
		}
		y += font->width + font->spacing;
	}
	TFT_CS_HIGH();
}

// Draw axes and ticks using the origin and data ranges stored in the layout.
static uint8_t plot_setup(PlotLayout *plot) {
	if (!plot || !plot->max_x_value || !plot->max_y_value || !TFT_WIDTH ||
		plot->x >= TFT_WIDTH - 1 || plot->y >= TFT_HEIGHT
	) return 0;

	uint16_t pixel_width = TFT_WIDTH - 1 - plot->x;
	uint16_t origin_y = TFT_HEIGHT - 1 - plot->y;
	uint16_t pixel_height = origin_y;

	// Draw the axes from the origin to the plot's maximum screen coordinates.
	tft_draw_vLine(plot->x, 0, pixel_height + 1, ST_WHITE);
	tft_draw_hLine(plot->x, origin_y, pixel_width + 1, ST_WHITE);

	// Place x ticks
	if (plot->x_interval) {
		for (uint32_t value = plot->x_interval; value < plot->max_x_value;
			value += plot->x_interval) {
			int16_t tick_x = plot->x + pixel_width * value / plot->max_x_value;
			if (origin_y >= 2)
				tft_draw_vLine(tick_x, origin_y - 2, 3, ST_WHITE);
		}
	}

	// Place y ticks
	if (plot->y_interval) {
		for (uint32_t value = plot->y_interval; value < plot->max_y_value;
			value += plot->y_interval) {
			int16_t tick_y = origin_y - pixel_height * value / plot->max_y_value;
			tft_draw_hLine(plot->x, tick_y, 3, ST_WHITE);
		}
	}

	// Right-align the x label one pixel above the x-axis.
	if (plot->x_label && *plot->x_label) {
		uint16_t label_y = (origin_y > font_8x8.height)
							? origin_y - font_8x8.height - 1 : 0;
		tft_print_aligned(plot->x_label, &font_8x8, plot->x, label_y,
					pixel_width + 1, ST_WHITE, ALIGN_RIGHT);
	}

	// Put the rotated y label at the top of the y-axis.
	if (plot->y_label && *plot->y_label) {
		uint16_t label_x = plot->x >= font_8x8.height + 1
			? plot->x - font_8x8.height - 1 : plot->x + 1;
		plot_print_vertical(plot->y_label, &font_8x8, label_x, 0, ST_WHITE);
	}
	return 1;
}

int main(void) {
	SystemInit();
	funGpioInitAll();

	SPI_INIT();
	SPI_CONFIGURE_PINS(TFT_RESET, TFT_DC);
	SPI_RESET(TFT_RESET, 1);
	st7735_init(160, 80, TFT_CS);

	st7735_fill(ST_BLACK);
	tft_set_background(ST_BLACK);

	// Map each sample into the plot area and connect adjacent samples.
	uint8_t sample_count = sizeof(plot_values) / sizeof(plot_values[0]);
	PlotLayout plot = {
		.x = 0,
		.y = 0,
		.max_x_value = sample_count - 1,
		.max_y_value = 100,
		.x_interval = 5,
		.y_interval = 15,
		.x_label = "Time",
		.y_label = "Price"
	};

	uint32_t start_ticks = funSysTick32();
	if (!plot_setup(&plot)) {
		printf("plot: invalid layout x=%d y=%d\n", (int)plot.x, (int)plot.y);
		for (;;) {}
	}

	uint32_t ticks = funSysTick32() - start_ticks;
	printf("plot setup: %luK ticks\n", (unsigned long)((ticks + 500) / 1000));

	int16_t previous_x = plot.x;
	uint16_t pixel_width = TFT_WIDTH - 1 - plot.x;
	uint16_t origin_y = TFT_HEIGHT - 1 - plot.y;
	uint16_t pixel_height = origin_y;
	int16_t previous_y = origin_y - pixel_height * plot_values[0] / plot.max_y_value;

	start_ticks = funSysTick32();
	for (uint8_t i = 1; i < sample_count; ++i) {
		int16_t x = plot.x + pixel_width * i / plot.max_x_value;
		int16_t y = origin_y - pixel_height * plot_values[i] / plot.max_y_value;
		tft_draw_line(previous_x, previous_y, x, y, ST_GREEN, 1);
		previous_x = x;
		previous_y = y;
	}
	ticks = funSysTick32() - start_ticks;
	printf("plot curve: %luK ticks\n", (unsigned long)((ticks + 500) / 1000));

	for (;;) {
		Delay_Ms(1000);
	}
}
