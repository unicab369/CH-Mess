#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_led.h"
#include <stdio.h>

#define LED_PIN PD4
// Keep each pulse-count pattern active for this long before advancing.
#define CYCLE_DURATION_MS 6000u

// Set the pulse count, on-time, gap between pulses, and pause between groups.
static pulse_t pulse = {
	.pin = LED_PIN,
	.pulse_count = 1,
	.pulse_ms = 150,
	.pulse_spacing_ms = 150,
	.repeat_delay_ms = 1000,
};

int main(void) {
	SystemInit();
	funGpioInitAll();
	// Configure PD4 and let the library's TIM2 interrupt run the pulse pattern.
	fun_led_pulse_setup(&pulse);
	printf("1 pulse per group\n");

	// Keep two pulses per group for another five seconds, then switch to three.
	Delay_Ms(CYCLE_DURATION_MS);
	pulse.pulse_count = 3;
	printf("3 pulses per group\n");

	// After six seconds, switch to a one-second on/off blink.
	Delay_Ms(CYCLE_DURATION_MS);
	pulse.pulse_count = 1;
	pulse.pulse_ms = 1000;
	pulse.repeat_delay_ms = 1000;
	printf("1 second on, 1 second off\n");

	Delay_Ms(CYCLE_DURATION_MS);
	pulse.pulse_count = 1;
	pulse.pulse_ms = 100;
	pulse.repeat_delay_ms = 100;
	printf("100 ms on, 100 ms off\n");

	// TIM2 continues repeating the final pattern while main waits here.
	for (;;) {}
}
