// MIT License
// 2025 UniTheCat
// Note: This code was originally handwritten, some modifications were AI assisted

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

#include "fun_utilities.h"

#define IR_RECEIVER_TIMEOUT_TICKS ((uint64_t)15000u * FUNCONF_SYSTEM_CORE_CLOCK / 1000000u)	// 15ms

// #define IR_RECEIVER_DEBUG_LOG

//! ####################################
//! RECEIVE FUNCTIONS USING GPIO
//! ####################################

#ifdef IR_RECEIVER_DEBUG_LOG
	u32 DEBUG_BUFFER[200] = {0};
	u16 debug_buffer_idx = 0;
	const u16 debug_buffer_len = 200;
#endif

#define IR_NEC_LOGICAL_1_TICKS ((uint64_t)1600u * FUNCONF_SYSTEM_CORE_CLOCK / 1000000u)
#define IR_NEC_LOGICAL_0_TICKS ((uint64_t)560u * FUNCONF_SYSTEM_CORE_CLOCK / 1000000u)
#define IR_NEC_START_SIGNAL_THRESHOLD_TICKS ((uint64_t)2200u * FUNCONF_SYSTEM_CORE_CLOCK / 1000000u)

// Applications may define these macros before including this file to provide
// custom hardware access. Defaults use ch32fun's GPIO read and core tick counter.
#ifndef FUN_DIGITAL_READ
	#define FUN_DIGITAL_READ(pin) funDigitalRead(pin)
#endif

// Must return ticks in the same core-clock units used by the timing values.
#ifndef GET_TICKS
	#define GET_TICKS() funSysTick32()
#endif

// Implement this interface in the application to receive decoded IR data.
void IR_ON_RECEIVE_DATA(u8 *data, u16 len);


typedef struct {
	u8 pin;
	u16 bit_idx;
	u8 prev_state, current_state;
	u32 last_edge_ticks, last_activity_ticks;

	u8 *receive_buf;
	u16 receive_max_len;
	u16 byte_idx;

	u32 logical_1_ticks;
	u32 logical_0_ticks;
	u32 start_signal_threshold_ticks;
} IR_Receiver_t;

void fun_irReceiver_gpio_init(IR_Receiver_t* model) {
	printf("IRReceiver init\n");
	funPinMode(model->pin, GPIO_CFGLR_IN_PUPD);
	funDigitalWrite(model->pin, 1);

	//! restart states
	model->bit_idx = 0;
	model->byte_idx = 0;
	model->prev_state = 0;
	model->current_state = 0;
	model->last_edge_ticks = model->last_activity_ticks = GET_TICKS();
	memset(model->receive_buf, 0, model->receive_max_len);
}

void _ir_processBuffer(IR_Receiver_t *model) {
	//! make callback
	if (model->byte_idx > 0) {
		IR_ON_RECEIVE_DATA(model->receive_buf, model->byte_idx);
	}
	model->prev_state = model->current_state;

	//! Reset values
	memset(model->receive_buf, 0, model->receive_max_len);
	model->bit_idx = 0;
	model->byte_idx = 0;

	//# Debug log
	#ifdef IR_RECEIVER_DEBUG_LOG
		if (debug_buffer_idx > 0) {
			printf("\nDEBUG BUFFER\n");
			u8 debug_byte = 0;

			for (int i = 0; i < debug_buffer_idx; i++) {
				u32 delta_1 = (model->logical_1_ticks > DEBUG_BUFFER[i])
								? model->logical_1_ticks - DEBUG_BUFFER[i]
								: DEBUG_BUFFER[i] - model->logical_1_ticks;
				u32 delta_0 = (model->logical_0_ticks > DEBUG_BUFFER[i])
								? model->logical_0_ticks - DEBUG_BUFFER[i]
								: DEBUG_BUFFER[i] - model->logical_0_ticks;
				u8 bit = delta_1 < delta_0;
				debug_byte = (debug_byte << 1) | bit;
				printf("[%3d] %lu ticks \t%d\n", i, (unsigned long)DEBUG_BUFFER[i], bit);

				if (i % 8 == 7) {
					printf("0x%02X\n", debug_byte);
					debug_byte = 0;
				}
			}
			if (debug_buffer_idx % 8 != 0)
				printf("0x%02X (partial)\n", debug_byte << (8 - debug_buffer_idx % 8));
			// Clear captured timings before collecting the next frame.
			memset(DEBUG_BUFFER, 0, sizeof(DEBUG_BUFFER));
			debug_buffer_idx = 0;
		}
	#endif
}

void fun_irReceiver_gpio_task(IR_Receiver_t* model) {
	if (model->pin == -1) return;
	u8 new_state = FUN_DIGITAL_READ(model->pin);
	u32 now_ticks = GET_TICKS();

	// Detect both edges to track pulse timing; decode data on falling edges below.
	if (new_state != model->prev_state) {
		u32 elapsed = now_ticks - model->last_edge_ticks;

		// Ignore long start-signal intervals; the edge timestamp is still updated below.
		if (elapsed < model->start_signal_threshold_ticks && !new_state) {
			//! prevent overflow
			if (model->byte_idx >= model->receive_max_len) {
				printf("max byte reached: %d\n", model->byte_idx);
				//! Process Buffer when it's full
				_ir_processBuffer(model);
				return;
			}

			//# Debug log
			#ifdef IR_RECEIVER_DEBUG_LOG
				// Save the pulse duration while leaving room at the end of the buffer.
				if (debug_buffer_idx + 1 < debug_buffer_len)
					DEBUG_BUFFER[debug_buffer_idx++] = elapsed;
			#endif

			//! collect data
			u32 delta_1 = (model->logical_1_ticks > elapsed) ? model->logical_1_ticks - elapsed
															: elapsed - model->logical_1_ticks;
			u32 delta_0 = (model->logical_0_ticks > elapsed) ? model->logical_0_ticks - elapsed
															: elapsed - model->logical_0_ticks;
			int bit = delta_1 < delta_0;
			u8 bit_pos = 7 - (model->bit_idx % 8);
			// Set bit in current byte (MSB first)
			if (bit) model->receive_buf[model->byte_idx] |= 1 << bit_pos;

            // Increment and handle byte completion
            if (++model->bit_idx >= 8) {
                model->byte_idx++;        // next byte
                model->bit_idx = 0;   // reset bit counter
            }
		}

		model->last_edge_ticks = now_ticks;
		model->last_activity_ticks = now_ticks;
	}

	//! Timeout handler
	if ((now_ticks - model->last_activity_ticks) > IR_RECEIVER_TIMEOUT_TICKS) {
		model->last_activity_ticks = now_ticks;
		//! process the buffer
		_ir_processBuffer(model);
	}

	model->prev_state = new_state;
	model->current_state = new_state;
}
