// Connect the WS2812 data input to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#include <string.h>

#define NEO_BENCHMARK 1
#define NR_LEDS 16
#define WS2812DMA_IMPLEMENTATION
#define WSGRB
#include "ws2812b_dma_spi_led_driver.h"
#include "../../../../Mess-libs/ws2812/lib_ws2812.h"

uint32_t WS2812BLEDCallback(int ledIdx) {
    Neo_updateAnimation();
    return led_arr[ledIdx].packed;
}

int main(void) {
    SystemInit();
    WS2812BDMAInit();

    // spacing sets dark LEDs between four-pixel fade groups.
    leds_frame.frame_value = 4;
    leds_frame.spacing = 2;
    leds_frame.frame_interval_ticks = 20u * WS2812_TICKS_PER_MS;
    Neo_loadAnimation(neo_full_colorFade, 1);

    for (;;) {
        Neo_task();
        if (!WS2812BLEDInUse && leds_frame.is_enabled) WS2812BDMAStart(NR_LEDS);
        Delay_Ms(1);
    }
}
