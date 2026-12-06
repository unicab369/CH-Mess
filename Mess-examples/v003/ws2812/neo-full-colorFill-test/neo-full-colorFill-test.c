// Connect the WS2812 data input to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#include <string.h>

#define NEO_BENCHMARK 1
#define NR_LEDS 16
#include "../../../../Mess-libs/ws2812/fun_ws2812.h"

int main(void) {
    SystemInit();
    WS2812BDMAInit();

    Neo_loadAnimation(neo_full_colorFill, 1);
    leds_frame.frame_step = 1;
    leds_frame.frame_interval_ticks = 2000;
    leds_frame.direction = 1;
    
    for (;;) {
        Neo_task();
        Delay_Ms(1);
    }
}
