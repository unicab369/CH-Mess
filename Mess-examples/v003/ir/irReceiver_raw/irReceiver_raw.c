#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irReceiver.h"

#define IR_RECEIVER_PIN PD2
// NEC sender bit timings; use these while IR_USE_NEC_PROTOCOL is enabled.
#define IR_LOGICAL_1_US IR_NEC_LOGICAL_1_US
#define IR_LOGICAL_0_US IR_NEC_LOGICAL_0_US
// For the custom sender protocol, use its 550 us and 300 us bit timings instead.
// #define IR_LOGICAL_1_US 550u
// #define IR_LOGICAL_0_US 300u
#define IR_START_SIGNAL_THRESHOLD_US IR_NEC_START_SIGNAL_THRESHOLD_US

#define IR_RECEIVER_PULSES_LEN 400

#ifndef ABS
	#define ABS(x) ((x) < 0 ? -(x) : (x))
#endif

typedef struct {
	u32 max;
	u32 min;
} MinMax_Info32_t;

// Holds long timings separately so they do not clutter the data timing table.
typedef struct {
	u32 *buf;
	u16 buf_idx;
	u16 buf_len;
	u32 threshold_limit;
} Threshold_Buffer_t;

MinMax_Info32_t minMax = {0};
u16 receive_buf[IR_RECEIVER_PULSES_LEN];
u16 receive_buf_idx;

u32 thresholdValues[5];
Threshold_Buffer_t thresholdBuf = { .buf = thresholdValues };

//* PROCESS BUFFER FUNCTION
void _irReceiver_processBuffer2(void) {
	//! check for valid length
	if (receive_buf_idx > 0) {
		printf("\n\nState changes count: %d\n", receive_buf_idx);
		printf("MinMax Max: %lu, Min: %lu\n",
			(unsigned long)minMax.max, (unsigned long)minMax.min);
		// Reset the extrema before collecting the next capture.
		minMax.max = 0;
		minMax.min = 0xFFFFFFFF;
		// Print the long timings that were kept out of the main capture table.
		printf("\nThreshold: %lu, count: %u\n",
			(unsigned long)thresholdBuf.threshold_limit, thresholdBuf.buf_idx);
		for (u16 i = 0; i < thresholdBuf.buf_idx; i++) {
			printf("%lu ", (unsigned long)thresholdBuf.buf[i]);
		}
		printf("\n");
		// Clear the long-timing list for the next capture.
		memset(thresholdBuf.buf, 0, sizeof(u32) * thresholdBuf.buf_len);
		thresholdBuf.buf_idx = 0;

		//! print the header
		printf("\n%5s %3s | %7s | %3s | %7s | %7s | %7s \n",
				"", "idx", "Value", "Bit", "Delta_1", "Delta_0", "diff");

		u16 word = 0x0000;
		u8 data_bit_idx = 0;

		for (u16 i = 0; i < receive_buf_idx; i++) {
			s16 value = receive_buf[i];
			u16 delta_1 = ABS(IR_LOGICAL_1_US - value);
			u16 delta_0 = ABS(IR_LOGICAL_0_US - value);
			u16 delta_diff = ABS(delta_1 - delta_0);
			int bit = delta_1 < delta_0;

			// NEC data is encoded by the space after each mark; marks are ignored.
			const char *bitStr = (i & 1u) ? (bit ? "1" : ".") : "-";
			const char *maxStr = (value == minMax.max) ? "(max)" :
				(value == minMax.min) ? "(min)" : "";

			//! print out the values
			printf("%5s %3d | %7d | %3s | %7d | %7d | %7d \n",
				maxStr, i, value, bitStr, delta_1, delta_0, delta_diff);

			//! Assemble each word from 16 spaces, one space per NEC data bit.
			if (i & 1u) {
				u8 bit_pos = 15u - (data_bit_idx & 0x0Fu);
				if (bit) word |= 1u << bit_pos;
				data_bit_idx++;
				if ((data_bit_idx & 0x0Fu) == 0) {
					printf("0x%04X ", word);
					word = 0x0000;
				}
			}

			// separator
			if (i % 8 == 7) printf("\n");
		}

		printf("\r\n");
	}

	//! Reset values
	// Reset the extrema for the next capture.
	minMax.max = 0;
	minMax.min = 0xFFFFFFFF;
	memset(receive_buf, 0, sizeof(receive_buf));
	receive_buf_idx = 0;
	// Clear any saved long timings, including captures with no ordinary entries.
	memset(thresholdBuf.buf, 0, sizeof(u32) * thresholdBuf.buf_len);
	thresholdBuf.buf_idx = 0;
}

Cycle_Info_t cycle;

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	Delay_Ms(100);
	funGpioInitAll();

	printf("\r\nIR Receiver Test.\r\n");

	IR_Receiver_t receiver = {
		.pin = IR_RECEIVER_PIN,
		// .IR_MODE = 0				// NEC protocol
		.IR_MODE = 1				// NfS protocol
	};

	fun_irReceiver_init(&receiver);
	UTIL_cycleInfo_clear(&cycle);

	// Save timings longer than this separately from the data timing table.
	thresholdBuf.buf_len = 5;
	thresholdBuf.threshold_limit = IR_START_SIGNAL_THRESHOLD_US;

	static u32 time_ref, timeout_ref;

	while (1) {
		if (receiver.pin == -1) continue;
		receiver.current_state = funDigitalRead(receiver.pin);
		u32 moment = micros();

		//! check for state change
		if (receiver.current_state != receiver.prev_state) {
			u16 elapsed = moment - time_ref;
			// Save long timings separately; shorter timings go into the main table.
			u8 addHighThreshold = 0;
			if (thresholdBuf.buf_idx + 1 < thresholdBuf.buf_len &&
				elapsed >= thresholdBuf.threshold_limit) {
				thresholdBuf.buf[thresholdBuf.buf_idx] = elapsed;
				thresholdBuf.buf_idx++;
				addHighThreshold = 1;
			}

			//# STEP 1: Filter out high thresholds
			if (!addHighThreshold) {
				if (elapsed < IR_START_SIGNAL_THRESHOLD_US) {
					if (elapsed > minMax.max) minMax.max = elapsed;
				}
				if (elapsed < minMax.min) minMax.min = elapsed;

				//# STEP 2: collect data
				receive_buf[receive_buf_idx] = elapsed;
				receive_buf_idx++;

				//! prevent overflow
				if (receive_buf_idx >= IR_RECEIVER_PULSES_LEN) {
					printf("Max pulses reached: %d\n", receive_buf_idx);

					//# STEP 3: Process Buffer when its full
					_irReceiver_processBuffer2();
					receiver.prev_state = receiver.current_state;
					continue;
				}
			}

			time_ref = micros();
			timeout_ref = micros();
		}

		//# STEP 4: Timeout handler
		if ((micros() - timeout_ref) > IR_RECEIVER_TIMEOUT_US) {
			timeout_ref = micros();

			//! process the buffer
			_irReceiver_processBuffer2();
			UTIL_cycleInfo_flush(&cycle);
		}

		receiver.prev_state = receiver.current_state;
		UTIL_cycleInfo_updateWithLimit(&cycle, micros() - moment, 50);
	}
}
