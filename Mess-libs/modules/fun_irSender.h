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

// #define IR_SENDER_DEBUGLOG 0

#define IR_DATA_BITs_LEN 8
#define NEC_LOGICAL_1_US 1600 		// Space duration after a data mark for bit 1.
#define NEC_LOGICAL_0_US 560 		// Space duration after a data mark for bit 0.
#define NEC_LEADER_MARK_US 9000 	// Carrier burst at the start of a NEC frame.
#define NEC_LEADER_SPACE_US 4500 	// Quiet space immediately after the leader mark.

typedef enum {
	IR_LEADER_START,
	IR_LEADER_BURST,
	IR_LEADER_SPACE,
	IR_DATA_PULSE,
	IR_IDLE
} ir_state_t;

typedef struct {
	ir_state_t state;		// current state
	int logic_output;			// logic output for custom protocol
	u32 time_ref;
	u16 remaining_data_bits;	// number of bits (of a word) to send
	u16 logical_spacing;		// spacing that represents logic output

	u8 *BUFFER;					// words buffer
	s16 BUFFER_LEN;				// words buffer length
	s16 buffer_idx;				// current buffer index

	u16 LOGICAL_1_US;			// Logical_1 spacing in microseconds
	u16 LOGICAL_0_US;			// Logical_0 spacing in microseconds
	u16 START_HI_US;			// Start_HI spacing in microseconds
	u16 START_LO_US;			// Start_LO spacing in microseconds
} IR_Sender_t;

// Enable/disable PWM carrier

//! ####################################
//! SETUP FUNCTION
//! ####################################

void fun_irSender_init(int pin) {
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

#ifdef IR_SENDER_USE_TIMER
#include "fun_utilities.h"
#define IR_SENDER_TIMER_TICK_HZ 1000000u

typedef struct {
	u16 leader_mark_us;       // Carrier burst at the start of the frame.
	u16 leader_space_us;      // Quiet interval after the leader burst.
	u16 carrier_mark_us;      // Carrier burst before each data bit.
	u16 logical_1_space_us;   // Quiet interval representing a data bit 1.
	u16 logical_0_space_us;   // Quiet interval representing a data bit 0.
} ir_config_t;

typedef enum {
	IR_TIMER_IDLE,         // No frame is being sent.
	IR_TIMER_LEADER_MARK,  // Initial leader carrier burst.
	IR_TIMER_LEADER_SPACE, // Quiet interval after the leader burst.
	IR_TIMER_DATA_MARK,    // Carrier burst before a data bit.
	IR_TIMER_DATA_SPACE,   // Bit-dependent quiet interval.
	IR_TIMER_FINAL_MARK,   // Final carrier burst after the last bit.
} ir_timer_state_t;

// These values are shared with the TIM2 interrupt handler, so mark them volatile.
static ir_config_t timer_config;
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
			fun_irSender_timer_schedule(timer_config.leader_space_us, IR_TIMER_LEADER_SPACE);
			break;

		case IR_TIMER_LEADER_SPACE:
			// NEC sends each byte most-significant bit first; start its first mark.
			TIM1->CCER |= TIM_CC1NE;
			fun_irSender_timer_schedule(timer_config.carrier_mark_us, IR_TIMER_DATA_MARK);
			break;

		case IR_TIMER_DATA_MARK: {
			// Turn off the carrier while the current bit's space is timed.
			TIM1->CCER &= ~TIM_CC1NE;
			// Select the current byte and its MSB-first bit from the payload.
			u8 byte = timer_data[timer_bit_idx >> 3];
			u8 bit = (byte >> (7u - (timer_bit_idx & 7u))) & 1u;
			// A longer quiet interval represents bit 1; a shorter one represents 0.
			u16 space_us = bit ? timer_config.logical_1_space_us
								: timer_config.logical_0_space_us;
			fun_irSender_timer_schedule(space_us, IR_TIMER_DATA_SPACE);
			break;
		}

		case IR_TIMER_DATA_SPACE: {
			timer_bit_idx++;
			// Choose the next data mark, or the final mark after the last bit.
			ir_timer_state_t next_state = (timer_bit_idx < timer_total_bits)
											? IR_TIMER_DATA_MARK : IR_TIMER_FINAL_MARK;
			TIM1->CCER |= TIM_CC1NE;
			fun_irSender_timer_schedule(timer_config.carrier_mark_us, next_state);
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
static inline void fun_irSender_timer_setup(const ir_config_t *config) {
	if (!config || !config->leader_mark_us || !config->leader_space_us ||
		!config->carrier_mark_us || !config->logical_1_space_us ||
		!config->logical_0_space_us
	) return;

	timer_config = *config;
	util_benchmark_clear(&timer_benchmark);
	// Enable and reset TIM2 before configuring its clock and interrupt.
	RCC->APB1PCENR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR |= RCC_APB1Periph_TIM2;
	RCC->APB1PRSTR &= ~RCC_APB1Periph_TIM2;
	// Divide the peripheral clock to one tick per microsecond.
	TIM2->PSC = (FUNCONF_SYSTEM_CORE_CLOCK / IR_SENDER_TIMER_TICK_HZ) - 1u;
	TIM2->ATRLR = timer_config.carrier_mark_us - 1u;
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
	if (!data || !length ||
		length > UINT16_MAX / 8u ||
		timer_state != IR_TIMER_IDLE
	) return;

	timer_data = data;
	timer_total_bits = length * 8u;
	timer_bit_idx = 0;
	// Begin the leader mark by enabling TIM1's carrier output.
	TIM1->CCER |= TIM_CC1NE;
	fun_irSender_timer_schedule(timer_config.leader_mark_us,
		IR_TIMER_LEADER_MARK);
	// Start TIM2 after its first interval and state are ready.
	TIM2->CTLR1 |= TIM_CEN;
}

#endif

//! ####################################
//! ASYNC TRANSMIT FUNCTIONS
//! ####################################

void fun_irSender_blockingStart(IR_Sender_t *model, u8 *data, u16 len) {
	//! start the pulses
	model->state = IR_LEADER_START;
	model->time_ref = micros();
	model->buffer_idx = 0;
	model->BUFFER = data;
	model->BUFFER_LEN = len;
}

//* NEC TRANSMIT ASYNC.
//! NOTE: Only works with PWM
void fun_irSender_blockingTask(IR_Sender_t *model) {
	if (model->state == IR_IDLE) return;
	u32 elapsed = micros() - model->time_ref;

	switch (model->state) {
		case IR_DATA_PULSE:
			//! STEP 4: send the bit
			if (model->buffer_idx < model->BUFFER_LEN &&
				model->remaining_data_bits > 0
			) {
				u8 value = model->BUFFER[model->buffer_idx];
				// printf("%02X ", value);

				u8 bit = (value >> (model->remaining_data_bits-1)) & 1;
				// printf("Sending Value: 0x%04X, remaining: %d\n", value, model->remaining_data_bits);
				model->remaining_data_bits--;
				model->logical_spacing = bit ? model->LOGICAL_1_US : model->LOGICAL_0_US;

				//! NEC protocol uses the PWM's OFF state spacing for LOGICAL value
				if (model->LOGICAL_1_US == NEC_LOGICAL_1_US) {
					TIM1->CCER |= TIM_CC1NE; // Enable the IR carrier.
					Delay_Us(model->LOGICAL_0_US);
					TIM1->CCER &= ~TIM_CC1NE; // Disable the IR carrier.
				}
				//! Custom protocol uses any of the PWM states for LOGICAL value
				else {
					if (model->logic_output == 0) {
						TIM1->CCER |= TIM_CC1NE; // Enable the IR carrier.
					} else {
						TIM1->CCER &= ~TIM_CC1NE; // Disable the IR carrier.
					}
					model->logic_output = !model->logic_output;
				}

				//! ORDER DOES MATTER. requires new micros() bc carrier pulse is blocking
				model->time_ref = micros();
				// Bypass for STEP 4 - use for debugging only
				Delay_Us(model->logical_spacing);

				if (model->remaining_data_bits == 0) {
					model->remaining_data_bits = IR_DATA_BITs_LEN; // reload remaining data bits
					model->buffer_idx++;
				}
			}
			else {
				//! STEP 5: DONE - terminating signal
				TIM1->CCER |= TIM_CC1NE; // Enable the IR carrier.
				Delay_Us(model->LOGICAL_0_US);
				TIM1->CCER &= ~TIM_CC1NE; // Disable the IR carrier.
				model->state = IR_IDLE;
			}
			break;

		case IR_LEADER_START:
			//! STEP 1: Begin the leader bust
			TIM1->CCER |= TIM_CC1NE; // Enable the IR carrier.
			model->state = IR_LEADER_BURST;
			model->time_ref = micros();
			break;

		case IR_LEADER_BURST:
			//! STEP 2: Run the leader bust - 9000us (for NEC)
			if (elapsed > model->START_HI_US) {
				TIM1->CCER &= ~TIM_CC1NE; // Disable the IR carrier.
				model->state = IR_LEADER_SPACE;
				model->time_ref = micros();
			}
			break;

		case IR_LEADER_SPACE:
			//! STEP 3: wait for start_pulse space - 4500us (for NEC)
			if (elapsed > model->START_LO_US) {
				model->state = IR_DATA_PULSE;
				model->time_ref = micros();

				model->remaining_data_bits = IR_DATA_BITs_LEN;	// reload remaining data bits
				model->logical_spacing = 0;
				model->buffer_idx = 0;
				model->logic_output = 0;
			}
			break;
	}
}
