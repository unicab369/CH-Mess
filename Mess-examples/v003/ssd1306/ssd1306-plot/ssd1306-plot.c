#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define SSD1306_SHARED_FRAME_BUFFER
#define SAMPLE_PERIOD_MS 10u
#define BENCH_REPORT_INTERVAL 80u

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

static const T_Point samples[] = {
	{ 11, 12 }, { 25, 21 }, { 39, 17 }, { 53, 34 },
	{ 67, 28 }, { 81, 42 }, { 95, 38 }, { 109, 50 }
};
static const T_Point swapped_samples[] = {
	{ 10, 8 }, { 15, 22 }, { 20, 35 }, { 25, 48 },
	{ 30, 60 }, { 35, 76 }, { 40, 92 }, { 55, 90 }
};

#define MOVING_PLOT_WIDTH 120u
static uint32_t sample_count;
static int8_t sample_step = 5;
static uint8_t sample_y[MOVING_PLOT_WIDTH];
static uint8_t visible_samples = 1;

static uint8_t advance_sample(uint8_t value) {
	if ((sample_step > 0 && value >= 55u) || (sample_step < 0 && value <= 5u))
		sample_step = -sample_step;
	++sample_count;
	return (uint8_t)(value + sample_step);
}

static T_SSD1306_Plot plot = {
	.x_label = "Sample X",
	.y_label = "title",
	.origin_x = 5,
	.origin_y = 5,
	.x_max = 120,
	.y_max = 60,
	.x_tick_interval = 14,
	.y_tick_interval = 8,
};

int main(void) {
	SystemInit();
	if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
		printf("SSD1306 not responding\n");
		return 1;
	}
	if (ssd1306_setup(0x8F) != 0) {
		printf("SSD1306 setup failed\n");
		return 1;
	}
	memset(frame_buffer, 0, sizeof(frame_buffer));
	uint32_t layout_start = funSysTick32();
	if (!ssd1306_render_plot_layout(&plot)) {
		printf("Invalid SSD1306 plot layout\n");
		return 1;
	}

	uint32_t layout_ticks = (uint32_t)(funSysTick32() - layout_start);
	printf("ssd1306_render_plot_layout: %lu SysTick ticks\n", (unsigned long)layout_ticks);
	const uint8_t sample_count = sizeof(samples) / sizeof(samples[0]);

	ssd1306_render_graph_bars(&plot, samples, sample_count, 2);
	ssd1306_render_graph_line(&plot, samples, sample_count, 1);
	ssd1306_render_graph_markers(&plot, samples, sample_count, 2);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	Delay_Ms(1000);

	plot.swap_axes = 1;
	memset(frame_buffer, 0, sizeof(frame_buffer));
	ssd1306_render_plot_layout(&plot);
	const uint8_t swapped_sample_count = sizeof(swapped_samples) / sizeof(swapped_samples[0]);
	ssd1306_render_graph_bars(&plot, swapped_samples, swapped_sample_count, 2);
	ssd1306_render_graph_line(&plot, swapped_samples, swapped_sample_count, 1);
	ssd1306_render_graph_markers(&plot, swapped_samples, swapped_sample_count, 2);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	Delay_Ms(1000);

	// Continue with a moving point plot after showing both static plots.
	plot.swap_axes = 0;
	plot.x_label = 0;
	plot.y_label = 0;
	plot.origin_x = 4;
	plot.origin_y = 5;
	plot.x_max = 124;
	plot.y_max = 60;
	plot.x_tick_interval = 20;
	plot.y_tick_interval = 10;
	uint8_t sample_value = 30;
	memset(frame_buffer, 0, sizeof(frame_buffer));
	if (!ssd1306_render_plot_layout(&plot)) return 1;
	sample_y[0] = sample_value;
	ssd1306_render_pixel((uint8_t)(plot.origin_x + 1u), (uint8_t)(plot.y_max - sample_value));
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	uint32_t next_sample = funSysTick32() + SAMPLE_PERIOD_MS * DELAY_MS_TIME;
	uint32_t render_ticks_total = 0;
	uint32_t display_ticks_total = 0;
	uint16_t benchmark_updates = 0;

	while (1) {
		if ((int32_t)(funSysTick32() - next_sample) >= 0) {
			sample_value = advance_sample(sample_value);
			next_sample += SAMPLE_PERIOD_MS * DELAY_MS_TIME;

			uint32_t render_start = funSysTick32();
			if (visible_samples < MOVING_PLOT_WIDTH)
				++visible_samples;
			else
				memmove(sample_y, sample_y + 1u, MOVING_PLOT_WIDTH - 1u);
			sample_y[visible_samples - 1u] = sample_value;

			memset(frame_buffer, 0, sizeof(frame_buffer));
			ssd1306_render_plot_layout(&plot);
			for (uint8_t i = 0; i < visible_samples; ++i)
				ssd1306_render_pixel((uint8_t)(plot.origin_x + 1u + i),
					(uint8_t)(plot.y_max - sample_y[i]));
			uint32_t render_ticks = (uint32_t)(funSysTick32() - render_start);

			uint32_t display_start = funSysTick32();
			ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
			uint32_t display_ticks = (uint32_t)(funSysTick32() - display_start);
			render_ticks_total += render_ticks;
			display_ticks_total += display_ticks;
			if (++benchmark_updates == BENCH_REPORT_INTERVAL) {
				printf("Moving plot avg over %u updates (%lu samples): render %lu ticks, display %lu ticks\n",
					(unsigned)benchmark_updates, (unsigned long)sample_count,
					(unsigned long)(render_ticks_total / benchmark_updates),
					(unsigned long)(display_ticks_total / benchmark_updates));
				render_ticks_total = 0;
				display_ticks_total = 0;
				benchmark_updates = 0;
				next_sample = funSysTick32() + SAMPLE_PERIOD_MS * DELAY_MS_TIME;
			}
		}
	}
}
