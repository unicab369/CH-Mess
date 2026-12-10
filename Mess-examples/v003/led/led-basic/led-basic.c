#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_led.h"

#define LED_PIN PD4
// Keep each pulse-count pattern active for this long before advancing.
#define CYCLE_DURATION_MS 6000u

// Set the pulse count, on-time, gap between pulses, and pause between groups.
static fun_led_config_t blink = {
	.pulse_count = 1,
	.pulse_ms = 150,
	.pulse_spacing_ms = 150,
	.repeat_delay_ms = 1000,
};

int main(void) {
	SystemInit();
	funGpioInitAll();
	// Configure PD4 and let the library's TIM2 interrupt run the pulse pattern.
	fun_led_setup(LED_PIN, &blink);

	// Keep one pulse per group for five seconds, then switch to two.
	Delay_Ms(CYCLE_DURATION_MS);
	blink.pulse_count = 2;

	// Keep two pulses per group for another five seconds, then switch to three.
	Delay_Ms(CYCLE_DURATION_MS);
	blink.pulse_count = 3;

	// TIM2 continues repeating three-pulse groups while main waits here.
	for (;;) {}
}
