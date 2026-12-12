#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"

#define IR_SENDER_PIN PD0

// At 48 MHz, one microsecond is 48 ticks and one millisecond is 48,000 ticks.

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	Delay_Ms(100);
	funGpioInitAll();


	IR_Sender_t irSender = {
		.state = IR_IDLE,
		.LOGICAL_1_US = NEC_LOGICAL_1_US,
		.LOGICAL_0_US = NEC_LOGICAL_0_US,
		.START_HI_US = NEC_LEADER_MARK_US,
		.START_LO_US = NEC_LEADER_SPACE_US,
		/* NfS alternative:
		.LOGICAL_1_US = 550,
		.LOGICAL_0_US = 300,
		.START_HI_US = 2500,
		.START_LO_US = 2500
		*/
	};

	printf("\r\nIR Sender Test 1.\r\n");
	fun_irSender_init(IR_SENDER_PIN);

	u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11, 0x22, 0x33, 0x44, 0x55,
						0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD };
	u32 moment = millis();
	u32 report_ms = moment;
	u32 total_cycle_ticks = 0;
	u32 min_cycle_ticks = UINT32_MAX;
	u32 max_cycle_ticks = 0;
	u32 cycle_count = 0;

	while(1) {
		u32 cycle_start_ticks = SysTick->CNT;
		fun_irSender_blockingTask(&irSender);
		u32 cycle_ticks = SysTick->CNT - cycle_start_ticks;
		total_cycle_ticks += cycle_ticks;
		if (cycle_ticks < min_cycle_ticks) min_cycle_ticks = cycle_ticks;
		if (cycle_ticks > max_cycle_ticks) max_cycle_ticks = cycle_ticks;
		cycle_count++;

		// Report task-call count and tick timing once per second.
		if ((millis() - report_ms) >= 1000u) {
			printf("Task calls: %lu, avg | min | max ticks: %lu | %lu | %lu\r\n",
				(unsigned long)cycle_count,
				(unsigned long)(total_cycle_ticks / cycle_count),
				(unsigned long)min_cycle_ticks,
				(unsigned long)max_cycle_ticks);
			report_ms = millis();
			total_cycle_ticks = 0;
			min_cycle_ticks = UINT32_MAX;
			max_cycle_ticks = 0;
			cycle_count = 0;
		}

		if ((millis() - moment) <= 4000u) continue;
		printf("\nSending NEC data\n");
		fun_irSender_blockingStart(&irSender, data_out, sizeof(data_out));
		moment = millis();
	}
}
