#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define BENCH_RUNS 6
#define BENCH_ROUNDS 5u
#define SSD1306_SHARED_FRAME_BUFFER
#define SSD1306_FULLUSE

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

int main(void) {
	SystemInit();
	if (i2c_init(&display) != I2C_OK || i2c_ping(display.addr) != I2C_OK) {
		printf("SSD1306 not found at 0x%02X\n", display.addr);
		return 1;
	}
	ssd1306_setup(0x8F);

	uint32_t render_ticks = 0;
	// Benchmark unscaled 7x5 font rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i)
			ssd1306_render_str(text_line, 0, 0, &font_7x5, 1, TEXT_ORIENTATION_0);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_str (FONT_7x5):   %lu ticks/string\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark unscaled 8x8 font rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i)
			ssd1306_render_str(text_line, 0, 0, &font_8x8, 0, TEXT_ORIENTATION_0);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_str (FONT_8x8):   %lu ticks/string\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark 2x scaled 7x5 font rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i)
			ssd1306_render_str_scaled(scaled_text, 0, 0, &font_7x5, 2, font_7x5.spacing);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("scaled 2x (7x5, 8 chars): %lu ticks/string\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark 2x scaled 8x8 font rendering.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i)
			ssd1306_render_str_scaled(scaled_text, 0, 0, &font_8x8, 2, font_8x8.spacing);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("scaled 2x (8x8, 8 chars): %lu ticks/string\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));
	render_ticks = 0;

	// Benchmark rendering and sending one text line to the display.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i) {
			ssd1306_render_str_line(text_line, 0, 0, 0);
			ssd1306_displayArea(0, 0, 0, SSD1306_STR_SIZE * 5u);
		}
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_str_line + area:  %lu ticks/string\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));
	printf("\n%u calls/round, %u rounds\n", (unsigned)BENCH_RUNS, (unsigned)BENCH_ROUNDS);

	// Benchmark rendering a 32x32 bitmap.
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t i = 0; i < BENCH_RUNS; ++i)
			ssd1306_render_image(bomb_i_stripped, 0, 0, 32, 32);
		render_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_image: %lu ticks/image\n",
		(unsigned long)(render_ticks / (BENCH_RUNS * BENCH_ROUNDS)));

	while (1) {
		// Display the string rendering samples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_str(text_line, 0, 0, &font_7x5, 1, TEXT_ORIENTATION_0);
		ssd1306_render_str(text_line, 0, 16, &font_8x8, 0, TEXT_ORIENTATION_0);
		ssd1306_render_str_scaled(scaled_text, 0, 32, &font_7x5, 2, 1);
		ssd1306_render_str_scaled(scaled_text, 0, 48, &font_8x8, 2, 0);
		ssd1306_displayArea(0, SSD1306_MAX_PAGE_IDX, 0, SSD1306_W);
		Delay_Ms(1000);

		// Switch to the bitmap sample.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_image(bomb_i_stripped, 48, 16, 32, 32);
		ssd1306_displayArea(0, SSD1306_MAX_PAGE_IDX, 0, SSD1306_W);
		Delay_Ms(1000);
	}
}
