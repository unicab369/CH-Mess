#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"

#define IR_SENDER_PIN PD0

#define NEC_LOGIC_1_WIDTH_US 1600
#define NEC_LOGIC_0_WIDTH_US 560

static const ir_config_t ir_config = {
	.leader_mark_us = NEC_LEADER_MARK_US,
	.leader_space_us = NEC_LEADER_SPACE_US,
	.carrier_mark_us = NEC_LOGIC_0_WIDTH_US,
	.logical_1_space_us = NEC_LOGIC_1_WIDTH_US,
	.logical_0_space_us = NEC_LOGIC_0_WIDTH_US,
};

//* Generate a PWM carrier burst for the requested duration.
static void fun_ir_send_pwm(u32 duration_us) {
	TIM1->CCER |= TIM_CC1NE;
	Delay_Us(duration_us);
	TIM1->CCER &= ~TIM_CC1NE;
}

int main() {
	SystemInit();
	systick_init();			//! REQUIRED for millis()
	Delay_Ms(100);
	funGpioInitAll();

	printf("\r\nIR Sender Basic Test\r\n");
	fun_irSender_init(IR_SENDER_PIN, &ir_config);
	printf("Mode: TIM1 PWM\r\n");

	u32 moment = millis();

	while(1) {
		if ((millis() - moment) <= 3000u) continue;
		u32 ref = millis();

		static u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11 };
		fun_ir_send_pwm(NEC_LEADER_MARK_US);
		Delay_Us(NEC_LEADER_SPACE_US);

		// Send each byte MSB first; the space duration carries each NEC bit.
		for (u16 k = 0; k < sizeof(data_out); k++) {
			for (int i = 7; i >= 0; i--) {
				u8 bit = (data_out[k] >> i) & 1u;
				u32 space = bit ? NEC_LOGIC_1_WIDTH_US : NEC_LOGIC_0_WIDTH_US;
				fun_ir_send_pwm(NEC_LOGIC_0_WIDTH_US);
				Delay_Us(space);
			}
		}

		// Finish the frame with its final carrier pulse.
		fun_ir_send_pwm(NEC_LOGIC_0_WIDTH_US);
		printf("messages in %lu ms\r\n", (unsigned long)(millis() - ref));
		moment = millis();
	}
}
