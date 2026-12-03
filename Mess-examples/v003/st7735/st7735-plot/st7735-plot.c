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
	if (!tft_plot_setup(&plot)) {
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
