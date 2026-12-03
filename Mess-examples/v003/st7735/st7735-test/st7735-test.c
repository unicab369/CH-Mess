#include <stdio.h>
#include <stdint.h>
#include "ch32fun.h"

#include "../../../../Mess-libs/spi/spi_port.h"
#include "../../../../Mess-libs/spi/fun_st7735.h"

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
	tft_set_background(ST_PURPLE);

	point16_t triangle[] = {{30, 30}, {40, 60}, {80, 70}};
	point16_t hexagon[6];
	uint8_t drawing = 1, index = 0, color_index = 0;

	for (;;) {
		st7735_fill(ST_PURPLE);
		uint16_t color = st7735_colors[color_index++ %
			(sizeof(st7735_colors) / sizeof(st7735_colors[0]))];
		uint8_t x = index++ % TFT_WIDTH;
		uint8_t y = index++ % TFT_HEIGHT;
		uint32_t start_ticks = funSysTick32();

		switch (drawing) {
		case 1:
			tft_draw_str("ST7735 text test", &font_8x8, 0, 0, ST_WHITE, ROTATE_0);
			tft_draw_str("Line two", &font_8x8, 0, 8, ST_WHITE, ROTATE_0);
			tft_draw_str("Line three", &font_8x8, 0, 16, ST_WHITE, ROTATE_0);
			tft_draw_str("Line four", &font_8x8, 0, 24, ST_WHITE, ROTATE_0);
			tft_draw_str("Line five", &font_8x8, 0, 32, ST_WHITE, ROTATE_0);
			tft_draw_str("Line six", &font_8x8, 0, 40, ST_WHITE, ROTATE_0);
			tft_draw_str("Line seven", &font_8x8, 0, 48, ST_WHITE, ROTATE_0);
			tft_draw_str("Line eight", &font_8x8, 0, 56, ST_WHITE, ROTATE_0);
			printf("\ntext: \t\t%luK ticks\n", ((unsigned long)(funSysTick32() - start_ticks) + 500UL) / 1000UL);
			break;
		case 2: {
			uint32_t line_ticks = 0;
			for (uint16_t x_pos = 0; x_pos < TFT_WIDTH; ++x_pos) {
				start_ticks = funSysTick32();
				tft_draw_vLine(x_pos, 0, TFT_HEIGHT, color);
				line_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("vLine: \t\t%luK ticks\n", ((unsigned long)line_ticks + 500UL) / 1000UL);
			break;
		}
		case 3: {
			uint32_t line_ticks = 0;
			for (uint16_t y_pos = 0; y_pos < TFT_HEIGHT; ++y_pos) {
				start_ticks = funSysTick32();
				tft_draw_hLine(0, y_pos, TFT_WIDTH, color);
				line_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("hLine: \t\t%luK ticks\n", ((unsigned long)line_ticks + 500UL) / 1000UL);
			break;
		}
		case 4: {
			uint32_t line_ticks = 0;
			for (int16_t offset = -(TFT_HEIGHT - 1); offset < TFT_WIDTH; ++offset) {
				uint16_t x0 = offset > 0 ? offset : 0;
				uint16_t y0 = offset < 0 ? -offset : 0;
				uint16_t x1 = offset + TFT_HEIGHT - 1 < TFT_WIDTH
					? offset + TFT_HEIGHT - 1 : TFT_WIDTH - 1u;
				uint16_t y1 = x1 - offset;
				start_ticks = funSysTick32();
				tft_draw_line(x0, y0, x1, y1, color, 1);
				line_ticks += (uint32_t)(funSysTick32() - start_ticks);
			}
			printf("line: \t\t%luK ticks\n", ((unsigned long)line_ticks + 500UL) / 1000UL);
			break;
		}
		case 5: {
			uint32_t rectangle_ticks = 0;
			for (int16_t width = TFT_WIDTH - 4; width >= 4; width -= 2) {
				int16_t height = width * TFT_HEIGHT / TFT_WIDTH;
				if (height > TFT_HEIGHT - 4) height = TFT_HEIGHT - 4;
				uint16_t x0 = (TFT_WIDTH - width) >> 1;
				uint16_t y0 = (TFT_HEIGHT - height) >> 1;
				start_ticks = funSysTick32();
				tft_draw_rect(x0, y0, width, height, color);
				rectangle_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(1);
			}
			printf("rect: \t\t%luK ticks\n", ((unsigned long)rectangle_ticks + 500UL) / 1000UL);
			break;
		}
		case 6: {
			uint32_t rect_fill_ticks = 0;
			for (int16_t width = 4; width <= TFT_WIDTH - 4; width += 2) {
				int16_t height = width * TFT_HEIGHT / TFT_WIDTH;
				if (height > TFT_HEIGHT - 4) height = TFT_HEIGHT - 4;
				uint16_t x0 = (TFT_WIDTH - width) >> 1;
				uint16_t y0 = (TFT_HEIGHT - height) >> 1;
				start_ticks = funSysTick32();
				tft_draw_rect_fill(x0, y0, width, height, color);
				rect_fill_ticks += (uint32_t)(funSysTick32() - start_ticks);
			}
			printf("rect fill: \t%luK ticks\n", ((unsigned long)rect_fill_ticks + 500UL) / 1000UL);
			break;
		}
		case 7: {
			uint32_t poly_ticks = 0;
			int16_t center_x = TFT_WIDTH / 2;
			int16_t center_y = TFT_HEIGHT / 2;
			for (int16_t size = 1; size <= TFT_HEIGHT / 2 - 3; ++size) {
				triangle[0] = (point16_t){ center_x, center_y - size };
				triangle[1] = (point16_t){ center_x - size, center_y + size };
				triangle[2] = (point16_t){ center_x + size, center_y + size };
				start_ticks = funSysTick32();
				tft_draw_poly(triangle, 3, ST_YELLOW, 1);
				poly_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(3);
			}
			printf("poly: \t\t%luK ticks\n", ((unsigned long)poly_ticks + 500UL) / 1000UL);
			break;
		}
		case 8: {
			uint32_t poly_fill_ticks = 0;
			int16_t center_x = TFT_WIDTH / 2;
			int16_t center_y = TFT_HEIGHT / 2;
			for (int16_t size = 1; size <= TFT_HEIGHT / 2 - 3; ++size) {
				hexagon[0] = (point16_t){ center_x - size, center_y };
				hexagon[1] = (point16_t){ center_x - size / 2, center_y - size };
				hexagon[2] = (point16_t){ center_x + size / 2, center_y - size };
				hexagon[3] = (point16_t){ center_x + size, center_y };
				hexagon[4] = (point16_t){ center_x + size / 2, center_y + size };
				hexagon[5] = (point16_t){ center_x - size / 2, center_y + size };
				start_ticks = funSysTick32();
				tft_draw_poly_fill(hexagon, 6, ST_RED);
				poly_fill_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("poly fill: \t%luK ticks\n", ((unsigned long)poly_fill_ticks + 500UL) / 1000UL);
			break;
		}
		case 9: {
			uint32_t circle_ticks = 0;
			point16_t center = { TFT_WIDTH / 2, TFT_HEIGHT / 2 };
			for (uint8_t radius = 1; radius <= TFT_HEIGHT / 2 - 4; ++radius) {
				start_ticks = funSysTick32();
				tft_draw_circle(center, radius, 0x07E0);
				circle_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("circle: \t%luK ticks\n", ((unsigned long)circle_ticks + 500UL) / 1000UL);
			break;
		}
		case 10: {
			uint32_t circle_fill_ticks = 0;
			point16_t center = { TFT_WIDTH / 2, TFT_HEIGHT / 2 };
			for (uint8_t radius = 1; radius <= TFT_HEIGHT / 2 - 4; ++radius) {
				start_ticks = funSysTick32();
				tft_draw_circle_fill(center, radius, 0x07E0);
				circle_fill_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("circle fill: \t%luK ticks\n", ((unsigned long)circle_fill_ticks + 500UL) / 1000UL);
			break;
		}
		case 11: {
			uint32_t ring_ticks = 0;
			point16_t center = { TFT_WIDTH >> 1, TFT_HEIGHT >> 1 };
			for (int16_t radius = 3; radius <= (TFT_HEIGHT >> 1) - 4; radius += 6) {
				start_ticks = funSysTick32();
				tft_draw_ring(center, radius, 0x07E0, 2);
				ring_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(4);
			}
			printf("ring: \t\t%luK ticks\n", ((unsigned long)ring_ticks + 500UL) / 1000UL);
			break;
		}
		default:
			break;
		}

		drawing = drawing == 11u ? 1u : drawing + 1u;
		Delay_Ms(500);
	}
}
