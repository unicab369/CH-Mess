// Connect WS2812 DIN to PC6 and share ground with the CH32V003.
#include "ch32fun.h"

#define NEO_BENCHMARK 1
#define NR_LEDS 24
#include "../../../../Mess-libs/ws2812/lib_ws2812.h"
#include "../../../../Mess-libs/ws2812/fun_ws2812_gpio.h"

int main(void) {
    SystemInit();

    Neo_loadAnimation(neo_full_rainbowMove, 1);
    leds_frame.spacing = 255; // Hue range across the strip.
    leds_frame.frame_interval_ticks = 5 * WS2812_TICKS_PER_MS;
    fun_gpio_ws2812_setup(PC6, Neo_updateAnimation);

    for (;;) {
        Neo_task();
        Delay_Ms(1);
    }
}
