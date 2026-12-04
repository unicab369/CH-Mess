#include "ch32fun.h"

#define TFT_CS    PB4
#define TFT_DC    PB10
#define TFT_RESET PB22

#include "../../../Mess-libs/spi/spi_port.h"
#include "../../../Mess-libs/spi/fun_st7735.h"

int main(void) {
	SystemInit();
	SPI_INIT();
	// R8_SPI0_CLOCK_DIV = 60; // Conservative 1 MHz SPI clock at 60 MHz system clock.
	SPI_CONFIGURE_PINS(TFT_RESET, TFT_DC);
	SPI_RESET(TFT_RESET, 100);
	st7735_init(160, 80, TFT_CS);

	st7735_fill(ST_BLACK);
	tft_draw_rect_fill(0, 0, 40, 80, ST_RED);
	tft_draw_rect_fill(40, 0, 40, 80, ST_GREEN);
	tft_draw_rect_fill(80, 0, 40, 80, ST_BLUE);
	tft_draw_rect_fill(120, 0, 40, 80, ST_WHITE);
	tft_set_background(ST_BLACK);
	textStyle_t text_style = { &font_8x8, ST_YELLOW, ST_RED, ROTATE_0 };
	tft_draw_str("CH582", &text_style, 4, 34);

	while (1) { }
}
