// Simple WS2812B color-cycle example for the CH32V003.
// Connect the LED data input to PC6 and share ground with the MCU.

#include "ch32fun.h"

#define WS2812DMA_IMPLEMENTATION
#define WSGRB
#define NR_LEDS 24

#include "ws2812b_dma_spi_led_driver.h"

static volatile uint32_t led_color;

uint32_t WS2812BLEDCallback(int ledno) {
	(void)ledno;
	return led_color;
}

int main(void) {
	static const uint32_t colors[] = {
		0x0000FF, // Red
		0x00FF00, // Green
		0xFF0000, // Blue
	};

	SystemInit();
	WS2812BDMAInit();

	for (;;) {
		for (unsigned int i = 0; i < sizeof(colors) / sizeof(colors[0]); ++i) {
			led_color = colors[i];
			WS2812BDMAStart(NR_LEDS);
			while (WS2812BLEDInUse) { }
			Delay_Ms(500);
		}
	}
}
