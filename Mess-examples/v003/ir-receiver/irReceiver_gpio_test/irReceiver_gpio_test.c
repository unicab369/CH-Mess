#include "../../../../Mess-libs/modules/fun_irReceiver_gpio.h"

#define IR_RECEIVER_PIN PD2

// Hardware interface required by fun_irReceiver_gpio.h.
u8 FUN_DIGITAL_READ(u8 pin) {
	return funDigitalRead(pin);
}

u32 GET_TICKS(void) {
	return funSysTick32();
}

// how many lines of log to show when printing long data
#define IR_RECEIVER_LINE_LOG 255

#define IR_RECEIVE_MAX_LEN 100
u8 RECEIVE_BUF[IR_RECEIVE_MAX_LEN] = {0};

void IR_ON_RECEIVE_DATA(u8 *data, u16 len) {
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
	funGpioInitAll();

	printf("\r\nIR Receiver Test.\r\n");

	IR_Receiver_t receiver = {
		.pin = IR_RECEIVER_PIN,
		.receive_max_len = IR_RECEIVE_MAX_LEN,
		.receive_buf = RECEIVE_BUF,
		//! NEC protocol
		.logical_1_ticks = IR_NEC_LOGICAL_1_TICKS,
		.logical_0_ticks = IR_NEC_LOGICAL_0_TICKS,
		.start_signal_threshold_ticks = IR_NEC_START_SIGNAL_THRESHOLD_TICKS,

		//! NfS protocol
		// .logical_1_ticks = 550u * FUNCONF_SYSTEM_CORE_CLOCK / 1000000u,
		// .logical_0_ticks = 300u * FUNCONF_SYSTEM_CORE_CLOCK / 1000000u,
		// .start_signal_threshold_ticks = 1000u * FUNCONF_SYSTEM_CORE_CLOCK / 1000000u,
	};

	fun_irReceiver_gpio_init(&receiver);

	benchmark_t receiver_benchmark;
	util_benchmark_clear(&receiver_benchmark);
	u32 report_ticks = GET_TICKS();
	const u32 report_interval_ticks = FUNCONF_SYSTEM_CORE_CLOCK;

	while(1) {
		util_benchmark_begin(&receiver_benchmark);
		fun_irReceiver_gpio_task(&receiver);
		util_benchmark_update(&receiver_benchmark);

		u32 now_ticks = GET_TICKS();
		if (now_ticks - report_ticks >= report_interval_ticks) {
			util_benchmark_flush(&receiver_benchmark, "IR receive loop");
			report_ticks = now_ticks;
		}
	}
}
