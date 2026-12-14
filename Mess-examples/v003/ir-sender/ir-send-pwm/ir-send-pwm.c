#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"

#define IR_SENDER_PIN PD0

// Uncomment to use custom logical spaces instead of NEC timings.
#define USE_NEC_PROTOCOL

#ifdef USE_NEC_PROTOCOL
static const ir_config_t ir_config = {
	.leader_mark_us = NEC_LEADER_MARK_US,
	.leader_space_us = NEC_LEADER_SPACE_US,
	.carrier_mark_us = NEC_LOGICAL_0_US,
	.logical_1_space_us = NEC_LOGICAL_1_US,
	.logical_0_space_us = NEC_LOGICAL_0_US,
};

static u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11 };
#else

static const ir_config_t ir_config = {
	.leader_mark_us = NEC_LEADER_MARK_US,
	.leader_space_us = NEC_LEADER_SPACE_US,
	.carrier_mark_us = NEC_LOGICAL_0_US,
	.logical_1_space_us = 600,
	.logical_0_space_us = 300,
};
static u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11 };
#endif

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

		fun_ir_send_pwm(NEC_LEADER_MARK_US);
		Delay_Us(NEC_LEADER_SPACE_US);

		// Send each byte MSB first; the space duration carries each NEC bit.
		for (u16 k = 0; k < sizeof(data_out); k++) {
			for (int i = 7; i >= 0; i--) {
				u8 bit = (data_out[k] >> i) & 1u;
				u32 space = bit ? NEC_LOGICAL_1_US : NEC_LOGICAL_0_US;
				fun_ir_send_pwm(NEC_LOGICAL_0_US);
				Delay_Us(space);
			}
		}

		// Finish the frame with its final carrier pulse.
		fun_ir_send_pwm(NEC_LOGICAL_0_US);
		printf("messages in %lu ms\r\n", (unsigned long)(millis() - ref));
		moment = millis();
	}
}
