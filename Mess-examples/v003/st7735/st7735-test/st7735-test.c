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
	tft_set_background(ST_PURPLE);

	Point16_t triangle[] = {{30, 30}, {40, 60}, {80, 70}};
	Point16_t hexagon[6];
	uint8_t drawing = 1, index = 0, color_index = 0;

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
			printf("\ntext (8 lines): \t%lu SysTick ticks\n", funSysTick32() - start_ticks);
			break;
		case 2: {
			uint32_t line_ticks = 0;
			for (uint16_t x_pos = 0; x_pos < ST7735_WIDTH; ++x_pos) {
				start_ticks = funSysTick32();
				tft_draw_vLine(x_pos, 0, ST7735_HEIGHT, color, 1);
				line_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("vertical line sweep: \t%lu SysTick ticks\n", line_ticks);
			break;
		}
		case 3: {
			uint32_t line_ticks = 0;
			for (uint16_t y_pos = 0; y_pos < ST7735_HEIGHT; ++y_pos) {
				start_ticks = funSysTick32();
				tft_draw_hLine(0, y_pos, ST7735_WIDTH, color, 1);
				line_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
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
			}
			printf("diagonal line sweep: \t%lu SysTick ticks\n", line_ticks);
			break;
		}
		case 5: {
			uint32_t rectangle_ticks = 0;
			for (int16_t width = ST7735_WIDTH - 4; width >= 4; width -= 2) {
				int16_t height = width * ST7735_HEIGHT / ST7735_WIDTH;
				if (height > ST7735_HEIGHT - 4) height = ST7735_HEIGHT - 4;
				uint16_t x0 = (ST7735_WIDTH - width) >> 1;
				uint16_t y0 = (ST7735_HEIGHT - height) >> 1;
				start_ticks = funSysTick32();
				tft_draw_rect(x0, y0, width, height, color);
				rectangle_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(1);
			}
			printf("rectangle nest: \t%lu SysTick ticks\n", rectangle_ticks);
			break;
		}
		case 6: {
			uint32_t fill_ticks = 0;
			for (int16_t width = 4; width <= ST7735_WIDTH - 4; width += 2) {
				int16_t height = width * ST7735_HEIGHT / ST7735_WIDTH;
				if (height > ST7735_HEIGHT - 4) height = ST7735_HEIGHT - 4;
				uint16_t x0 = (ST7735_WIDTH - width) >> 1;
				uint16_t y0 = (ST7735_HEIGHT - height) >> 1;
				start_ticks = funSysTick32();
				tft_fill_rect(x0, y0, width, height, color);
				fill_ticks += (uint32_t)(funSysTick32() - start_ticks);
			}
			printf("filled rectangle sweep: %lu SysTick ticks\n", fill_ticks);
			break;
		}
		case 7: {
			uint32_t poly2_ticks = 0;
			int16_t center_x = ST7735_WIDTH / 2;
			int16_t center_y = ST7735_HEIGHT / 2;
			for (int16_t size = 1; size <= ST7735_HEIGHT / 2 - 3; ++size) {
				triangle[0] = (Point16_t){ center_x, center_y - size };
				triangle[1] = (Point16_t){ center_x - size, center_y + size };
				triangle[2] = (Point16_t){ center_x + size, center_y + size };
				start_ticks = funSysTick32();
				tft_draw_poly(triangle, 3, ST_YELLOW, 1);
				poly2_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(3);
			}
			printf("growing poly: \t\t%lu SysTick ticks\n", poly2_ticks);
			break;
		}
		case 8: {
			uint32_t solid_poly_ticks = 0;
			int16_t center_x = ST7735_WIDTH / 2;
			int16_t center_y = ST7735_HEIGHT / 2;
			for (int16_t size = 1; size <= ST7735_HEIGHT / 2 - 3; ++size) {
				hexagon[0] = (Point16_t){ center_x - size, center_y };
				hexagon[1] = (Point16_t){ center_x - size / 2, center_y - size };
				hexagon[2] = (Point16_t){ center_x + size / 2, center_y - size };
				hexagon[3] = (Point16_t){ center_x + size, center_y };
				hexagon[4] = (Point16_t){ center_x + size / 2, center_y + size };
				hexagon[5] = (Point16_t){ center_x - size / 2, center_y + size };
				start_ticks = funSysTick32();
				tft_draw_solid_poly(hexagon, 6, ST_RED);
				solid_poly_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("growing solid poly: \t%lu SysTick ticks\n", solid_poly_ticks);
			break;
		}
		case 9: {
			uint32_t solid_poly_ticks = 0;
			int16_t center_x = ST7735_WIDTH / 2;
			int16_t center_y = ST7735_HEIGHT / 2;
			for (int16_t size = 1; size <= ST7735_HEIGHT / 2 - 3; ++size) {
				hexagon[0] = (Point16_t){ center_x - size, center_y };
				hexagon[1] = (Point16_t){ center_x - size / 2, center_y - size };
				hexagon[2] = (Point16_t){ center_x + size / 2, center_y - size };
				hexagon[3] = (Point16_t){ center_x + size, center_y };
				hexagon[4] = (Point16_t){ center_x + size / 2, center_y + size };
				hexagon[5] = (Point16_t){ center_x - size / 2, center_y + size };
				start_ticks = funSysTick32();
				tft_draw_solid_poly2(hexagon, 6, ST_RED);
				solid_poly_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("growing solid poly2: \t%lu SysTick ticks\n", solid_poly_ticks);
			break;
		}
		case 10: {
			uint32_t circle_ticks = 0;
			Point16_t center = { ST7735_WIDTH / 2, ST7735_HEIGHT / 2 };
			for (uint8_t radius = 1; radius <= ST7735_HEIGHT / 2 - 4; ++radius) {
				start_ticks = funSysTick32();
				tft_draw_circle(center, radius, 0x07E0);
				circle_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("growing circle: \t%lu SysTick ticks\n", circle_ticks);
			break;
		}
		case 11: {
			uint32_t filled_circle_ticks = 0;
			Point16_t center = { ST7735_WIDTH / 2, ST7735_HEIGHT / 2 };
			for (uint8_t radius = 1; radius <= ST7735_HEIGHT / 2 - 4; ++radius) {
				start_ticks = funSysTick32();
				tft_draw_filled_circle(center, radius, 0x07E0);
				filled_circle_ticks += (uint32_t)(funSysTick32() - start_ticks);
				Delay_Ms(2);
			}
			printf("growing filled circle: \t%lu SysTick ticks\n", filled_circle_ticks);
			break;
		}
		default:
			tft_draw_ring((Point16_t){100, 50}, 20, 0x07E0, 5);
			printf("ring: \t\t\t%lu SysTick ticks\n", funSysTick32() - start_ticks);
			break;
		}

		drawing = drawing == 12u ? 1u : drawing + 1u;
		Delay_Ms(500);
	}
}
