#include "ch32fun.h"
#include "../../../../Mess-libs/modules/fun_buzzer.h"

#define BUZZER_PIN PD3

// Keep defined to use the module's timer-driven PWM implementation.
// Remove it to use the GPIO implementation below.
#define BUZZER_MODE_PWM

#define GPIO_SWEEP_CYCLES 70u
#define GPIO_SWEEP_START_US 500u
#define GPIO_SWEEP_END_US 2300u

static uint16_t gpio_sweep_half_period_us(uint16_t index) {
	uint32_t t = index;
	return GPIO_SWEEP_START_US +
		((GPIO_SWEEP_END_US - GPIO_SWEEP_START_US) * t * t) /
		(GPIO_SWEEP_CYCLES * GPIO_SWEEP_CYCLES);
}

static void buzzer_init_gpio(void) {
	funPinMode(BUZZER_PIN, GPIO_CFGLR_OUT_50Mhz_PP);
	funDigitalWrite(BUZZER_PIN, 0);
}

static void buzzer_play_sweep_gpio(void) {
	for (uint16_t i = 0; i < GPIO_SWEEP_CYCLES; i++) {
		uint16_t half_period_us = gpio_sweep_half_period_us(i);
		funDigitalWrite(BUZZER_PIN, 1);
		Delay_Us(half_period_us);
		funDigitalWrite(BUZZER_PIN, 0);
		Delay_Us(half_period_us);
	}
	funDigitalWrite(BUZZER_PIN, 0);
}

int main(void) {
	SystemInit();
	funGpioInitAll();

#ifdef BUZZER_MODE_PWM
	fun_buzzer_pwm_init();
	buzzer_start();
	// Call buzzer_stop() from application code when playback should end.
	while (1) __WFI();
#else
	buzzer_init_gpio();
	while (1) {
		Delay_Ms(3000);
		buzzer_play_sweep_gpio();
	}
#endif
}
