#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"
#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

#define CUBE_FRAME_DELAY_MS 100
#define CUBE_BENCH_FRAMES 32

i2c_device_t display = {
	.clkr = I2C_CLK_600KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

// Q8 sine values for angles spaced 5.625 degrees apart.
static const int16_t sin_q8[64] = {
	0, 25, 50, 74, 98, 121, 142, 162,
	181, 198, 213, 226, 237, 245, 251, 255,
	256, 255, 251, 245, 237, 226, 213, 198,
	181, 162, 142, 121, 98, 74, 50, 25,
	0, -25, -50, -74, -98, -121, -142, -162,
	-181, -198, -213, -226, -237, -245, -251, -255,
	-256, -255, -251, -245, -237, -226, -213, -198,
	-181, -162, -142, -121, -98, -74, -50, -25,
};

// The cube's eight centered 3D corners; cube_edges connects these by index.
static const int8_t cube_vertices[8][3] = {
	{ -16, -16, -16 }, { 16, -16, -16 }, { 16, 16, -16 }, { -16, 16, -16 },
	{ -16, -16, 16 }, { 16, -16, 16 }, { 16, 16, 16 }, { -16, 16, 16 },
};

// Each pair contains the indices of the two corners joined by one cube edge.
static const uint8_t cube_edges[12][2] = {
	{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 },
	{ 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 4 },
	{ 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 },
};

static int16_t sin_phase_q8(uint16_t phase) {
	uint8_t index = (phase >> 8) & 63u;
	uint8_t next = (index + 1u) & 63u;
	uint8_t fraction = phase & 255u;
	return sin_q8[index] + (((int32_t)(sin_q8[next] - sin_q8[index]) * fraction) >> 8);
}

static inline int16_t projected_pixel(int16_t coordinate_q8, int16_t scale_q8) {
	int32_t scaled = (int32_t)coordinate_q8 * scale_q8;
	int32_t rounding_adjustment = (scaled >= 0) ? 32768 : -32768;
	return (int16_t)((scaled + rounding_adjustment) / 65536);
}

int main(void) {
	SystemInit();
	if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
		printf("SSD1306 not found at 0x%02X\n", display.addr);
		return 1;
	}

	ssd1306_setup(0xFF);
	uint16_t angle_x = 0, angle_y = 0, angle_z = 0;
	uint32_t render_ticks_total = 0, display_ticks_total = 0;
	uint8_t bench_frames = 0;

	for (;;) {
		uint32_t render_start = funSysTick32();
		T_Point projected[8];
		int16_t sin_x = sin_phase_q8(angle_x);
		int16_t cos_x = sin_phase_q8(angle_x + 4096u);
		int16_t sin_y = sin_phase_q8(angle_y);
		int16_t cos_y = sin_phase_q8(angle_y + 4096u);
		int16_t sin_z = sin_phase_q8(angle_z);
		int16_t cos_z = sin_phase_q8(angle_z + 4096u);

		uint16_t min_dimension = MIN(SSD1306_W, SSD1306_H);
		int16_t scale_q8 = ((min_dimension - 4u) * 256u) / 56u;
		if (scale_q8 > 256) scale_q8 = 256;
		uint8_t draw_size = min_dimension - 4u;
		uint8_t x_start = (SSD1306_W - draw_size) >> 1;
		uint8_t y_start = (SSD1306_H - draw_size) >> 1;
		uint8_t x_end = x_start + draw_size;
		uint8_t y_end = y_start + draw_size;
		uint8_t first_page = y_start >> 3;
		uint8_t last_page = (y_end - 1u) >> 3;

		// Clear only the centered square used by the cube animation.
		for (uint8_t page = first_page; page <= last_page; ++page)
			memset(&frame_buffer[page][x_start], 0, draw_size);

		for (uint8_t i = 0; i < 8; ++i) {
			int16_t x = (int16_t)cube_vertices[i][0] * 256;
			int16_t y = (int16_t)cube_vertices[i][1] * 256;
			int16_t z = (int16_t)cube_vertices[i][2] * 256;

			int16_t y1 = ((int32_t)y * cos_x - (int32_t)z * sin_x) >> 8;
			int16_t z1 = ((int32_t)y * sin_x + (int32_t)z * cos_x) >> 8;
			int16_t x2 = ((int32_t)x * cos_y + (int32_t)z1 * sin_y) >> 8;
			int16_t x3 = ((int32_t)x2 * cos_z - (int32_t)y1 * sin_z) >> 8;
			int16_t y3 = ((int32_t)x2 * sin_z + (int32_t)y1 * cos_z) >> 8;

			// Round once when mapping subpixel coordinates to display pixels.
			projected[i].x = (SSD1306_W >> 1) + projected_pixel(x3, scale_q8);
			projected[i].y = (SSD1306_H >> 1) - projected_pixel(y3, scale_q8);
		}

		// render edgest
		for (uint8_t i = 0; i < 12; ++i)
			ssd1306_render_line(projected[cube_edges[i][0]], projected[cube_edges[i][1]], 1);

		uint32_t render_ticks = (uint32_t)(funSysTick32() - render_start);
		uint32_t display_start = funSysTick32();
		ssd1306_displayArea(first_page, last_page, x_start, x_end);
		uint32_t display_ticks = (uint32_t)(funSysTick32() - display_start);
		render_ticks_total += render_ticks;
		display_ticks_total += display_ticks;

		if (++bench_frames == CUBE_BENCH_FRAMES) {
			printf("Cube render: %lu SysTick ticks/frame\n",
				(unsigned long)(render_ticks_total / CUBE_BENCH_FRAMES));
			printf("Cube display: %lu SysTick ticks/frame\n",
				(unsigned long)(display_ticks_total / CUBE_BENCH_FRAMES));
			render_ticks_total = 0;
			display_ticks_total = 0;
			bench_frames = 0;
		}

		angle_x = (angle_x + 128u) & 16383u;
		angle_y = (angle_y + 64u) & 16383u;
		angle_z = (angle_z + 32u) & 16383u;
		Delay_Ms(CUBE_FRAME_DELAY_MS);
	}
}
