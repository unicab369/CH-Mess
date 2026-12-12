// MIT License
// Copyright (c) 2025 UniTheCat

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.


#include "ch32fun.h"

#define NEC_LOGICAL_1_US 1600 		// Space duration after a data mark for bit 1.
#define NEC_LOGICAL_0_US 560 		// Space duration after a data mark for bit 0.
#define NEC_LEADER_MARK_US 9000 	// Carrier burst at the start of a NEC frame.
#define NEC_LEADER_SPACE_US 4500 	// Quiet space immediately after the leader mark.

// Timing values shared by the blocking and timer-driven sender backends.
typedef struct {
	u16 leader_mark_us;       // Carrier burst at the start of the frame.
	u16 leader_space_us;      // Quiet interval after the leader burst.
	u16 carrier_mark_us;      // Carrier burst before each data bit.
	u16 logical_1_space_us;   // Quiet interval representing a data bit 1.
	u16 logical_0_space_us;   // Quiet interval representing a data bit 0.
} ir_config_t;

// One configured timing set is shared by whichever sender backend is used.
static ir_config_t sender_config;

//! ####################################
//! SETUP FUNCTION
//! ####################################

void fun_irSender_init(int pin, const ir_config_t *config) {
	if (!config || !config->leader_mark_us || !config->leader_space_us ||
		!config->carrier_mark_us || !config->logical_1_space_us ||
		!config->logical_0_space_us
	) return;
	sender_config = *config;

	funPinMode(pin, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP_AF);

	// Enable TIM1
	RCC->APB2PCENR |= RCC_APB2Periph_TIM1;
	// Reset TIM1 to init all regs
	RCC->APB2PRSTR |= RCC_APB2Periph_TIM1;
	RCC->APB2PRSTR &= ~RCC_APB2Periph_TIM1;

	// PWM settings
	TIM1->PSC = 0x0000;			// Prescaler
	TIM1->ATRLR = 1263;			// PWM period: 48Mhz/38kHz = 1263
	TIM1->CH1CVR = 632;			// PWM duty cycle: 50% = 1263/2
	TIM1->SWEVGR |= TIM_UG;		// Reload immediately

	// CH1 Mode is output, PWM1 (CC1S = 00, OC1M = 110)
	TIM1->CHCTLR1 |= TIM_OC1M_2 | TIM_OC1M_1;
	TIM1->BDTR |= TIM_MOE;		// Enable TIM1 outputs
	TIM1->CTLR1 |= TIM_CEN;		// Enable TIM1
	// Set complementary channel polarity for the IR output.
	TIM1->CCER |= TIM_CC1NP;
	// Keep the carrier off until a mark is explicitly requested.
	TIM1->CCER &= ~TIM_CC1NE;
}

#include "fun_utilities.h"
#define IR_SENDER_TIMER_TICK_HZ 1000000u

typedef enum {
	IR_TIMER_IDLE,         // No frame is being sent.
	IR_TIMER_LEADER_MARK,  // Initial leader carrier burst.
	IR_TIMER_LEADER_SPACE, // Quiet interval after the leader burst.
	IR_TIMER_DATA_MARK,    // Carrier burst before a data bit.
	IR_TIMER_DATA_SPACE,   // Bit-dependent quiet interval.
	IR_TIMER_FINAL_MARK,   // Final carrier burst after the last bit.
} ir_timer_state_t;

// These values are shared with the TIM2 interrupt handler, so mark them volatile.
static volatile ir_timer_state_t timer_state = IR_TIMER_IDLE;
static const u8 * volatile timer_data;
static volatile u16 timer_total_bits;
static volatile u16 timer_bit_idx;
static volatile benchmark_t timer_benchmark;

// Set the next frame state and load its interval into TIM2 (one tick per microsecond).
static inline void fun_irSender_timer_schedule(
	u16 duration_us, ir_timer_state_t next_state
) {
	timer_state = next_state;
	TIM2->ATRLR = duration_us; // No -1: interval is one 1 us timer tick longer.
	TIM2->CNT = 0;
}

// TIM2 advances the frame at the end of each scheduled mark or space.
void TIM2_IRQHandler(void) __attribute__((interrupt));
void TIM2_IRQHandler(void) {
	if (!(TIM2->INTFR & TIM_UIF)) return;
	util_benchmark_begin(&timer_benchmark);
	// Clear the update flag before scheduling the following frame interval.
	TIM2->INTFR = (uint16_t)~TIM_UIF;

	switch (timer_state) {
		case IR_TIMER_LEADER_MARK:
			// Turn off the carrier for the leader space.
			TIM1->CCER &= ~TIM_CC1NE;
			fun_irSender_timer_schedule(sender_config.leader_space_us, IR_TIMER_LEADER_SPACE);
			break;

		case IR_TIMER_LEADER_SPACE:
			// NEC sends each byte most-significant bit first; start its first mark.
			TIM1->CCER |= TIM_CC1NE;
			fun_irSender_timer_schedule(sender_config.carrier_mark_us, IR_TIMER_DATA_MARK);
			break;

		case IR_TIMER_DATA_MARK: {
			// Turn off the carrier while the current bit's space is timed.
			TIM1->CCER &= ~TIM_CC1NE;
			// Select the current byte and its MSB-first bit from the payload.
			u8 byte = timer_data[timer_bit_idx >> 3];
			u8 bit = (byte >> (7u - (timer_bit_idx & 7u))) & 1u;
			// A longer quiet interval represents bit 1; a shorter one represents 0.
			u16 space_us = bit ? sender_config.logical_1_space_us
								: sender_config.logical_0_space_us;
			fun_irSender_timer_schedule(space_us, IR_TIMER_DATA_SPACE);
			break;
		}

		case IR_TIMER_DATA_SPACE: {
			timer_bit_idx++;
			// Choose the next data mark, or the final mark after the last bit.
			ir_timer_state_t next_state = (timer_bit_idx < timer_total_bits)
											? IR_TIMER_DATA_MARK : IR_TIMER_FINAL_MARK;
			TIM1->CCER |= TIM_CC1NE;
			fun_irSender_timer_schedule(sender_config.carrier_mark_us, next_state);
			break;
		}

		case IR_TIMER_FINAL_MARK:
			// End the frame by turning off the final carrier mark.
			TIM1->CCER &= ~TIM_CC1NE;
			TIM2->CTLR1 &= ~TIM_CEN;
			timer_state = IR_TIMER_IDLE;
			break;

		case IR_TIMER_IDLE:
		default:
			// Keep the output off if the state is idle or invalid.
			TIM1->CCER &= ~TIM_CC1NE;
			TIM2->CTLR1 &= ~TIM_CEN;
			timer_state = IR_TIMER_IDLE;
			break;
	}

	util_benchmark_update(&timer_benchmark);
}

// Configure TIM2 as a 1 us scheduler; TIM1 continues to generate the carrier.
static inline void fun_irSender_timer_setup(void) {
	if (!sender_config.leader_mark_us) return;
	util_benchmark_clear(&timer_benchmark);
	// Enable and reset TIM2 before configuring its clock and interrupt.
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2;
	// Divide the peripheral clock to one tick per microsecond.
	TIM2->PSC = (FUNCONF_SYSTEM_CORE_CLOCK / IR_SENDER_TIMER_TICK_HZ) - 1u;
	TIM2->ATRLR = sender_config.carrier_mark_us - 1u;
	// Interrupt on each update; the handler chooses the next NEC interval.
	TIM2->DMAINTENR = TIM_UIE;
	TIM2->SWEVGR = TIM_UG;
	TIM2->INTFR = (uint16_t)~TIM_UIF;
	TIM2->CTLR1 = 0;
	// Enable the IRQ now; the timer itself starts when a frame is sent.
	NVIC_EnableIRQ(TIM2_IRQn);
}

// Save the payload and start the leader mark without blocking the main loop.
static inline void fun_irSender_timer_send(const u8 *data, u16 length) {
	if (!sender_config.leader_mark_us || !data || !length ||
		length > UINT16_MAX / 8u ||
		timer_state != IR_TIMER_IDLE
	) return;

	timer_data = data;
	timer_total_bits = length * 8u;
	timer_bit_idx = 0;
	// Begin the leader mark by enabling TIM1's carrier output.
	TIM1->CCER |= TIM_CC1NE;
	fun_irSender_timer_schedule(sender_config.leader_mark_us,
		IR_TIMER_LEADER_MARK);
	// Start TIM2 after its first interval and state are ready.
	TIM2->CTLR1 |= TIM_CEN;
}
