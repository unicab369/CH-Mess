// Connect the WS2812 data input to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#include <string.h>

#define NEO_BENCHMARK 1
#define NR_LEDS 16
#include "../../../../Mess-libs/ws2812/fun_ws2812.h"

int main(void) {
    SystemInit();
    WS2812BDMAInit();

    Neo_loadAnimation(neo_full_colorExpand, NULL, 1);
    // Leave two dark LEDs between lit points as the expansion grows.
    leds_frame.frame_step = 0;
    leds_frame.frame_interval_ticks = 10 * WS2812_TICKS_PER_MS;
    leds_frame.cur_idx = NR_LEDS / 2 - 1;

    for (;;) {
        Neo_task();
        Delay_Ms(1);
    }
}
