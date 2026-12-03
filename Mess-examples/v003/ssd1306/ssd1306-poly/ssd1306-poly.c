#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define BENCH_RUNS 10
#define BENCH_ROUNDS 5u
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

static T_Point star[] = {
	{ 64, 5 }, { 78, 25 }, { 102, 25 }, { 83, 40 }, { 90, 59 },
	{ 64, 47 }, { 38, 59 }, { 45, 40 }, { 26, 25 }, { 50, 25 }
};

static T_Point outline_star[] = {
	{ 64, 5 }, { 78, 25 }, { 102, 25 }, { 83, 40 }, { 90, 59 },
	{ 64, 47 }, { 38, 59 }, { 45, 40 }, { 26, 25 }, { 50, 25 }
};

static void draw_poly_examples(void) {
	T_Point zigzag[] = { {60, 8}, {50, 15}, {80, 8}, {70, 0}, {70, 20} };
	T_Point zigzag_outline[] = { {60, 32}, {50, 39}, {80, 32}, {70, 24}, {70, 44} };
	T_Point star_demo[] = {
		{12, 0}, {16, 8}, {24, 8}, {18, 14}, {22, 22},
		{12, 16}, {2, 22}, {6, 14}, {0, 8}, {8, 8}
	};
	T_Point quad[] = { {6, 24}, {18, 24}, {22, 34}, {2, 34} };
	T_Point hourglass[] = { {6, 38}, {18, 38}, {6, 52}, {18, 52} };
	T_Point shifted[10];
	memcpy(shifted, star_demo, sizeof(star_demo));
	for (uint8_t i = 0; i < 10; ++i) shifted[i].x += 25;

	ssd1306_render_solid_poly(zigzag, 5);
	ssd1306_render_poly(zigzag_outline, 5, 1);
	ssd1306_render_solid_poly(star_demo, 10);
	ssd1306_render_poly(shifted, 10, 1);
	ssd1306_render_solid_poly(quad, 4);
	ssd1306_render_solid_poly(hourglass, 4);
	ssd1306_render_rect(84, 0, 15, 5);
	ssd1306_render_rect(84, 7, 15, 5);
	ssd1306_render_rect_fill(84, 14, 15, 5);
	ssd1306_render_rect_fill(84, 21, 15, 5);
}

int main(void) {
	SystemInit();
	uint8_t i2c_status = i2c_init(&display);
	if (i2c_status != I2C_OK) {
		printf("I2C init failed\n");
		return 1;
	}
	i2c_status = i2c_ping(display.addr);
	if (i2c_status != I2C_OK) {
		printf("SSD1306 not found at 0x%02X\n", display.addr);
		return 1;
	}

	ssd1306_setup(0x8F);

	uint32_t ticks = 0;
	uint32_t outline_ticks = 0;
	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < BENCH_RUNS; ++run)
			ssd1306_render_poly(outline_star, (uint8_t)(sizeof(outline_star) / sizeof(outline_star[0])), 1);
		outline_ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("star: %u vertices, %u calls/round, %u rounds\n",
		(unsigned)(sizeof(star) / sizeof(star[0])),
		(unsigned)BENCH_RUNS, (unsigned)BENCH_ROUNDS);
	printf("ssd1306_render_poly outline: %lu SysTick ticks/star\n",
		(unsigned long)(outline_ticks / (BENCH_RUNS * BENCH_ROUNDS)));

	for (uint32_t round = 0; round < BENCH_ROUNDS; ++round) {
		memset(frame_buffer, 0, sizeof(frame_buffer));
		uint32_t start = funSysTick32();
		for (uint32_t run = 0; run < BENCH_RUNS; ++run)
			ssd1306_render_solid_poly(star, (uint8_t)(sizeof(star) / sizeof(star[0])));
		ticks += (uint32_t)(funSysTick32() - start);
	}
	printf("ssd1306_render_solid_poly: %lu SysTick ticks/star\n",
		(unsigned long)(ticks / (BENCH_RUNS * BENCH_ROUNDS)));

	while (1) {
		// Display the original filled and outline polygon examples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		draw_poly_examples();
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(1000);

		// Switch to the filled and outline benchmark star samples.
		memset(frame_buffer, 0, sizeof(frame_buffer));
		ssd1306_render_solid_poly(star, (uint8_t)(sizeof(star) / sizeof(star[0])));
		ssd1306_render_poly(outline_star, (uint8_t)(sizeof(outline_star) / sizeof(outline_star[0])), 1);
		ssd1306_displayPages(0, SSD1306_MAX_PAGE_IDX);
		Delay_Ms(1000);
	}
}
