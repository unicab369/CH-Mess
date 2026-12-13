#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irReceiver.h"

#define IR_RECEIVER_PIN PD2

// how many lines of log to show when printing long data
#define IR_RECEIVER_LINE_LOG 255

#define IR_RECEIVE_MAX_LEN 100
u8 RECEIVE_BUF[IR_RECEIVE_MAX_LEN] = {0};

void onHandle_irData(u8 *data, u16 len) {
	printf("\n\nReceived Buffer Len %d\n", len);
	s16 limit = len > IR_RECEIVE_MAX_LEN ? IR_RECEIVE_MAX_LEN : len;
	s16 line_offset = (limit / 8) - IR_RECEIVER_LINE_LOG;
	u8 start = line_offset > 0 ? line_offset * 8 : 0;

	if (start > 0) printf("... Skipping %d lines ...\n", line_offset);

	for (int i = start; i < limit; i++) {
		printf("0x%02X  ", data[i]);
		if (i%8 == 7) printf("\n");			// separator
	}

	printf("\nReceived String: ");
	for (int i = start; i < limit && data[i] != '\0'; i++) {
		printf("%c", data[i]);
	}
	printf("\n");
}

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	funGpioInitAll();

	printf("\r\nIR Receiver Test.\r\n");

	IR_Receiver_t receiver = {
		.pin = IR_RECEIVER_PIN,
		.RECEIVE_MAX_LEN = IR_RECEIVE_MAX_LEN,
		.RECEIVE_BUF = RECEIVE_BUF,
		//! NEC protocol
		.LOGICAL_1_US = IR_NEC_LOGICAL_1_US,
		.LOGICAL_0_US = IR_NEC_LOGICAL_0_US,
		.START_SIGNAL_THRESHOLD_US = IR_NEC_START_SIGNAL_THRESHOLD_US,

		//! NfS protocol
		// .LOGICAL_1_US = 550,
		// .LOGICAL_0_US = 300,
		// .START_SIGNAL_THRESHOLD_US = 1000,
		.onHandle_data = onHandle_irData,
	};

	fun_irReceiver_init(&receiver);

	benchmark_t receiver_benchmark;
	util_benchmark_clear(&receiver_benchmark);
	u32 report_ms = millis();
	while(1) {
		util_benchmark_begin(&receiver_benchmark);
		fun_irReceiver_task(&receiver);
		util_benchmark_update(&receiver_benchmark);

		if (millis() - report_ms < 1000u) continue;
		util_benchmark_flush(&receiver_benchmark, "IR receive loop");
		report_ms = millis();
	}
}
