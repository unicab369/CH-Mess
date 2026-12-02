#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define SSD1306_SHARED_FRAME_BUFFER

i2c_device_t display = {
	.clkr = I2C_CLK_100KHZ,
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
	uint8_t packet[33];
	if (length < 0 || length > 32) return I2C_ERR_OVR;
	packet[0] = 0x40;
	memcpy(packet + 1, data, (size_t)length);
	return i2c_write_raw(&display, packet, (size_t)length + 1);
}

#define SAMPLE_PERIOD_MS 10
#define BENCH_REPORT_INTERVAL 80

#define PLOT_X_ORIGIN 4u
#define PLOT_Y_ORIGIN 5u
#define PLOT_X_MAX 124u
#define PLOT_Y_MAX 60u
#define PLOT_WIDTH (PLOT_X_MAX - PLOT_X_ORIGIN)

static uint32_t sample_count;
static uint8_t sample_value = 30;
static int8_t sample_step = 5;
static uint8_t sample_y[PLOT_WIDTH];
static uint8_t visible_samples = 1;

static T_SSD1306_Plot plot = {
	.x_label = 0,
	.y_label = 0,
	.origin_x = PLOT_X_ORIGIN,
	.origin_y = PLOT_Y_ORIGIN,
	.x_max = PLOT_X_MAX,
	.y_max = PLOT_Y_MAX,
	.x_tick_interval = 20,
	.y_tick_interval = 10,
};

// Clear only the plot interior, leaving the axes and tick marks in place.
static void clear_plot_area(void) {
	uint8_t left = (uint8_t)(plot.origin_x + 1u);
	uint8_t right = plot.x_max;
	for (uint8_t page = (uint8_t)(plot.origin_y >> 3);
		page <= (plot.y_max >> 3); ++page) {
		uint8_t mask = 0xFFu;
		if (page == (plot.origin_y >> 3))
			mask &= (uint8_t)(0xFFu << (plot.origin_y & 7u));
		if (page == (plot.y_max >> 3))
			mask &= (uint8_t)((1u << (plot.y_max & 7u)) - 1u);
		if (!mask) continue;

		if (mask == 0xFFu)
			memset(&frame_buffer[page][left], 0, (size_t)(right - left + 1u));
		else
			for (uint8_t x = left; x <= right; ++x)
				frame_buffer[page][x] &= (uint8_t)~mask;
	}
}

static void advance_sample(void) {
	if ((sample_step > 0 && sample_value >= 55u)
		|| (sample_step < 0 && sample_value <= 5u))
		sample_step = -sample_step;
	sample_value = (uint8_t)(sample_value + sample_step);
	++sample_count;
}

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
	if (!ssd1306_render_plot_layout(&plot)) {
		printf("Invalid SSD1306 plot layout\n");
		return 1;
	}
	sample_y[0] = sample_value;
	ssd1306_render_point((uint8_t)(plot.origin_x + 1u),(uint8_t)(plot.y_max - sample_y[0]));
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	uint32_t next_sample = funSysTick32() + SAMPLE_PERIOD_MS * DELAY_MS_TIME;
	uint32_t render_ticks_total = 0;
	uint32_t display_ticks_total = 0;
	uint16_t benchmark_updates = 0;

	while (1) {
		// Wait until the next sample is due.
		if ((int32_t)(funSysTick32() - next_sample) >= 0) {
			// Generate the next value and schedule the following sample.
			advance_sample();
			next_sample += SAMPLE_PERIOD_MS * DELAY_MS_TIME;

			// Append the new value; shift stored values left once the plot is full.
			uint32_t render_start = funSysTick32();
			if (visible_samples < PLOT_WIDTH)
				++visible_samples;
			else
				memmove(sample_y, sample_y + 1u, PLOT_WIDTH - 1u);
			sample_y[visible_samples - 1u] = sample_value;

			// Clear old points and redraw the visible samples inside the fixed axes.
			clear_plot_area();
			for (uint8_t i = 0; i < visible_samples; ++i)
				ssd1306_render_point((uint8_t)(plot.origin_x + 1u + i),
					(uint8_t)(plot.y_max - sample_y[i]));
			uint32_t render_ticks = (uint32_t)(funSysTick32() - render_start);

			// Send the framebuffer and measure the I2C transfer separately.
			uint32_t display_start = funSysTick32();
			ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
			uint32_t display_ticks = (uint32_t)(funSysTick32() - display_start);
			render_ticks_total += render_ticks;
			display_ticks_total += display_ticks;
			++benchmark_updates;

			// Report average timings after the configured number of updates.
			if (benchmark_updates == BENCH_REPORT_INTERVAL) {
				printf("Moving plot avg over %u updates (%lu samples): render %lu ticks, display %lu ticks\n",
					(unsigned)benchmark_updates, (unsigned long)sample_count,
					(unsigned long)(render_ticks_total / benchmark_updates),
					(unsigned long)(display_ticks_total / benchmark_updates));
				render_ticks_total = 0;
				display_ticks_total = 0;
				benchmark_updates = 0;
				// Resume one full sample period after reporting.
				next_sample = funSysTick32() + SAMPLE_PERIOD_MS * DELAY_MS_TIME;
			}
		}
	}
}
