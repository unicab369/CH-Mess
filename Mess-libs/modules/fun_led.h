#ifndef FUN_LED_H
#define FUN_LED_H

#include "ch32fun.h"

// TIM2's 1 kHz tick supports millisecond phases up to 65 seconds.
#define FUN_LED_TIMER_TICK_HZ 1000u
#define FUN_LED_TIMER_PRESCALER (FUNCONF_SYSTEM_CORE_CLOCK / FUN_LED_TIMER_TICK_HZ - 1u)

typedef struct {
	uint8_t pin;
	volatile uint8_t pulse_count;
	volatile uint16_t pulse_ms;
	volatile uint16_t pulse_spacing_ms;
	volatile uint16_t repeat_delay_ms;
	volatile uint8_t pulses_remaining;
	volatile uint8_t led_is_on;
} pulse_t;

static pulse_t *fun_led_config;
static void (*fun_led_callback)(void);

static void fun_led_tim2_callback(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	// Clear TIM2's update flag before scheduling the next interval.
	TIM2->INTFR = (uint16_t)~TIM_UIF;

	uint32_t interval_ms;
	if (fun_led_config->led_is_on) {
		// End this pulse and choose the inter-pulse gap or repeat delay.
		funDigitalWrite(fun_led_config->pin, FUN_LOW);
		fun_led_config->led_is_on = 0;
		fun_led_config->pulses_remaining--;
		interval_ms = fun_led_config->pulses_remaining
			? fun_led_config->pulse_spacing_ms
			: fun_led_config->repeat_delay_ms;
	} else {
		// Start a pulse and reload the count after the repeat delay.
		funDigitalWrite(fun_led_config->pin, FUN_HIGH);
		fun_led_config->led_is_on = 1;
		if (!fun_led_config->pulses_remaining)
			fun_led_config->pulses_remaining = fun_led_config->pulse_count;
		interval_ms = fun_led_config->pulse_ms;
	}

	// Load the selected duration and restart TIM2 from zero.
	TIM2->ATRLR = (uint16_t)(interval_ms * (FUN_LED_TIMER_TICK_HZ / 1000u));
	TIM2->CNT = 0;
}

void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (fun_led_callback) fun_led_callback();
}

// Configure an active-high LED and start its repeating pulse pattern on TIM2.
void fun_led_pulse_setup(pulse_t *config) {
	if (!config || !config->pulse_count || !config->pulse_ms ||
		!config->repeat_delay_ms
    ) return;

    funPinMode(config->pin, GPIO_CFGLR_OUT_10Mhz_PP);
	funDigitalWrite(config->pin, FUN_LOW);

	fun_led_config = config;
	fun_led_callback = fun_led_tim2_callback;
	config->pulses_remaining = config->pulse_count;
	config->led_is_on = 1;

	RCC->APB1PCENR |= RCC_APB1Periph_TIM2; // Supply the peripheral clock to TIM2.
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2; // Hold TIM2 in reset to clear old settings.
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2; // Release reset so TIM2 can be configured.

	TIM2->PSC = FUN_LED_TIMER_PRESCALER; // Set the counter rate to 1 kHz.
	TIM2->ATRLR = (uint16_t)(config->pulse_ms * (FUN_LED_TIMER_TICK_HZ / 1000u)); // Set the first pulse duration.
	TIM2->DMAINTENR = TIM_UIE; // Request an interrupt when the counter reaches its limit.
	TIM2->SWEVGR = TIM_UG; // Apply the prescaler and reload settings immediately.
	TIM2->INTFR = (uint16_t)~TIM_UIF; // Clear the update flag raised by the reload event.
	TIM2->CNT = 0; // Start the first pulse with a full timer interval.
	TIM2->CTLR1 = TIM_CEN; // Start the timer counter.
	NVIC_EnableIRQ(TIM2_IRQn);
}

#endif // FUN_LED_H
