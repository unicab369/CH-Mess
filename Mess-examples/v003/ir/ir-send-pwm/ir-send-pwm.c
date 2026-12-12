#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/modules/systick_irq.h"
#include "../../../../Mess-libs/modules/fun_irSender.h"

#define IR_USE_NEC_PROTOCOL
#define IR_SENDER_PIN PD0

#define NEC_LOGIC_1_WIDTH_US 1600
#define NEC_LOGIC_0_WIDTH_US 560

#define NfS_LOGIC_1_WIDTH_US 550
#define NfS_LOGIC_0_WIDTH_US 300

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

	u8 data[] = "ST HELLO WOLRD 123456";
	u16 data_len = sizeof(data) - 1u; // Exclude the string's terminating NUL byte.

	#ifndef IR_USE_NEC_PROTOCOL
	// Print each byte MSB-first, showing zero bits as dots, before transmitting it.
	for (u16 i = 0; i < data_len; i++) {
		for (int bit = 7; bit >= 0; bit--)
			putchar((data[i] & (1u << bit)) ? '1' : '.');
		printf("  %c\n", data[i]);
	}
	#endif

	static u8 custom_state = 0;
	u32 moment = millis();

	while(1) {
		if ((millis() - moment) <= 3000u) continue;
		u32 ref = millis();

		#ifdef IR_USE_NEC_PROTOCOL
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
		#else
			fun_ir_send_pwm(3000);
			Delay_Us(3000);

			// Send the string bytes; omit the terminating NUL byte.
			for (u16 i = 0; i < data_len; i++) {
				for (int bit_idx = 7; bit_idx >= 0; bit_idx--) {
					u8 bit = (data[i] >> bit_idx) & 1u;
					u32 space = bit ? NfS_LOGIC_1_WIDTH_US : NfS_LOGIC_0_WIDTH_US;

					// The custom protocol alternates carrier bursts and carrier-off gaps.
					if (custom_state == 0) {
						fun_ir_send_pwm(space);
					} else {
						Delay_Us(space);
					}
					custom_state = !custom_state;
				}
			}

			// End the custom test frame.
			fun_ir_send_pwm(NfS_LOGIC_0_WIDTH_US);
		#endif

		printf("messages in %lu ms\r\n", (unsigned long)(millis() - ref));
		moment = millis();
	}
}
