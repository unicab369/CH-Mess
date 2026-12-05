// Cycle through the WS2812 animations on a 12-LED strip.
// Connect the LED data input to PC6 and share ground with the MCU.

#include "ch32fun.h"
#include <string.h>

#define NR_LEDS 24

#include "../../../../Mess-libs/ws2812/fun_ws2812.h"


int main(void) {
	SystemInit();
	WS2812BDMAInit();

	Neo_loadCommand(NEO_SOLO_COLOR_CHASE);

	for (;;) {
		Neo_task();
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
