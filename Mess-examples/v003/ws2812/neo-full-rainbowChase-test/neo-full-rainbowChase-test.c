// Connect the WS2812 data input to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#include <string.h>

#define NEO_BENCHMARK 1
#define NR_LEDS 16
#include "../../../../Mess-libs/ws2812/fun_ws2812_spi.h"

int main(void) {
    SystemInit();
    WS2812BDMAInit();

    neo_option.param1 = 6; // Repeat the dimming segment every six LEDs.
    leds_frame.spacing = 150; // Hue range across the strip.
    leds_frame.frame_interval_ticks = 20u * WS2812_TICKS_PER_MS;
    Neo_loadAnimation(neo_full_rainbowChase, 1);

    for (;;) {
        Neo_task();
        Delay_Ms(1);
    }
}
