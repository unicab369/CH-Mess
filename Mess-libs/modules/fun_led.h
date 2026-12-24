/*
 * Led driver
 * 12-24-2026 unithecat
 * Note: this code was generated
 */

#ifndef FUN_LED_H
#define FUN_LED_H

#include "ch32fun.h"

// TIM2's 1 kHz tick supports millisecond phases up to 65 seconds.
#define FUN_LED_TIMER_TICK_HZ 1000u
#define FUN_LED_TIMER_PRESCALER (FUNCONF_SYSTEM_CORE_CLOCK / FUN_LED_TIMER_TICK_HZ - 1u)
#define FUN_LED_PWM_FREQUENCY_HZ 1000u
#define FUN_LED_FADE_LEVEL_MAX 100u
#define FUN_LED_PWM_PERIOD_TICKS (FUNCONF_SYSTEM_CORE_CLOCK / FUN_LED_PWM_FREQUENCY_HZ)

typedef struct {
	uint8_t pin;                          // GPIO output for the LED.
	volatile uint8_t pulse_count;         // Number of pulses in each group.
	volatile uint16_t pulse_ms;           // LED on-time for each pulse.
	volatile uint16_t pulse_spacing_ms;   // Off-time between pulses in a group.
	volatile uint16_t repeat_delay_ms;    // Off-time after the last pulse.
	volatile uint8_t pulses_remaining;    // Runtime count of pulses left in this group.
	volatile uint8_t led_is_on;           // Runtime LED state: nonzero when on.
} pulse_t;

typedef struct {
	uint8_t pin;                          // GPIO pin with the PWM LED output.
	volatile uint16_t fade_duration_ms;   // Time for one fade direction, up or down.
	uint16_t repeat_spacing_ms;           // Pause at minimum brightness before fading up.
	volatile uint8_t max_brightness;      // Peak PWM duty as a percentage from 0 to 100.
	volatile uint8_t fade_level;          // Current gamma curve level from 0 to 100.
	volatile uint8_t rising;              // Nonzero while brightness is increasing.
	volatile uint32_t fade_tick_count;    // PWM periods counted toward the next fade step.
	volatile uint32_t pause_tick_count;   // PWM periods left in the repeat pause.
} fade_t;

static pulse_t *fun_led_pulse;
static fade_t *fun_led_dimming;
static void (*fun_led_callback)(void);

static void fun_led_pulse_cb(void) {
	uint32_t interval_ms;
	if (fun_led_pulse->led_is_on) {
		// End this pulse and choose the inter-pulse gap or repeat delay.
		funDigitalWrite(fun_led_pulse->pin, FUN_LOW);
		fun_led_pulse->led_is_on = 0;
		fun_led_pulse->pulses_remaining--;
		interval_ms = fun_led_pulse->pulses_remaining
                        ? fun_led_pulse->pulse_spacing_ms
                        : fun_led_pulse->repeat_delay_ms;
	} else {
		// Start a pulse and reload the count after the repeat delay.
		funDigitalWrite(fun_led_pulse->pin, FUN_HIGH);
		fun_led_pulse->led_is_on = 1;
		if (!fun_led_pulse->pulses_remaining)
			fun_led_pulse->pulses_remaining = fun_led_pulse->pulse_count;
		interval_ms = fun_led_pulse->pulse_ms;
	}

	// Load the selected duration and restart TIM2 from zero.
	TIM2->ATRLR = (uint16_t)(interval_ms * (FUN_LED_TIMER_TICK_HZ / 1000u));
	TIM2->CNT = 0;
}

// Advance the gamma-corrected fade and hold at minimum between repeats.
static void fun_led_dimming_cb(void) {
	// Hold at minimum brightness during the configured repeat pause.
	if (fun_led_dimming->pause_tick_count) {
		fun_led_dimming->pause_tick_count--;
		return;
	}

	// Convert the requested fade duration into PWM periods per brightness step.
	uint32_t ticks_per_step = ((uint32_t)fun_led_dimming->fade_duration_ms *
                            FUN_LED_PWM_FREQUENCY_HZ) / (FUN_LED_FADE_LEVEL_MAX * 1000u);
	if (!ticks_per_step) ticks_per_step = 1;
	if (++fun_led_dimming->fade_tick_count < ticks_per_step) return;
	fun_led_dimming->fade_tick_count = 0;

	if (fun_led_dimming->rising) {
		if (fun_led_dimming->fade_level >= FUN_LED_FADE_LEVEL_MAX)
			fun_led_dimming->rising = 0;
		else
			fun_led_dimming->fade_level++;
	} else if (!fun_led_dimming->fade_level) {
		fun_led_dimming->rising = 1;
		fun_led_dimming->pause_tick_count = (uint32_t)fun_led_dimming->repeat_spacing_ms *
                                            FUN_LED_PWM_FREQUENCY_HZ / 1000u;
	} else {
		fun_led_dimming->fade_level--;
	}

	// Apply a squared duty curve for a smoother-looking fade.
	uint32_t duty = (FUN_LED_PWM_PERIOD_TICKS * (uint32_t)fun_led_dimming->fade_level *
		fun_led_dimming->fade_level) / (FUN_LED_FADE_LEVEL_MAX * FUN_LED_FADE_LEVEL_MAX);
	TIM2->CH1CVR = duty * fun_led_dimming->max_brightness / 100u;
}

void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	// Clear TIM2's update flag before scheduling the next interval.
	TIM2->INTFR = (uint16_t)~TIM_UIF;
	if (fun_led_callback) fun_led_callback();
}

// Configure an active-high LED and start its repeating pulse pattern on TIM2.
void fun_led_pulse_setup(pulse_t *config) {
	if (!config || !config->pulse_count || !config->pulse_ms ||
		!config->repeat_delay_ms
    ) return;

    funPinMode(config->pin, GPIO_CFGLR_OUT_10Mhz_PP);
	funDigitalWrite(config->pin, FUN_LOW);

	fun_led_pulse = config;
	fun_led_callback = fun_led_pulse_cb;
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

// Configure TIM2_CH1 PWM and start a repeating gamma-corrected fade.
void fun_led_dimming_setup(fade_t *config) {
	if (!config || !config->fade_duration_ms) return;

	fun_led_dimming = config;
	fun_led_callback = fun_led_dimming_cb;
	config->fade_level = 0;
	config->rising = 1;
	config->fade_tick_count = 0;
	config->pause_tick_count = 0;

	AFIO->PCFR1 &= ~AFIO_PCFR1_TIM2_REMAP;
	funPinMode(config->pin, GPIO_CFGLR_OUT_10Mhz_AF_PP);
	RCC->APB2PCENR |= RCC_APB2Periph_GPIOD;
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2;
	TIM2->PSC = 0;
	TIM2->ATRLR = FUN_LED_PWM_PERIOD_TICKS - 1u;
	TIM2->CHCTLR1 = TIM_OC1M_2 | TIM_OC1M_1 | TIM_OC1PE;
	TIM2->CTLR1 = TIM_ARPE;
	TIM2->CCER = TIM_CC1E;
	TIM2->CH1CVR = 0;
	TIM2->DMAINTENR = TIM_UIE;
	TIM2->SWEVGR = TIM_UG;
	TIM2->INTFR = (uint16_t)~TIM_UIF;
	TIM2->CTLR1 |= TIM_CEN;
	NVIC_EnableIRQ(TIM2_IRQn);
}

#endif // FUN_LED_H
