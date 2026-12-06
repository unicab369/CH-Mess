#include "ch32fun.h"
#include <stdio.h>

#include "../../../../Mess-libs/modules/fun_encoder.h"

encoder_t encoder = {0};

void FUN_ENCODER_ON_READ(const encoder_t *encoder) {
	int16_t position = fun_encoder_position(encoder, ENC_0_TO_100);
	printf("Position: %d/100, counter: %s\n", position,
				encoder->direction ? "decreasing" : "increasing");
}

int main(void) {
	SystemInit();
	funGpioInitAll();
	fun_encoder_setup(&encoder);
	uint32_t last_poll_ticks = funSysTick32();

	for (;;) {
		uint32_t now = funSysTick32();
		if (now - last_poll_ticks >= DELAY_MS_TIME) {
			fun_encoder_task(&encoder);
			last_poll_ticks = now;
		}
	}
}
