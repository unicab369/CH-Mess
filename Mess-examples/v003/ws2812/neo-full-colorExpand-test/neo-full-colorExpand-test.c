// Connect the WS2812 data input to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#include <string.h>

#define NEO_BENCHMARK 1
#define NR_LEDS 16
#include "../../../../Mess-libs/ws2812/fun_ws2812.h"

int main(void) {
    SystemInit();
    WS2812BDMAInit();

    Neo_loadAnimation(neo_full_colorExpand, 1);
    // Advance the expansion radius by three LEDs each frame.
    leds_frame.frame_step = 1;
    // Nonzero spacing fills the skipped radii with the animation color.
    // leds_frame.spacing = 1;
    leds_frame.frame_interval_ticks = 50 * WS2812_TICKS_PER_MS;
    leds_frame.cur_idx = NR_LEDS / 2 - 1;
    // leds_frame.cur_idx = 0;

    for (;;) {
        Neo_task();
        Delay_Ms(1);
    }
}
