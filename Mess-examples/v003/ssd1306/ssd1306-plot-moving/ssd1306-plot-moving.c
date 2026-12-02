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

#define PLOT_WIDTH 120u
#define SAMPLE_PERIOD_MS 1000u

static T_Point samples[PLOT_WIDTH];
static uint8_t sample_count;
static uint8_t sample_value = 30;
static int8_t sample_step = 5;

static T_SSD1306_Plot plot = {
	.x_label = 0,
	.y_label = 0,
	.origin = { 4, 5 },
	.x_max = 124,
	.y_max = 60,
	.x_tick_interval = 20,
	.y_tick_interval = 10,
};

// Erase only the data area, keeping the axes and layout already in the buffer.
static void clear_plot_area(void) {
	for (uint8_t y = plot.origin.y; y < plot.y_max; ++y) {
		uint8_t mask = (uint8_t)(1u << (y & 7u));
		uint8_t page = y >> 3;
		for (uint8_t x = (uint8_t)(plot.origin.x + 1u); x <= plot.x_max; ++x)
			frame_buffer[page][x] &= (uint8_t)~mask;
	}
}

static void add_sample(void) {
	if (sample_count < PLOT_WIDTH) {
		samples[sample_count] = (T_Point){ sample_count, sample_value };
		++sample_count;
	} else {
		for (uint8_t i = 0; i < PLOT_WIDTH - 1u; ++i) {
			samples[i] = (T_Point){ i, samples[i + 1u].y };
		}
		samples[PLOT_WIDTH - 1u] = (T_Point){ PLOT_WIDTH - 1u, sample_value };
	}

	if ((sample_step > 0 && sample_value >= 55u)
		|| (sample_step < 0 && sample_value <= 5u))
		sample_step = -sample_step;
	sample_value = (uint8_t)(sample_value + sample_step);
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

	add_sample();
	memset(frame_buffer, 0, sizeof(frame_buffer));
	if (!ssd1306_render_plot_layout(&plot)) {
		printf("Invalid SSD1306 plot layout\n");
		return 1;
	}
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
	uint32_t next_sample = funSysTick32() + SAMPLE_PERIOD_MS * DELAY_MS_TIME;

	while (1) {
		if ((int32_t)(funSysTick32() - next_sample) >= 0) {
			add_sample();
			next_sample += SAMPLE_PERIOD_MS * DELAY_MS_TIME;
			clear_plot_area();
			ssd1306_render_graph_line(&plot, samples, sample_count, 1);
			ssd1306_render_graph_markers(&plot, samples, sample_count, 2);
			ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		}
	}
}
