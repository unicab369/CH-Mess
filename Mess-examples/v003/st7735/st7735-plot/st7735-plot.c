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

static const point16_t plot_points[] = {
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
	if (!tft_plot_setup(&plot)) {
		printf("plot: invalid layout x=%d y=%d\n", (int)plot.x, (int)plot.y);
		for (;;) {}
	}

	uint32_t ticks = funSysTick32() - start_ticks;
	printf("plot setup: %lu ticks\n", (unsigned long)ticks);

	start_ticks = funSysTick32();
	tft_plot_value(&plot, plot_values, sample_count, ST_GREEN);
	ticks = funSysTick32() - start_ticks;
	printf("plot curve: %lu ticks\n", (unsigned long)ticks);

	start_ticks = funSysTick32();
	tft_plot_points(&plot, plot_points,
			 sizeof(plot_points) / sizeof(plot_points[0]), ST_YELLOW);
	ticks = funSysTick32() - start_ticks;
	printf("plot points: %lu ticks\n", (unsigned long)ticks);

	for (;;) {
		Delay_Ms(1000);
	}
}
