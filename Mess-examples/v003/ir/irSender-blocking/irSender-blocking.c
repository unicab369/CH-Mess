#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"
#include "../../../../Mess-libs/modules/fun_utilities.h"

#define IR_SENDER_PIN PD0

// At 48 MHz, one microsecond is 48 ticks and one millisecond is 48,000 ticks.

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	Delay_Ms(100);
	funGpioInitAll();


	static const ir_config_t ir_config = {
		.leader_mark_us = NEC_LEADER_MARK_US,
		.leader_space_us = NEC_LEADER_SPACE_US,
		.carrier_mark_us = NEC_LOGICAL_0_US,
		.logical_1_space_us = NEC_LOGICAL_1_US,
		.logical_0_space_us = NEC_LOGICAL_0_US,
		/* NfS alternative:
		.leader_mark_us = 2500,
		.leader_space_us = 2500,
		.carrier_mark_us = 300,
		.logical_1_space_us = 550,
		.logical_0_space_us = 300,
		*/
	};

	printf("\r\nIR Sender Test 1.\r\n");
	fun_irSender_init(IR_SENDER_PIN, &ir_config);

	u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44, 0x55,
						0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD };
	u32 moment = millis();
	u32 report_ms = moment;
	benchmark_t task_benchmark;
	util_benchmark_clear(&task_benchmark);

	while(1) {
		util_benchmark_begin(&task_benchmark);
		fun_irSender_blockingTask();
		util_benchmark_update(&task_benchmark);

		// Report task-call count and tick timing once per second.
		if ((millis() - report_ms) >= 1000u) {
			util_benchmark_flush(&task_benchmark, "Blocking task");
			report_ms = millis();
		}

		if ((millis() - moment) <= 4000u) continue;
		printf("\nSending NEC data\n");
		fun_irSender_blockingStart(data_out, sizeof(data_out));
		moment = millis();
	}
}
