#include <stdio.h>
#include <stdint.h>
#include "ch32fun.h"

#include "../../../../Mess-libs/spi/spi_port.h"
#include "../../../../Mess-libs/spi/fun_st77352.h"

#define TFT_CS    PA1
#define TFT_DC    PD4
#define TFT_RESET PA2

static uint16_t st7735_colors[] = {
	ST_RED, ST_GREEN, ST_BLUE, ST_YELLOW, ST_CYAN, ST_MAGENTA, ST_ORANGE
};

int main(void) {
	SystemInit();
	funGpioInitAll();

	SPI_INIT();
	SPI_CONFIGURE_PINS(TFT_RESET, TFT_DC);
	SPI_RESET(TFT_RESET, 1);
	st7735_init(160, 80, TFT_CS);

	int16_t triangle_x[] = {10, 40, 80};
	int16_t triangle_y[] = {20, 60, 70};
	int16_t square_x[] = {10, 60, 60, 10};
	int16_t square_y[] = {10, 10, 60, 60};
	Point16_t triangle[] = {{30, 30}, {40, 60}, {80, 70}};
	Point16_t square[] = {{10, 10}, {60, 10}, {60, 60}, {10, 60}};
	uint8_t drawing = 1, index = 0, color_index = 0;

	tft_set_background(ST_PURPLE);
	uint32_t start_ticks = funSysTick32();
	st7735_fill(ST_PURPLE);
	printf("fill: \t\t\t%lu SysTick ticks\n", funSysTick32() - start_ticks);

	for (;;) {
		st7735_fill(ST_PURPLE);
		uint16_t color = st7735_colors[color_index++ %
			(sizeof(st7735_colors) / sizeof(st7735_colors[0]))];
		uint8_t x = index++ % ST7735_WIDTH;
		uint8_t y = index++ % ST7735_HEIGHT;
		uint32_t start_ticks = funSysTick32();

		switch (drawing) {
		case 1:
			tft_print("ST7735 text test", &font_8x8, 0, 0, ST_WHITE);
			tft_print("Line two", &font_8x8, 0, 8, ST_WHITE);
			tft_print("Line three", &font_8x8, 0, 16, ST_WHITE);
			tft_print("Line four", &font_8x8, 0, 24, ST_WHITE);
			tft_print("Line five", &font_8x8, 0, 32, ST_WHITE);
			tft_print("Line six", &font_8x8, 0, 40, ST_WHITE);
			tft_print("Line seven", &font_8x8, 0, 48, ST_WHITE);
			tft_print("Line eight", &font_8x8, 0, 56, ST_WHITE);
			printf("\ntext (8 lines): \t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 2: {
			uint32_t line_ticks = 0;
			for (uint16_t x_pos = 0; x_pos < ST7735_WIDTH; ++x_pos) {
				start_ticks = funSysTick32();
				tft_draw_vLine(x_pos, 0, ST7735_HEIGHT, color);
				line_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(5);
			}
			printf("vertical line sweep: \t%lu SysTick ticks\n", line_ticks);
			break;
		}
		case 3: {
			uint32_t line_ticks = 0;
			for (uint16_t y_pos = 0; y_pos < ST7735_HEIGHT; ++y_pos) {
				start_ticks = funSysTick32();
				tft_draw_hLine(0, y_pos, ST7735_WIDTH, color);
				line_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(5);
			}
			printf("horizontal line sweep: \t%lu SysTick ticks\n", line_ticks);
			break;
		}
		case 4: {
			uint32_t line_ticks = 0;
			for (int16_t offset = -(ST7735_HEIGHT - 1); offset < ST7735_WIDTH; ++offset) {
				uint16_t x0 = offset > 0 ? offset : 0;
				uint16_t y0 = offset < 0 ? -offset : 0;
				uint16_t x1 = offset + ST7735_HEIGHT - 1 < ST7735_WIDTH
					? offset + ST7735_HEIGHT - 1 : ST7735_WIDTH - 1u;
				uint16_t y1 = x1 - offset;
				start_ticks = funSysTick32();
				tft_draw_line(x0, y0, x1, y1, color, 1);
				line_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(5);
			}
			printf("diagonal line sweep: \t%lu SysTick ticks\n", line_ticks);
			break;
		}
		case 5: {
			uint32_t rectangle_ticks = 0;
			for (int16_t width = ST7735_WIDTH - 4; width >= 4; width -= 2) {
				int16_t height = width * ST7735_HEIGHT / ST7735_WIDTH;
				if (height > ST7735_HEIGHT - 4) height = ST7735_HEIGHT - 4;
				uint16_t x0 = (ST7735_WIDTH - width) / 2;
				uint16_t y0 = (ST7735_HEIGHT - height) / 2;
				start_ticks = funSysTick32();
				tft_draw_rect(x0, y0, width, height, color);
				rectangle_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(5);
			}
			printf("rectangle nest: \t%lu SysTick ticks\n", rectangle_ticks);
			break;
		}
		case 6:
			tft_fill_rect(x + 20, y + 20, 20, 20, color);
			printf("filled rectangle: \t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 7:
			tft_draw_poly(triangle_x, triangle_y, 3, ST_RED, 3);
			printf("triangle outline: \t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 8:
			tft_draw_poly(square_x, square_y, 4, ST_ORANGE, 3);
			printf("square outline: \t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 9:
			tft_draw_poly2(triangle, 3, ST_YELLOW, 3);
			printf("poly2 outline: \t\t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 10:
			tft_draw_solid_poly2(triangle, 3, ST_RED, ST_WHITE, 2);
			printf("solid poly2: \t\t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 11:
			tft_draw_poly2(square, 4, ST_GREEN, 3);
			printf("square poly2 outline: \t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 12:
			tft_draw_circle((Point16_t){80, 50}, 20, 0x07E0);
			printf("circle radius 20: \t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 13:
			tft_draw_circle((Point16_t){70, 30}, 30, 0x001F);
			printf("circle radius 30: \t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 14:
			tft_draw_filled_circle((Point16_t){90, 50}, 10, 0x07E0);
			printf("filled circle: \t\t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		default:
			tft_draw_ring((Point16_t){100, 50}, 20, 0x07E0, 5);
			printf("ring: \t\t\t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		}

		drawing = drawing == 15u ? 1u : drawing + 1u;
		Delay_Ms(500);
	}
}
