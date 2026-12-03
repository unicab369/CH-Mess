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

static const point16_t plot_point_values[] = {
	{0, 12}, {4, 24}, {8, 20}, {12, 43},
	{16, 38}, {20, 68}, {24, 57}, {28, 86}, {32, 76}
};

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
		.config = TFT_PLOT_LINES | TFT_PLOT_POINTS,
		.x_label = "Time",
		.y_label = "Price",
	};

	uint32_t start_ticks = funSysTick32();
	if (!tft_draw_plot_layout(&plot)) {
		printf("plot: invalid layout x=%d y=%d\n", (int)plot.x, (int)plot.y);
		for (;;) {}
	}

	uint32_t ticks = funSysTick32() - start_ticks;
	printf("plot setup: %lu ticks\n", (unsigned long)ticks);

	const uint16_t point_capacity = sizeof(plot_point_values) / sizeof(plot_point_values[0]);
	point16_t point_storage[sizeof(plot_point_values) / sizeof(plot_point_values[0])];
	TFT_PlotPointBuffer point_buffer = {
		.points = point_storage,
		.capacity = point_capacity
	};
	for (uint16_t i = 0; i < point_capacity; ++i)
		tft_add_point(&point_buffer, plot_point_values[i]);

	start_ticks = funSysTick32();
	tft_draw_plot_points(&plot, &point_buffer, ST_RED);
	ticks = funSysTick32() - start_ticks;
	printf("plot points: %lu ticks\n", (unsigned long)ticks);

	uint16_t point_x = 0;
	uint8_t value_index = 0;
	uint32_t report_start = funSysTick32();
	uint32_t update_ticks_total = 0;
	uint32_t update_count = 0;
	for (;;) {
		uint16_t point_y = 15 +
			(uint32_t)plot_values[value_index] * (plot.max_y_value - 15) / 100;
		point16_t new_point = { point_x, point_y };
		start_ticks = funSysTick32();
		tft_add_plot_point(&plot, &point_buffer, new_point, ST_BLACK, ST_RED);
		ticks = funSysTick32() - start_ticks;
		update_ticks_total += ticks;
		++update_count;

		point_x = (point_x + 1) % (plot.max_x_value + 1);
		value_index = (value_index + 1) % sample_count;

		if (funSysTick32() - report_start >= FUNCONF_SYSTEM_CORE_CLOCK / 4) {
			printf("plot update: %lu ticks avg, %lu updates/s\n",
				(unsigned long)(update_ticks_total / update_count),
				(unsigned long)(update_count * 4));
			report_start = funSysTick32();
			update_ticks_total = 0;
			update_count = 0;
		}

		Delay_Ms(100);
	}
}
