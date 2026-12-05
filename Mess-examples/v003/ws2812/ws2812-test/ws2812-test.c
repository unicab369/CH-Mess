// Cycle through the WS2812 animations on a 12-LED strip.
// Connect the LED data input to PC6 and share ground with the MCU.

#include "ch32fun.h"
#include <string.h>

#define NR_LEDS 16

#include "../../../../Mess-libs/ws2812/fun_ws2812.h"


int main(void) {
	SystemInit();
	WS2812BDMAInit();

    NeoConfig config = { .param1 = 0, .param2 = 200 };
    leds_frame.frame_interval_ticks = WS2812_TICKS_PER_MS;
    Neo_loadAnimation(Neo_render_lightBlob, config, 1);
	uint32_t report_tick = funSysTick32();

	for (;;) {
		Neo_task();
		uint32_t now = funSysTick32();

		if (now - report_tick >= 500 * WS2812_TICKS_PER_MS) {
			__disable_irq();
			uint32_t ticks = neo_render_ticks_total;
			uint32_t calls = neo_render_calls;
			neo_render_ticks_total = 0;
			neo_render_calls = 0;
			__enable_irq();

			report_tick = now;
			printf("Animation render: %lu calls, %lu ticks total, %lu ticks/call\n",
			       (unsigned long)calls, (unsigned long)ticks,
			       (unsigned long)(calls ? ticks / calls : 0));
		}
		Delay_Ms(1);
	}
}
