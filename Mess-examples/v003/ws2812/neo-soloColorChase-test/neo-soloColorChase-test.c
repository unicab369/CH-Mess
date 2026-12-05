// Connect the WS2812 data input to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#include <string.h>

#define NR_LEDS 16
#include "../../../../Mess-libs/ws2812/fun_ws2812.h"

int main(void) {
    SystemInit();
    WS2812BDMAInit();

    Neo_loadCommand(NEO_SOLO_COLOR_CHASE);
    leds_frame.frame_value = 3;
    leds_frame.frame_interval_ticks = 10u * WS2812_TICKS_PER_MS;

    for (;;) {
        Neo_task();
        Delay_Ms(1);
    }
}
