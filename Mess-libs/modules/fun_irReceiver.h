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

#include "fun_utilities.h"

#define IR_RECEIVER_TIMEOUT_US 300000	// 300ms

#define IR_RECEIVER_DEBUG_LOG

//! ####################################
//! RECEIVE FUNCTIONS USING GPIO
//! ####################################

#ifdef IR_RECEIVER_DEBUG_LOG
	u16 DEBUG_BUFFER[200] = {0};
	u16 debug_buffer_idx = 0;
	const u16 debug_buffer_len = 200;
#endif

#define BYTE_BITS_LEN 8
#define IR_NEC_LOGICAL_1_US 1600
#define IR_NEC_LOGICAL_0_US 560
#define IR_NEC_START_SIGNAL_THRESHOLD_US 2200

typedef struct {
	u8 pin;
	u16 BIT_BUFFER[BYTE_BITS_LEN];
	u16 bit_idx;
	u8 prev_state, current_state;
	u32 last_edge_us, last_activity_us;

	u8 *receive_buf;
	u16 receive_max_len;
	u16 byte_idx;

	u16 logical_1_us;				// LOGICAL_1 in microseconds
	u16 logical_0_us;				// LOGICAL_0 in microseconds
	u16 start_signal_threshold_us;	// START_SIGNAL_THRESHOLD in microseconds
} IR_Receiver_t;

// Implement this interface in the application to receive decoded IR data.
void IR_ON_RECEIVE_DATA(u8 *data, u16 len);

//* INIT FUNCTION
void fun_irReceiver_init(IR_Receiver_t* model) {
	printf("IRReceiver init\n");
	funPinMode(model->pin, GPIO_CFGLR_IN_PUPD);
	funDigitalWrite(model->pin, 1);

	if (model->logical_1_us < 250 || model->logical_0_us < 250
		|| model->start_signal_threshold_us < 500
	) {
		model->logical_1_us = IR_NEC_LOGICAL_1_US;
		model->logical_0_us = IR_NEC_LOGICAL_0_US;
		model->start_signal_threshold_us = IR_NEC_START_SIGNAL_THRESHOLD_US;
	}

	//! restart states
	model->bit_idx = 0;
	model->prev_state = 0;
	model->current_state = 0;

}

void _ir_processBuffer(IR_Receiver_t *model) {
	//! make callback
	if (model->byte_idx > 0) {
		IR_ON_RECEIVE_DATA(model->receive_buf, model->byte_idx);
	}
	model->prev_state = model->current_state;

	//! Reset values
	memset(model->BIT_BUFFER, 0, sizeof(model->BIT_BUFFER));
	memset(model->receive_buf, 0, model->receive_max_len);
	model->bit_idx = 0;
	model->byte_idx = 0;

	//# Debug log
	#ifdef IR_RECEIVER_DEBUG_LOG
		if (debug_buffer_idx > 0) {
			printf("\nDEBUG BUFFER\n");
			u8 debug_byte = 0;
			for (int i = 0; i < debug_buffer_idx; i++) {
				u8 bit = ABS(model->logical_1_us - DEBUG_BUFFER[i]) <
						ABS(model->logical_0_us - DEBUG_BUFFER[i]);
				debug_byte = (debug_byte << 1) | bit;
				printf("[%3d] %d \t%d\n", i, DEBUG_BUFFER[i], bit);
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

void fun_irReceiver_task(IR_Receiver_t* model) {
	if (model->pin == -1) return;
	u8 new_state = funDigitalRead(model->pin);
	u32 moment = micros();

	// Decode NEC data on falling edges, measuring the preceding high interval.
	if (new_state != model->prev_state) {
		u16 elapsed = moment - model->last_edge_us;

		u8 valid_signal = (elapsed < model->start_signal_threshold_us) && !new_state;

		if (valid_signal) {
			//! prevent overflow
			if (model->byte_idx >= model->receive_max_len) {
				printf("max byte reached: %d\n", model->byte_idx);
				//! STEP 3: Process Buffer when it's full
				_ir_processBuffer(model);
				return;
			}

			//! STEP 2: collect data
			model->BIT_BUFFER[model->bit_idx] = elapsed;

			//# Debug log
			#ifdef IR_RECEIVER_DEBUG_LOG
				// Save the pulse duration while leaving room at the end of the buffer.
				if (debug_buffer_idx + 1 < debug_buffer_len)
					DEBUG_BUFFER[debug_buffer_idx++] = elapsed;
			#endif

			int bit = ABS(model->logical_1_us - elapsed) < ABS(model->logical_0_us - elapsed);
			u8 bit_pos = 7 - (model->bit_idx % 8);
			// Set bit in current byte (MSB first)
			if (bit) model->receive_buf[model->byte_idx] |= 1 << bit_pos;

            // Increment and handle byte completion
            if (++model->bit_idx >= 8) {
                model->byte_idx++;        // next byte
                model->bit_idx = 0;   // reset bit counter
            }
		}

		model->last_edge_us = model->last_activity_us = moment;
	}

	//! STEP 4: Timeout handler
	if ((micros() - model->last_activity_us) > IR_RECEIVER_TIMEOUT_US) {
		model->last_activity_us = micros();
		//! process the buffer
		_ir_processBuffer(model);
	}

	model->prev_state = model->current_state = new_state;
}
