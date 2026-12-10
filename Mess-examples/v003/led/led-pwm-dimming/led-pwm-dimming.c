#include "ch32fun.h"

#define LED_PIN PD4 // TIM2_CH1 in the default pin mapping.
#define PWM_FREQUENCY_HZ 1000u
#define PWM_PERIOD_TICKS (FUNCONF_SYSTEM_CORE_CLOCK / PWM_FREQUENCY_HZ)
#define FADE_UPDATE_DIVIDER 10u // Change brightness every 10 PWM periods (10 ms).
#define FADE_STEP (PWM_PERIOD_TICKS / 100u) // 100 steps produce a roughly 1-second fade.

static volatile uint16_t duty;
static volatile uint8_t rising = 1;
static volatile uint8_t pwm_periods;

void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	TIM2->INTFR = (uint16_t)~TIM_UIF;

	// PWM continues in hardware; update brightness only once every 10 periods.
	if (++pwm_periods < FADE_UPDATE_DIVIDER) return;
	pwm_periods = 0;

	if (rising) {
		if (duty + FADE_STEP >= PWM_PERIOD_TICKS) {
			duty = PWM_PERIOD_TICKS;
			rising = 0;
		} else {
			duty += FADE_STEP;
		}
	} else if (duty <= FADE_STEP) {
		duty = 0;
		rising = 1;
	} else {
		duty -= FADE_STEP;
	}
	TIM2->CH1CVR = duty;
}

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
	TIM2->ATRLR = PWM_PERIOD_TICKS;
	TIM2->CHCTLR1 = TIM_OC1M_2 | TIM_OC1M_1 | TIM_OC1PE;
	TIM2->CTLR1 = TIM_ARPE;
	TIM2->CCER = TIM_CC1E;
	TIM2->CH1CVR = 0;
	TIM2->DMAINTENR = TIM_UIE;
	TIM2->SWEVGR = TIM_UG;
	TIM2->INTFR = (uint16_t)~TIM_UIF;
	TIM2->CTLR1 |= TIM_CEN;
	NVIC_EnableIRQ(TIM2_IRQn);

	for (;;) {
	}
}
