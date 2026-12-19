// Debug-focused NEC receiver. Unlike fun_irReceiver_gpio_task(), this example stores
// raw pulse timings and prints them before decoding, using more RAM and CPU time.
// Use fun_irReceiver_gpio_task() for normal applications that only need received bytes.

#include "ch32fun.h"
#include <stdio.h>
#include <string.h>
#include "../../../../Mess-libs/modules/systick_irq.h"

#define IR_RECEIVER_PIN PD2

//# Debug Mode: 0 = disable
#define IR_RECEIVER_DEBUGLOG 0

// Nine words hold up to 18 bytes before printing can pause polling.
#define IR_NEC_BUFFER_LEN 9

// Timing thresholds are specified in microseconds and converted to SysTick ticks.
// NEC signal timing (mark = carrier on, space = carrier off):
// Leader: |--- 9000 us mark ---|--- 4500 us space ---|
// Bit 0:  | 560 us mark | 560 us space |
// Bit 1:  | 560 us mark |------ 1690 us space ------|
// NEC data spaces are about 560 us for 0 and 1690 us for 1; use 1000 us to distinguish them.
#define IR_LOGIC_1_THRESHOLD_TICKS (1000 * SYSTICK_ONE_MICROSECOND)

// NEC begins with a 9000 us mark and a 4500 us space; only check that one
// of the first two measured intervals is longer than 2000 us to detect it.
#define IR_START_THRESHOLD_TICKS (2000 * SYSTICK_ONE_MICROSECOND)
// 10ms timeout
#define IR_DECODE_TIMEOUT_TICKS (10000 * SYSTICK_ONE_MICROSECOND)
#define IR_PULSE_BUF_LEN (IR_NEC_BUFFER_LEN * 16u)

typedef enum {
	IR_RX_WAITING,
	IR_RX_START,
	IR_RX_RECEIVING,
} ir_receiver_state_t;

static ir_receiver_state_t ir_state = IR_RX_WAITING;
static const int ir_pin = IR_RECEIVER_PIN;
static u16 ir_buffer[IR_NEC_BUFFER_LEN];
static u32 ir_bits_processed;
static u32 ir_last_edge_ticks;

// Number of pulse durations, measured in SysTick ticks, stored in the buffer.
static int16_t ir_counter_idx;
static u32 ir_pulse_buf[IR_PULSE_BUF_LEN];
static u8 ir_prev_state, ir_current_state;

//! ####################################
//! RECEIVE FUNCTIONS USING GPIO
//! ####################################

void ir_receiver_flush(void) {
	// even elements are low signals (logical spacing)
	for (int i = 0; i < ir_counter_idx; i += 1) {
		int word_idx = ir_bits_processed >> 4;     		// >>4 is /16
		int bit_pos = 15 - (ir_bits_processed & 0x0F);  // &0x0F is %16
		ir_bits_processed++;
		// printf("puslse buf: %d\n", ir_pulse_buf[i]);

		//! collect the data - MSB first (reversed)
		int bit =  ir_pulse_buf[i] > IR_LOGIC_1_THRESHOLD_TICKS;
		if (bit) ir_buffer[word_idx] |= 1 << bit_pos;

		//! IMPORTANTE: printf statements introduce delays
		#if IR_RECEIVER_DEBUGLOG == 1
			const char *bitStr = bit ? "1" : ".";
			printf("%d \t %s \t 0x%04X D%d\n",
				ir_pulse_buf[i], bitStr, ir_buffer[word_idx], bit_pos);
			// separator
			if (bit_pos % 8 == 0) printf("\n");
		#endif
	}

	// Print the completed packet.
	printf("\nreceived NEC data\n");
	for (int i = 0; i < IR_NEC_BUFFER_LEN; i++) {
		printf("0x%04X  ", ir_buffer[i]);
	}
	printf("\n");

	//! clear data
	memset(ir_buffer, 0, IR_NEC_BUFFER_LEN * sizeof(ir_buffer[0]));
	ir_counter_idx = ir_bits_processed = 0;
}

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	Delay_Ms(100);
	funGpioInitAll();

	printf("IRReceiver GPIO init\n");
	funPinMode(ir_pin, GPIO_CFGLR_IN_PUPD);
	funDigitalWrite(ir_pin, 1);

	//! restart states
	ir_state = IR_RX_WAITING;
	ir_current_state = 0;
	ir_prev_state = 0;

	while(1) {
		// GPIO polling detects pin changes, measures pulse intervals, and decodes NEC bits.
		if (ir_pin == -1) continue;
		ir_current_state = funDigitalRead(ir_pin);

		//! STEP 1: clear and wait for first pulse
		if (ir_state == IR_RX_WAITING && !ir_current_state) {
			ir_state = IR_RX_START;
			ir_counter_idx = 0;	// clear pulses count
			ir_last_edge_ticks = funSysTick32();
		}

		//! STEP 2: detecting start signals
		else if (ir_state == IR_RX_START) {
			//# State changed
			if (ir_current_state != ir_prev_state) {
				ir_pulse_buf[ir_counter_idx] = funSysTick32() - ir_last_edge_ticks;
				ir_counter_idx++;
				ir_last_edge_ticks = funSysTick32();

				//! IMPORTANTE: printf statements introduce delays
				//! NEC leader: 9 ms mark, then 4.5 ms space; threshold check is 2000 us.
				if (ir_counter_idx == 2) {
					if (ir_pulse_buf[0] > IR_START_THRESHOLD_TICKS ||
						ir_pulse_buf[1] > IR_START_THRESHOLD_TICKS
					) {
						ir_state = IR_RX_RECEIVING;	// start handling data pulses
					} else {
						ir_state = IR_RX_WAITING;	// restart
					}

					//! clear data
					memset(ir_buffer, 0, IR_NEC_BUFFER_LEN * sizeof(ir_buffer[0]));
					ir_counter_idx = 0;
					ir_bits_processed = 0;
				}
			}
		}

		//! STEP 3: handling data pulses
		else if (ir_state == IR_RX_RECEIVING) {
			//# State changed
			if (ir_current_state != ir_prev_state) {
				if (!ir_current_state) {
					//! only record low signals (logical spacing)
					ir_pulse_buf[ir_counter_idx] = funSysTick32() - ir_last_edge_ticks;
					ir_counter_idx++;
				}
				ir_last_edge_ticks = funSysTick32();

				//! STEP 4: Flush a full buffer; keep receiving until the frame timeout.
				if (ir_counter_idx >= IR_PULSE_BUF_LEN)
					ir_receiver_flush();
			}

			//! STEP 5: handle outout - restart states
			else if (funSysTick32() - ir_last_edge_ticks > IR_DECODE_TIMEOUT_TICKS) {
				ir_receiver_flush();
				ir_state = IR_RX_WAITING;	// restart states
				ir_current_state = 0;
				ir_prev_state = 0;
			}
		}

		ir_prev_state = ir_current_state;
	}
}
