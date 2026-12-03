#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define BENCH_RUNS 50u
#define BENCH_ROUNDS 20u
#define THICK_LINE_WIDTH 3u
#define SPAN_LENGTH 96u
#define RECT_RUNS 100
#define RECT_WIDTH 32u
#define RECT_HEIGHT 24u
#define RECT_AREA_WIDTH (RECT_WIDTH - 1u)
#define RECT_AREA_HEIGHT (RECT_HEIGHT - 1u)
#define SSD1306_SHARED_FRAME_BUFFER

i2c_device_t display = {
	.clkr = I2C_CLK_100KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

#include "../../../../Mess-libs/i2c/fun_ssd1306.h"

uint8_t SSD1306_CMD(uint8_t command) {
	uint8_t packet[] = { 0x00, command };
	return i2c_write_raw(&display, packet, sizeof(packet));
}

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

// A mix of horizontal, vertical, shallow, steep, and diagonal lines.
static const T_Point line_points[] = {
	{ 4,  4 }, { 123,  4 },
	{ 4, 10 }, {   4, 59 },
	{ 4, 16 }, { 123, 32 },
	{ 4, 59 }, {  45,  4 },
	{ 4, 59 }, { 123, 59 },
	{ 64,  4 }, {  91, 59 },
};

#define LINE_COUNT (sizeof(line_points) / (2u * sizeof(line_points[0])))

int main(void) {
	SystemInit();

	if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
		printf("SSD1306 not found at 0x%02X\n", display.addr);
		return 1;
	}

	ssd1306_setup(0x8F);

	uint32_t render_ticks = 0;
	printf("%u lines/set, %u sets/round, %u rounds\n",
		(unsigned)LINE_COUNT, (unsigned)BENCH_RUNS, (unsigned)BENCH_ROUNDS);

	// Benchmark thin Bresenham lines.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < BENCH_RUNS; ++run) {
			for (uint8_t line = 0; line < LINE_COUNT; ++line) {
				T_Point p0 = line_points[line * 2u];
				T_Point p1 = line_points[line * 2u + 1u];
				ssd1306_render_line(p0, p1, 1);
			}
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_line: %lu SysTick ticks/line\n",
		(unsigned long)(render_ticks / (LINE_COUNT * BENCH_RUNS * BENCH_ROUNDS)));

	// Benchmark thick Bresenham lines.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < BENCH_RUNS; ++run) {
			for (uint8_t line = 0; line < LINE_COUNT; ++line) {
				T_Point p0 = line_points[line * 2u];
				T_Point p1 = line_points[line * 2u + 1u];
				ssd1306_render_line(p0, p1, THICK_LINE_WIDTH);
			}
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_line width %u: %lu SysTick ticks/line\n",
		(unsigned)THICK_LINE_WIDTH,
		(unsigned long)(render_ticks / (LINE_COUNT * BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark horizontal and vertical thick spans.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < BENCH_RUNS; ++run)
			ssd1306_render_horLine_thick(32, 16, 16 + SPAN_LENGTH - 1u, THICK_LINE_WIDTH);
		render_ticks += (uint32_t)(funSysTick32() - start);

		memset(frame_buffer, 0, sizeof(frame_buffer));
		start = funSysTick32();
		for (uint32_t run = 0; run < BENCH_RUNS; ++run)
			ssd1306_render_verLine(64, 8, 8 + SPAN_LENGTH - 1u, THICK_LINE_WIDTH);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_horLine: %lu SysTick ticks/line\n",
		(unsigned long)(render_ticks / (2u * BENCH_RUNS * BENCH_ROUNDS)));
	printf("ssd1306_render_verLine: %lu SysTick ticks/line\n",
		(unsigned long)(render_ticks / (2u * BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark outline rectangles.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < RECT_RUNS; ++i) {
			uint8_t x = (uint8_t)(2u + ((i * 17u) % (SSD1306_W - RECT_WIDTH - 4u)));
			uint8_t y = (uint8_t)(2u + ((i * 7u) % (SSD1306_H - RECT_HEIGHT - 4u)));
			ssd1306_render_rect(x, y, RECT_AREA_WIDTH, RECT_AREA_HEIGHT);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("\n%u rectangles/round, %ux%u\n", (unsigned)RECT_RUNS,
		(unsigned)RECT_WIDTH, (unsigned)RECT_HEIGHT);
	printf("ssd1306_render_rect:      %lu SysTick ticks/rectangle\n",
		(unsigned long)(render_ticks / (RECT_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;
	// Benchmark filled rectangles.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < RECT_RUNS; ++i) {
			uint8_t x = (uint8_t)(2u + ((i * 17u) % (SSD1306_W - RECT_WIDTH - 4u)));
			uint8_t y = (uint8_t)(2u + ((i * 7u) % (SSD1306_H - RECT_HEIGHT - 4u)));
			ssd1306_render_rect_fill(x, y, RECT_AREA_WIDTH, RECT_AREA_HEIGHT);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_rect_fill: %lu SysTick ticks/rectangle\n",
		(unsigned long)(render_ticks / (RECT_RUNS * BENCH_ROUNDS)));

	// Show a thin line set and a separate thick ssd1306_render_line sample.
	memset(frame_buffer, 0, sizeof(frame_buffer));
	// Draw representative lines and rectangles for the display sample.
	for (uint8_t line = 0; line < LINE_COUNT; ++line) {
		T_Point p0 = line_points[line * 2u];
		T_Point p1 = line_points[line * 2u + 1u];
		ssd1306_render_line(p0, p1, 1);
	}
	ssd1306_render_line((T_Point){ 8, 42 }, (T_Point){ 120, 58 }, THICK_LINE_WIDTH);
	// Show the span benchmark samples apart from the line set above.
	ssd1306_render_horLine_thick(24, 16, 16 + SPAN_LENGTH - 1u, THICK_LINE_WIDTH);
	ssd1306_render_verLine(112, 8, 8 + SPAN_LENGTH - 1u, THICK_LINE_WIDTH);
	// Show outline and filled rectangle samples.
	ssd1306_render_rect(8, 8, RECT_AREA_WIDTH, RECT_AREA_HEIGHT);
	ssd1306_render_rect_fill(52, 12, RECT_AREA_WIDTH, RECT_AREA_HEIGHT);
	ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);

	while (1) { }
}
