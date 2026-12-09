#include "ch32fun.h"

// TIM1_CH1 drives PD2. A resistor divider reduces its 3.3 V square wave
// before it reaches the PAM8302A input.
#define TONE_TIMER_HZ 1000000u
#define TONE_PRESCALER (FUNCONF_SYSTEM_CORE_CLOCK / TONE_TIMER_HZ - 1u)
#define TICKS_PER_MS (FUNCONF_SYSTEM_CORE_CLOCK / 1000u)

// Software volume: 0 = mute, 50 = loudest. Lower values narrow each pulse
// while keeping the note frequency; they also change the tone's timbre.
#define TONE_VOLUME_PERCENT 1
#if TONE_VOLUME_PERCENT > 50u
#error "TONE_VOLUME_PERCENT must be between 0 and 50"
#endif

typedef struct {
	uint16_t frequency_hz; // Zero is a rest.
	uint16_t duration_ms;
} melody_note_t;

static const melody_note_t melody[] = {
	// Each entry is one note in the melody: frequency in hertz, then duration in milliseconds.
	{262, 50}, {262, 50}, {392, 50}, {392, 50},
	{440, 50}, {440, 50}, {392, 100}, {0, 100},
	{349, 50}, {349, 50}, {330, 50}, {330, 50},
	{294, 50}, {294, 50}, {262, 100}, {0, 200},
};

static void play_note(uint16_t frequency_hz) {
	// Turn off the channel during rests so no tone reaches the amplifier.
	TIM1->CCER &= ~TIM_CC1E;
	if (frequency_hz == 0 || TONE_VOLUME_PERCENT == 0) return;

	uint32_t period = TONE_TIMER_HZ / frequency_hz;
	TIM1->ATRLR = period - 1u;
	// Set the pulse width from the volume setting; frequency comes from period.
	TIM1->CH1CVR = period * TONE_VOLUME_PERCENT / 200;
	TIM1->SWEVGR = TIM_UG;
	TIM1->CCER |= TIM_CC1E;
}

	// 47 kΩ from PD2 to A+, A− to GND, and 100 nF from A+ to GND.
int main(void) {
	SystemInit();
	funGpioInitAll();

	RCC->APB2PCENR |= RCC_APB2Periph_TIM1;
	RCC->APB2PRSTR |= RCC_APB2Periph_TIM1;
	RCC->APB2PRSTR &= ~RCC_APB2Periph_TIM1;
	AFIO->PCFR1 &= ~AFIO_PCFR1_TIM1_REMAP;
	funPinMode(PD2, GPIO_CFGLR_OUT_50Mhz_AF_PP);

	TIM1->PSC = TONE_PRESCALER;
	TIM1->CHCTLR1 = TIM_OC1M_2 | TIM_OC1M_1;
	TIM1->BDTR = TIM_MOE;
	TIM1->CTLR1 = TIM_CEN;

	uint8_t note_index = 0;
	uint32_t note_start_ticks = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();

		if (now - note_start_ticks >= (uint32_t)melody[note_index].duration_ms * TICKS_PER_MS) {
			// Advance to the next note and restart at the beginning after the final entry.
			note_index++;
			if (note_index == sizeof(melody) / sizeof(melody[0])) note_index = 0;
			play_note(melody[note_index].frequency_hz);
			note_start_ticks = now;
		}
	}
}
