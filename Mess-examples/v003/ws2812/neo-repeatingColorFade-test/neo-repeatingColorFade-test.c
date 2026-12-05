// Connect the WS2812 data input to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#include <string.h>

#define NEO_BENCHMARK 1
#define NR_LEDS 16
#include "../../../../Mess-libs/ws2812/fun_ws2812.h"

int main(void) {
    SystemInit();
    WS2812BDMAInit();

    // param1 sets dark LEDs between four-pixel fade groups.
    NeoConfig fade_config = { .param1 = 2, .param2 = 0 };
    leds_frame.frame_value = 4;
    leds_frame.frame_interval_ticks = 20u * WS2812_TICKS_PER_MS;
    Neo_loadAnimation(Neo_render_repeatingColorFade, fade_config, 1);

    for (;;) {
        Neo_task();
        Delay_Ms(1);
    }
}
