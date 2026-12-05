// Cycle through the WS2812 animations on a 12-LED strip.
// Connect the LED data input to PC6 and share ground with the MCU.

#include "ch32fun.h"
#include <string.h>

#define NR_LEDS 24

#include "../../../../Mess-libs/ws2812/fun_ws2812.h"


int main(void) {
	SystemInit();
	WS2812BDMAInit();

	Neo_loadCommand(NEO_COLOR_FADE);
	uint32_t report_tick = funSysTick32();

	for (;;) {
		Neo_task();
		uint32_t now = funSysTick32();
		if (now - report_tick >= 500 * WS2812_TICKS_PER_MS) {
			report_tick = now;
			__disable_irq();
			uint32_t ticks = neo_color_fade_ticks_total;
			uint32_t calls = neo_color_fade_calls;
			neo_color_fade_ticks_total = 0;
			neo_color_fade_calls = 0;
			__enable_irq();
			printf("Neo_render_colorFade: %lu calls, %lu ticks total, %lu ticks/call\n",
			       (unsigned long)calls, (unsigned long)ticks,
			       (unsigned long)(calls ? ticks / calls : 0));
		}
		Delay_Ms(1);
	}

	// for (;;) {
	// 	for (unsigned int i = 0;
	// 	     i < sizeof(Neo_Event_list) / sizeof(Neo_Event_list[0]);
	// 	     ++i
	// 	) {
			// Neo_loadCommand(Neo_Event_list[i]);

	// 		uint32_t start_time = millis();
	// 		while ((uint32_t)(millis() - start_time) < 5000) {
	// 			Neo_task(millis());
	// 			Delay_Ms(1);
	// 		}
	// 	}
	// }
}
