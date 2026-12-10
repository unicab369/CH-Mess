#include "ch32fun.h"

#define LED_PIN PD4 // TIM2_CH1 in the default pin mapping.
#define PWM_FREQUENCY_HZ 1000u
#define PWM_PERIOD_TICKS (FUNCONF_SYSTEM_CORE_CLOCK / PWM_FREQUENCY_HZ)
#define FADE_LEVEL_MAX 100u // More levels make the fade smoother.

// Fade duration applies to each direction; repeat spacing is the pause at minimum brightness.
typedef struct {
	uint16_t fade_duration_ms;
	uint16_t repeat_spacing_ms;
} fade_t;

static const fade_t fade = {
	.fade_duration_ms = 500,
	.repeat_spacing_ms = 1000,
};

static volatile uint8_t fade_level;
static volatile uint8_t rising = 1;
static volatile uint32_t fade_tick_count;
static volatile uint32_t pause_tick_count;

void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	TIM2->INTFR = (uint16_t)~TIM_UIF;

	// Hold at minimum brightness for the configured pause between fade cycles.
	if (pause_tick_count) {
		pause_tick_count--;
		return;
	}

	// Split the configured fade duration into 100 evenly timed brightness changes.
	// Convert the requested fade time into PWM periods per brightness step.
	uint32_t ticks_per_step = ((uint32_t)fade.fade_duration_ms * PWM_FREQUENCY_HZ) /
							(FADE_LEVEL_MAX * 1000u);
	if (!ticks_per_step) ticks_per_step = 1;
	// Wait for enough PWM periods before changing the next brightness level.
	if (++fade_tick_count < ticks_per_step) return;
	fade_tick_count = 0;

	if (rising) {
		// Reverse direction at full brightness.
		if (fade_level >= FADE_LEVEL_MAX) rising = 0;
		else fade_level++;
	} else if (!fade_level) {
		// At minimum brightness, start fading up after the configured repeat pause.
		rising = 1;
		pause_tick_count = ((uint32_t)fade.repeat_spacing_ms * PWM_FREQUENCY_HZ) / 1000u;
	} else {
		// Continue fading down one level at a time.
		fade_level--;
	}

	// Square the fade level for a gamma-like curve that looks smoother to the eye.
	TIM2->CH1CVR = (PWM_PERIOD_TICKS * (uint32_t)fade_level * fade_level) /
					(FADE_LEVEL_MAX * FADE_LEVEL_MAX);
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

	TIM2->PSC = 0; // Count directly from the timer clock for a 1 kHz PWM rate.
	TIM2->ATRLR = PWM_PERIOD_TICKS; // Set the number of timer counts in each PWM cycle.
	// Configure CH1 for PWM mode with compare preload.
	TIM2->CHCTLR1 = TIM_OC1M_2 | TIM_OC1M_1 | TIM_OC1PE;
	TIM2->CTLR1 = TIM_ARPE; 	// Apply auto-reload changes at PWM cycle boundaries.
	TIM2->CCER = TIM_CC1E; 		// Enable the TIM2_CH1 output on PD4.
	TIM2->CH1CVR = 0; 			// Start at zero duty cycle so the LED begins off.
	TIM2->DMAINTENR = TIM_UIE; 	// Request an interrupt at the end of each PWM cycle.
	TIM2->SWEVGR = TIM_UG; 		// Load the settings
	TIM2->INTFR = (uint16_t)~TIM_UIF; 	// Clear the update flag
	TIM2->CTLR1 |= TIM_CEN; // Start PWM and the periodic fade timing interrupts.
	NVIC_EnableIRQ(TIM2_IRQn);

	for (;;) {
	}
}
