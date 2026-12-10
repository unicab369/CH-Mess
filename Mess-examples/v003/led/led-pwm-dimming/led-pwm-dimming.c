#include "ch32fun.h"

#define LED_PIN PD4 // TIM2_CH1 in the default pin mapping.
#define PWM_FREQUENCY_HZ 1000u
#define PWM_PERIOD_TICKS (FUNCONF_SYSTEM_CORE_CLOCK / PWM_FREQUENCY_HZ)
#define FADE_STEP 5u
#define FADE_STEP_INTERVAL_MS 10u

int main(void) {
	SystemInit();
	funGpioInitAll();

	// Route TIM2_CH1 to PD4 and configure the pin for timer output.
	AFIO->PCFR1 &= ~AFIO_PCFR1_TIM2_REMAP;
	funPinMode(LED_PIN, GPIO_CFGLR_OUT_10Mhz_AF_PP);

	// Set up edge-aligned PWM. The timer generates the waveform without CPU toggling.
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2;
	TIM2->PSC = 0;
	TIM2->ATRLR = PWM_PERIOD_TICKS - 1u;
	TIM2->CHCTLR1 = TIM_OC1M_2 | TIM_OC1M_1 | TIM_OC1PE;
	TIM2->CTLR1 = TIM_ARPE;
	TIM2->CCER = TIM_CC1E;
	TIM2->CH1CVR = 0;
	TIM2->SWEVGR = TIM_UG;
	TIM2->CTLR1 |= TIM_CEN;

	// Raise and lower the duty cycle to fade the LED up and down repeatedly.
	uint16_t duty = 0;
	uint8_t rising = 1;
	uint32_t last_step = funSysTick32();
	for (;;) {
		uint32_t now = funSysTick32();
		if (now - last_step >= FADE_STEP_INTERVAL_MS * (FUNCONF_SYSTEM_CORE_CLOCK / 1000u)) {
			last_step = now;
			if (rising) {
				if (duty + FADE_STEP >= PWM_PERIOD_TICKS) rising = 0;
				else duty += FADE_STEP;
			} else {
				if (duty <= FADE_STEP) rising = 1;
				else duty -= FADE_STEP;
			}
			TIM2->CH1CVR = duty;
		}
	}
}
