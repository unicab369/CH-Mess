#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define BENCH_RUNS 500u
#define BENCH_ROUNDS 5u
#define CIRCLE_RADIUS 8u
#define RING_THICKNESS 3u
#define PIE_BENCH_RUNS 10u
#define PIE_RADIUS 28u
#define PIE_START_ANGLE 0
#define PIE_END_ANGLE 230
#define POLY_BENCH_RUNS 10u
#define LINE_BENCH_RUNS 50u
#define THICK_LINE_WIDTH 3u
#define SPAN_LENGTH 96u
#define RECT_RUNS 100u
#define RECT_WIDTH 32u
#define RECT_HEIGHT 24u
#define RECT_AREA_WIDTH (RECT_WIDTH - 1u)
#define RECT_AREA_HEIGHT (RECT_HEIGHT - 1u)
#define SSD1306_SHARED_FRAME_BUFFER
#define SSD1306_FULLUSE

#define STR_BENCH_RUNS 6u
static char text_line[] = "0123456789ABCDEF";
static char scaled_text[] = "01234567";

i2c_device_t display = {
	.clkr = I2C_CLK_100KHZ,
	.type = I2C_ADDR_7BIT,
	.addr = 0x3C,
	.regb = 1,
};

#include "../../../../Mess-libs/i2c/fun_ssd1306.h"
#include "../../../../Mess-libs/i2c/bomb.h"

uint8_t SSD1306_CMD(uint8_t command) {
	uint8_t packet[] = { 0x00, command };
	return i2c_write_raw(&display, packet, sizeof(packet));
}

uint8_t SSD1306_DATA(uint8_t *data, int length) {
	return i2c_write_raw(&display, data, (size_t)length);
}

static const T_Point line_points[] = {
	{ 4, 4 }, { 123, 4 }, { 4, 10 }, { 4, 59 }, { 4, 16 }, { 123, 32 },
	{ 4, 59 }, { 45, 4 }, { 4, 59 }, { 123, 59 }, { 64, 4 }, { 91, 59 },
};
#define LINE_COUNT (sizeof(line_points) / (2u * sizeof(line_points[0])))

static T_Point star[] = {
	{ 64, 5 }, { 78, 25 }, { 102, 25 }, { 83, 40 }, { 90, 59 },
	{ 64, 47 }, { 38, 59 }, { 45, 40 }, { 26, 25 }, { 50, 25 }
};

static void draw_poly_examples(void) {
	T_Point zigzag[] = { {60, 8}, {50, 15}, {80, 8}, {70, 0}, {70, 20} };
	T_Point zigzag_outline[] = { {60, 32}, {50, 39}, {80, 32}, {70, 24}, {70, 44} };
	T_Point demo_star[] = {
		{12, 0}, {16, 8}, {24, 8}, {18, 14}, {22, 22},
		{12, 16}, {2, 22}, {6, 14}, {0, 8}, {8, 8}
	};
	T_Point quad[] = { {6, 24}, {18, 24}, {22, 34}, {2, 34} };
	T_Point hourglass[] = { {6, 38}, {18, 38}, {6, 52}, {18, 52} };

	ssd1306_render_poly_filled(zigzag, 5);
	ssd1306_render_poly(zigzag_outline, 5, 1);
	ssd1306_render_poly_filled(demo_star, 10);
	ssd1306_render_poly_filled(quad, 4);
	ssd1306_render_poly_filled(hourglass, 4);
	ssd1306_render_rect(84, 0, 15, 5);
	ssd1306_render_rect(84, 7, 15, 5);
	ssd1306_render_rect_fill(84, 14, 15, 5);
	ssd1306_render_rect_fill(84, 21, 15, 5);
}

int main(void) {
	SystemInit();

	if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
		printf("SSD1306 not found at 0x%02X\n", display.addr);
		return 1;
	}

	ssd1306_setup(0x8F);

	uint32_t render_ticks = 0;
	// Benchmark 7x5 string rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < STR_BENCH_RUNS; ++i)
			ssd1306_render_str(text_line, 0, 0, &font_7x5, 1, TEXT_ORIENTATION_0);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("render_str 7x5:\t\t\t%lu ticks/string\n", (unsigned long)(render_ticks / (STR_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark 8x8 string rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < STR_BENCH_RUNS; ++i)
			ssd1306_render_str(text_line, 0, 0, &font_8x8, 0, TEXT_ORIENTATION_0);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("render_str 8x8:\t\t\t%lu ticks/string\n", (unsigned long)(render_ticks / (STR_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark scaled string rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < STR_BENCH_RUNS; ++i)
			ssd1306_render_str_scaled(scaled_text, 0, 0, &font_7x5, 2, font_7x5.spacing);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("render_str_scaled:\t\t%lu ticks/string\n", (unsigned long)(render_ticks / (STR_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark string rendering with display transfer.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < STR_BENCH_RUNS; ++i) {
			ssd1306_render_str_line(text_line, 0, 0, 0);
			ssd1306_displayArea(0, 0, 0, SSD1306_STR_SIZE * 5u);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("render_str_line + area:\t\t%lu ticks/string\n", (unsigned long)(render_ticks / (STR_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark bitmap rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < STR_BENCH_RUNS; ++i)
			ssd1306_render_image(bomb_i_stripped, 0, 0, 32, 32);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_image:\t\t%lu ticks/image\n", (unsigned long)(render_ticks / (STR_BENCH_RUNS * BENCH_ROUNDS)));

	// Benchmark thin line rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < LINE_BENCH_RUNS; ++run)
			for (uint8_t line = 0; line < LINE_COUNT; ++line)
				ssd1306_render_line(line_points[line * 2u], line_points[line * 2u + 1u], 1);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_line:\t\t%lu SysTick ticks/line\n",
		(unsigned long)(render_ticks / (LINE_COUNT * LINE_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark thick line rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < LINE_BENCH_RUNS; ++run)
			for (uint8_t line = 0; line < LINE_COUNT; ++line)
				ssd1306_render_line(line_points[line * 2u], line_points[line * 2u + 1u], THICK_LINE_WIDTH);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_line thick:\t%lu SysTick ticks/line\n",
		(unsigned long)(render_ticks / (LINE_COUNT * LINE_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark outline rectangle rendering.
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
	printf("ssd1306_render_rect:\t\t%lu SysTick ticks/rectangle\n",
		(unsigned long)(render_ticks / (RECT_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark filled rectangle rendering.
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
	printf("ssd1306_render_rect_fill:\t%lu SysTick ticks/rectangle\n",
		(unsigned long)(render_ticks / (RECT_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark outline polygon rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < POLY_BENCH_RUNS; ++run)
			ssd1306_render_poly(star, 10, 1);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_poly:\t\t%lu SysTick ticks/star\n",
		(unsigned long)(render_ticks / (POLY_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark filled polygon rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < POLY_BENCH_RUNS; ++run)
			ssd1306_render_poly_filled(star, 10);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_poly_filled:\t%lu SysTick ticks/star\n",
		(unsigned long)(render_ticks / (POLY_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark outline circle rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i) {
			T_Point center = { (uint8_t)(12u + ((i * 17u) % 96u)),
			                   (uint8_t)(12u + ((i * 7u) % 40u)) };
			ssd1306_render_circle(center, CIRCLE_RADIUS, 0);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}

	printf("\nssd1306_render_circle:\t\t%lu SysTick ticks/circle\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark filled circle rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i) {
			T_Point center = { (uint8_t)(12u + ((i * 17u) % 96u)),
			                   (uint8_t)(12u + ((i * 7u) % 40u)) };
			ssd1306_render_circle(center, CIRCLE_RADIUS, 1);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_circle_filled:\t%lu SysTick ticks/circle\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark ring rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i) {
			T_Point center = { (uint8_t)(12u + ((i * 17u) % 96u)),
			                   (uint8_t)(12u + ((i * 7u) % 40u)) };
			ssd1306_render_ring(center, CIRCLE_RADIUS, RING_THICKNESS, 0, 360);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_ring:\t\t%lu SysTick ticks/ring\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark standard pie rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < PIE_BENCH_RUNS; ++i) {
			T_Point center = { (uint8_t)(32u + ((i * 17u) % 64u)), (uint8_t)(28u + ((i * 7u) % 8u)) };
			ssd1306_render_pie(center, PIE_RADIUS, PIE_START_ANGLE, PIE_END_ANGLE);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_pie:\t\t%lu SysTick ticks/pie\n",
		(unsigned long)(render_ticks / (PIE_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark fast pie rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < PIE_BENCH_RUNS; ++i) {
			T_Point center = { (uint8_t)(32u + ((i * 17u) % 64u)), (uint8_t)(28u + ((i * 7u) % 8u)) };
			ssd1306_render_pie_fast(center, PIE_RADIUS, PIE_START_ANGLE, PIE_END_ANGLE);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_pie_fast:\t%lu SysTick ticks/pie\n",
		(unsigned long)(render_ticks / (PIE_BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	while (1) {
		// Switch to string samples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_str(text_line, 0, 0, &font_7x5, 1, TEXT_ORIENTATION_0);
		ssd1306_render_str(text_line, 0, 16, &font_8x8, 0, TEXT_ORIENTATION_0);
		ssd1306_render_str_scaled(scaled_text, 0, 32, &font_7x5, 2, 1);
		ssd1306_render_str_scaled(scaled_text, 0, 48, &font_8x8, 2, 0);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(500);

		// Switch to bitmap sample.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_image(bomb_i_stripped, 48, 16, 32, 32);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(500);

		// Display line and span samples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		for (uint8_t line = 0; line < LINE_COUNT; ++line)
			ssd1306_render_line(line_points[line * 2u], line_points[line * 2u + 1u], 1);
		ssd1306_render_line((T_Point){8, 42}, (T_Point){120, 58}, THICK_LINE_WIDTH);
		ssd1306_render_horLine_thick(24, 16, 16 + SPAN_LENGTH - 1u, THICK_LINE_WIDTH);
		ssd1306_render_verLine(112, 8, 8 + SPAN_LENGTH - 1u, THICK_LINE_WIDTH);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(500);

		// Switch to outline and filled rectangle samples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_rect(8, 8, RECT_AREA_WIDTH, RECT_AREA_HEIGHT);
		ssd1306_render_rect_fill(52, 12, RECT_AREA_WIDTH, RECT_AREA_HEIGHT);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(500);

		// Switch to outline and mixed polygon examples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		draw_poly_examples();
		ssd1306_render_poly(star, 10, 1);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(500);

		// Show the filled polygon benchmark separately.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_poly_filled(star, 10);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(500);

		// Switch to outline, filled, and ring circle samples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_circle((T_Point){ 32, 16 }, CIRCLE_RADIUS, 0);
		ssd1306_render_circle((T_Point){ 96, 16 }, CIRCLE_RADIUS, 1);
		ssd1306_render_ring((T_Point){ 64, 48 }, CIRCLE_RADIUS, RING_THICKNESS, 0, 360);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(500);

		// Switch to the pie samples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_pie_fast((T_Point){ 32, 32 }, PIE_RADIUS, PIE_START_ANGLE, PIE_END_ANGLE);
		ssd1306_render_pie_fast((T_Point){ 96, 32 }, PIE_RADIUS, PIE_START_ANGLE, PIE_END_ANGLE);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(500);


	}
}
