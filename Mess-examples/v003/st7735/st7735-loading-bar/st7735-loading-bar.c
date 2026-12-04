#include <stdint.h>
#include <stdio.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/spi/spi_port.h"
#include "../../../../Mess-libs/spi/fun_st7735.h"

#define TFT_CS    PA1
#define TFT_DC    PD4
#define TFT_RESET PA2

int main(void) {
	SystemInit();
	funGpioInitAll();

	SPI_INIT();
	SPI_CONFIGURE_PINS(TFT_RESET, TFT_DC);
	SPI_RESET(TFT_RESET, 1);
	st7735_init(160, 80, TFT_CS);

	uint32_t report_start = funSysTick32();
	uint32_t ticks_total = 0;

	st7735_fill(ST_PURPLE);
	textStyle_t text_style = { &font_8x8, ST_WHITE, ST_PURPLE, ROTATE_0 };
	tft_draw_str("LOADING BAR", &text_style, 8, 4);
	TFT_ProgressBar progress_bar = {
		.x = 8,
		.y = 20,
		.width = 144,
		.height = 18,
		.stroke_width = 1,
		.stroke_color = ST_WHITE,
		.bg_color = ST_BLACK,
		.progress_color = ST_GREEN,
		.percent = 0
	};
	tft_draw_progress_bar(&progress_bar);

	for (;;) {
		for (uint8_t percent = 1; percent <= 100u; ++percent) {
			uint32_t start_ticks = funSysTick32();
			tft_update_progress_bar(&progress_bar, percent);
			ticks_total += (uint32_t)(funSysTick32() - start_ticks);
			Delay_Ms(5);

			uint32_t now = funSysTick32();
			if ((uint32_t)(now - report_start) >= FUNCONF_SYSTEM_CORE_CLOCK) {
				printf("loading bar: %luK ticks\n",
					(unsigned long)((ticks_total + 500UL) / 1000UL));
				ticks_total = 0;
				report_start = now;
			}
		}

		uint32_t start_ticks = funSysTick32();
		tft_update_progress_bar(&progress_bar, 0);
		ticks_total += (uint32_t)(funSysTick32() - start_ticks);
		Delay_Ms(5);
	}
}
