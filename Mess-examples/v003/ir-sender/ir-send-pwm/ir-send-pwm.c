#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"

#define IR_SENDER_PIN PD0

// Uncomment to use custom logical spaces instead of NEC timings.
// #define USE_NEC_PROTOCOL

#ifdef USE_NEC_PROTOCOL
	static const ir_config_t ir_config = {
		.leader_mark_us = NEC_LEADER_MARK_US,
		.leader_space_us = NEC_LEADER_SPACE_US,
		.carrier_mark_us = NEC_LOGICAL_0_US,
		.logical_1_space_us = NEC_LOGICAL_1_US,
		.logical_0_space_us = NEC_LOGICAL_0_US,
	};
#else
	// 400 + (800 + 400)/2 = 1000
	// 300 + (600 + 300)/2 = 750
	// 250 + (400 + 250)/2 = 575  	// low=500us, hi=650us. at 575us cutoff
	// 160 + (400 + 250)/2 = 485
	// 160 + (360 + 220)/2 = 450
	// 160 + (320 + 220)/2 = 430	// low=380us, hi=480us. at 430us cutoff

	static const ir_config_t ir_config = {
		.leader_mark_us = 1000,
		.leader_space_us = 1000,
		.carrier_mark_us = 160,
		.logical_1_space_us = 320,
		.logical_0_space_us = 220,
	};
#endif // USE_NEC_PROTOCOL

// static u8 data_out[] = { 0x00, 0xFF, 0xAA, 0x11 };
// Forty pairs: the first byte counts up from 0x00 while the second counts down from 0xFF.
static u8 data_out[] = {
	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF0,

	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF0,

	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF0,

	0x00, 0xFF, 0x01, 0xFE, 0x02, 0xFD, 0x03, 0xFC,
	0x04, 0xFB, 0x05, 0xFA, 0x06, 0xF9, 0x07, 0xF8,
	0x08, 0xF7, 0x09, 0xF6, 0x0A, 0xF5, 0x0B, 0xF4,
	0x0C, 0xF3, 0x0D, 0xF2, 0x0E, 0xF1, 0x0F, 0xF0,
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
		if ((millis() - moment) <= 5000u) continue;
		u32 ref = millis();

		fun_ir_send_pwm(ir_config.leader_mark_us);
		Delay_Us(ir_config.leader_space_us);

		// Send each byte MSB first; the configured space duration carries each bit.
		for (u16 k = 0; k < sizeof(data_out); k++) {
			for (int i = 7; i >= 0; i--) {
				u8 bit = (data_out[k] >> i) & 1u;
				u32 space = bit ? ir_config.logical_1_space_us : ir_config.logical_0_space_us;
				fun_ir_send_pwm(ir_config.carrier_mark_us);
				Delay_Us(space);
			}
		}

		// Finish the frame with its final carrier pulse.
		fun_ir_send_pwm(ir_config.carrier_mark_us);
		printf("messages in %lu ms\r\n", (unsigned long)(millis() - ref));
		moment = millis();
	}
}
