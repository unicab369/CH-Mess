// 12-24-2026 unithecat
// Note: This code was generated

#ifndef FUN_BUZZER_H
#define FUN_BUZZER_H

// TIM1 generates the PWM tone on the buzzer output pin.
// TIM2 times pitch changes and beep pauses, then advances playback by interrupt.
#include "ch32fun.h"

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

// PWM buzzer output uses TIM1 channel 4, mapped to PD3 with partial remap 1.
#define FUN_BUZZER_PWM_PIN PD3

// More cycles make the sweep smoother and longer; fewer make it shorter/coarser.
#define FUN_BUZZER_SWEEP_CYCLES 70u
// Larger starts lower the sweep's starting pitch; smaller starts raise it.
#define FUN_BUZZER_SWEEP_START_US 500u
// Larger ends lower the sweep's ending pitch; smaller ends raise it.
#define FUN_BUZZER_SWEEP_END_US 2300u
// Larger values make each glide slower; smaller values make it faster.
#define FUN_BUZZER_SWEEP_STEP_US 2000u
// Larger values leave more silence between beep pairs; smaller values repeat sooner.
#define FUN_BUZZER_PAIR_PERIOD_US 3000000u
// Larger values lengthen the silence between the two sweeps in a pair.
#define FUN_BUZZER_PAIR_GAP_US 250000u
// Limits each TIM2 wait chunk; changing it affects timing granularity, not pitch.
#define FUN_BUZZER_MAX_TIMER_INTERVAL_US 60000u
// Higher rate raises pitch for fixed periods; keep matched to the TIM1 clock.
#define FUN_BUZZER_PWM_TIMER_HZ 1000000u
// Higher duty generally sounds louder; lower duty sounds quieter.
#define FUN_BUZZER_PWM_DUTY_PERCENT 10u
// Higher rate shortens sweep and pause timing unless calculations change too.
#define FUN_BUZZER_TIM2_TICK_HZ 1000000u

static volatile uint8_t fun_buzzer_running;
static volatile uint8_t fun_buzzer_in_pause;
// 0 means the next sweep is the first of a pair; 1 means it is the second.
static volatile uint8_t fun_buzzer_beeps_in_pair;
static volatile uint16_t sweep_idx;
static volatile uint32_t pause_us;
static volatile uint16_t pause_chunk_us;
static uint32_t fun_buzzer_sweep_duration_us;
static uint32_t fun_buzzer_pair_pause_us;

static uint16_t fun_buzzer_sweep_half_period_us(uint16_t index) {
	return FUN_BUZZER_SWEEP_START_US +
		((FUN_BUZZER_SWEEP_END_US - FUN_BUZZER_SWEEP_START_US) * index * index) /
		(FUN_BUZZER_SWEEP_CYCLES * FUN_BUZZER_SWEEP_CYCLES);
}

void buzzer_start(void) {
	if (fun_buzzer_running) return;

	fun_buzzer_running = 1;
	fun_buzzer_in_pause = 0;
	fun_buzzer_beeps_in_pair = 0;
	sweep_idx = 0;
	uint16_t half_period_us = fun_buzzer_sweep_half_period_us(0);
	uint16_t period_us = 2u * half_period_us;
	TIM1->ATRLR = period_us;  // Set the timer period, which determines the PWM pitch.
	TIM1->CH4CVR = (period_us * FUN_BUZZER_PWM_DUTY_PERCENT) / 100u; // Set duty cycle.
	TIM1->SWEVGR = TIM_UG; // Load the new period and duty values immediately.

	TIM2->ATRLR = FUN_BUZZER_SWEEP_STEP_US - 1u; // Schedule the first pitch update.
	TIM2->CNT = 0; // Start that interval from zero.
	TIM2->INTFR = ~TIM_UIF; // Clear a stale update flag before playback starts.
	TIM1->CCER |= TIM_CC4E; // Enable channel 4 PWM output on the buzzer pin.
	TIM2->CTLR1 |= TIM_CEN; // Start TIM2; its updates advance the sweep.
}

void buzzer_stop(void) {
	// Stop both the pitch-update timer and the PWM output immediately.
	fun_buzzer_running = 0;
	TIM2->CTLR1 &= ~TIM_CEN; // Stop TIM2 so no more sweep interrupts occur.
	TIM2->INTFR = ~TIM_UIF; // Clear a pending update flag before the next start.
	TIM1->CCER &= ~TIM_CC4E; // Disable channel 4 output to silence the buzzer.
	fun_buzzer_in_pause = 0;
	fun_buzzer_beeps_in_pair = 0;
}

void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	TIM2->INTFR = ~TIM_UIF;

	if (!fun_buzzer_running) {
		TIM2->CTLR1 &= ~TIM_CEN;
		TIM1->CCER &= ~TIM_CC4E;
		return;
	}

	if (fun_buzzer_in_pause) {
		// Finish the silent gap in chunks, then begin the next sweep.
		pause_us -= pause_chunk_us;
		if (pause_us > 0) {
			// TIM2 is 16-bit, so split long pauses into smaller intervals.
			pause_chunk_us = MIN(pause_us, FUN_BUZZER_MAX_TIMER_INTERVAL_US);
			TIM2->ATRLR = pause_chunk_us;
			TIM2->CNT = 0;
			return;
		}

		fun_buzzer_in_pause = 0;
		pause_us = 0;
		sweep_idx = 0;
		uint16_t half_period_us = fun_buzzer_sweep_half_period_us(0);
		uint16_t period_us = 2u * half_period_us;
		TIM1->ATRLR = period_us; // Set the timer period for the first sweep pitch.
		TIM1->CH4CVR = (period_us * FUN_BUZZER_PWM_DUTY_PERCENT) / 100u;
		TIM1->SWEVGR = TIM_UG;
		TIM1->CCER |= TIM_CC4E;
		TIM2->ATRLR = FUN_BUZZER_SWEEP_STEP_US;
		TIM2->CNT = 0;
		return;
	}

	if (sweep_idx + 1u >= FUN_BUZZER_SWEEP_CYCLES) {
		TIM1->CCER &= ~TIM_CC4E;
		fun_buzzer_in_pause = 1;

		if (fun_buzzer_beeps_in_pair == 0) {
			// First sweep ended: wait briefly before the second one.
			fun_buzzer_beeps_in_pair = 1;
			pause_us = FUN_BUZZER_PAIR_GAP_US;
		} else {
			// Second sweep ended: pause until the next pair boundary.
			fun_buzzer_beeps_in_pair = 0;
			pause_us = fun_buzzer_pair_pause_us;
		}

		// Start this silent gap in a chunk that fits TIM2's 16-bit counter.
		pause_chunk_us = MIN(pause_us, FUN_BUZZER_MAX_TIMER_INTERVAL_US);
		TIM2->ATRLR = pause_chunk_us;
		TIM2->CNT = 0;
		return;
	}

	sweep_idx++;
	uint16_t half_period_us = fun_buzzer_sweep_half_period_us(sweep_idx);
	uint16_t period_us = 2u * half_period_us;
	TIM1->ATRLR = period_us; // Set the timer period for this pitch step.
	TIM1->CH4CVR = (period_us * FUN_BUZZER_PWM_DUTY_PERCENT) / 100u;
	TIM1->SWEVGR = TIM_UG;
	TIM2->ATRLR = FUN_BUZZER_SWEEP_STEP_US;
	TIM2->CNT = 0;
}

void fun_buzzer_pwm_init(void) {
	fun_buzzer_sweep_duration_us = FUN_BUZZER_SWEEP_CYCLES * FUN_BUZZER_SWEEP_STEP_US;
	fun_buzzer_pair_pause_us = FUN_BUZZER_PAIR_PERIOD_US - (2u * fun_buzzer_sweep_duration_us) -
								FUN_BUZZER_PAIR_GAP_US;

	RCC->APB2PCENR |= RCC_APB2Periph_TIM1 | RCC_APB2Periph_AFIO; // Enable TIM1 and AFIO.
	RCC->APB2PRSTR |= RCC_APB2Periph_TIM1; // Reset TIM1 before configuring it.
	RCC->APB2PRSTR &= ~RCC_APB2Periph_TIM1; // Release TIM1 from reset.
	// With TIM1 partial remap 1, PD3 carries TIM1_CH4.
	AFIO->PCFR1 = (AFIO->PCFR1 & ~AFIO_PCFR1_TIM1_REMAP) |
					AFIO_PCFR1_TIM1_REMAP_PARTIALREMAP1;
	funPinMode(FUN_BUZZER_PWM_PIN, GPIO_CFGLR_OUT_10Mhz_AF_PP);

	// Run TIM1 at approximately 1 MHz; changing its period changes the pitch.
	TIM1->PSC = FUNCONF_SYSTEM_CORE_CLOCK / FUN_BUZZER_PWM_TIMER_HZ;
	TIM1->ATRLR = 2u * FUN_BUZZER_SWEEP_START_US;
	TIM1->CHCTLR2 = TIM_OC4M_2 | TIM_OC4M_1; // Configure channel 4 for PWM mode 1.
	TIM1->CH4CVR = FUN_BUZZER_SWEEP_START_US; // Initial compare value, approximately 50% duty.
	TIM1->BDTR |= TIM_MOE; // Allow TIM1 to drive its output pin.
	TIM1->SWEVGR = TIM_UG; // Load the timer settings.
	TIM1->CTLR1 |= TIM_CEN; // Start the PWM counter.
	TIM1->CCER &= ~TIM_CC4E; // Keep the buzzer muted until buzzer_start().

	// Configure TIM2 as the 1 MHz pitch and pause interval timer.
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2; // Enable TIM2's peripheral clock.
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2; // Reset TIM2.
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2; // Release TIM2 from reset.
	TIM2->PSC = FUNCONF_SYSTEM_CORE_CLOCK / FUN_BUZZER_TIM2_TICK_HZ;
	TIM2->ATRLR = 0xFFFFu;
	TIM2->SWEVGR = TIM_UG;
	TIM2->CNT = 0;
	TIM2->DMAINTENR |= TIM_UIE; // Interrupt on each scheduled timer update.
	NVIC_EnableIRQ(TIM2_IRQn);
}

#endif // FUN_BUZZER_H
