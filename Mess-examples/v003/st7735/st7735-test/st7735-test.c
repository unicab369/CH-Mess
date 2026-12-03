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
	printf("\nfill: \t\t\t%lu SysTick ticks\n", funSysTick32() - start_ticks);

	for (;;) {
		uint16_t color = st7735_colors[color_index++ %
			(sizeof(st7735_colors) / sizeof(st7735_colors[0]))];
		uint8_t x = index++ % ST7735_WIDTH;
		uint8_t y = index++ % ST7735_HEIGHT;
		uint32_t start_ticks = funSysTick32();

		switch (drawing) {
		case 1:
			tft_print("Hello World 222", &font_8x8, 0, 0, ST_WHITE);
			printf("text: \t\t\t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 2:
			tft_draw_line(x, 0, x, ST7735_HEIGHT, color, 1);
			printf("vertical line: \t\t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 3:
			tft_draw_line(0, y, ST7735_WIDTH, y, color, 1);
			printf("horizontal line: \t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 4:
			tft_draw_line(x, y, x + 30, y + 80, color, 1);
			printf("diagonal line: \t\t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
		case 5:
			tft_draw_rect(x, y, 20, 20, color);
			printf("rectangle: \t\t%lu SysTick ticks\n",
					funSysTick32() - start_ticks);
			break;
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
		st7735_fill(ST_PURPLE);
		Delay_Ms(500);
	}
}
