#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_led.h"
#include <stdio.h>

#define CYCLE_DURATION_MS 7000u

// PD4 is TIM2_CH1 in the default pin mapping.
static fade_t fade = {
	.pin = PD4,
	.fade_duration_ms = 1000,
	.repeat_spacing_ms = 1000,
	.max_brightness = 50,
};

int main(void) {
	SystemInit();
	funGpioInitAll();
	// TIM2 generates PWM while its callback updates the fade level.
	fun_led_dimming_setup(&fade);
	printf("1000 ms fade duration\n");

	// Keep the 500 ms fade for five seconds, then make each fade take 100 ms.
	Delay_Ms(CYCLE_DURATION_MS);
	fade.fade_duration_ms = 100;
	printf("100 ms fade duration\n");

	for (;;) {
		// TIM2 handles PWM and fade timing without main-loop work.
		__WFI();
	}
}
