// CH32V003 SPI1 pins: NSS=PC4, SCK=PC5, MOSI=PC6, MISO=PC7.
// WS2812 wiring: connect DIN to MOSI/PC6 and connect grounds; NSS, SCK, and MISO are unused.
#include "ch32fun.h"
#include <string.h>

#define NEO_BENCHMARK 1
#define NR_LEDS 16
#define WS2812DMA_IMPLEMENTATION
#define WSGRB
#include "ws2812b_dma_spi_led_driver.h"
#include "../../../../Mess-libs/ws2812/lib_ws2812.h"

uint32_t WS2812BLEDCallback(int ledIdx) {
    return Neo_updateAnimation(ledIdx);
}

// This example uses its own copy of the default red, green, and blue colors.
RGB_t color_chase_colors[] = {
    COLOR_RED_LOW, COLOR_GREEN_LOW, COLOR_BLUE_LOW
};

int main(void) {
    SystemInit();
    WS2812BDMAInit();

    // Give the chase its custom color list and number of colors.
    leds_frame.color_state->colors = color_chase_colors;
    uint8_t full_color_count = sizeof(color_chase_colors) / sizeof(RGB_t);
    leds_frame.color_state->num_colors = full_color_count;
    neo_option.param1 = 50; // Brightness of lit LEDs next to black gaps.
    leds_frame.spacing = 1;
    leds_frame.frame_value = 5; // number of adjacent LEDs assigned to each color.
    leds_frame.frame_interval_ticks = 15 * WS2812_TICKS_PER_MS;

    Neo_loadAnimation(neo_full_colorChase, 1);
    uint32_t last_toggle_ticks = funSysTick32();
    uint8_t toggle = 0;

    for (;;) {
        // Toggle between red only and the full red, green, and blue list.
        uint32_t now = funSysTick32();
        if (now - last_toggle_ticks >= 1000u * WS2812_TICKS_PER_MS) {
            toggle = !toggle;
            leds_frame.color_state->num_colors = toggle ? 1 : full_color_count;
            last_toggle_ticks = now;
        }
        // Leave enough time for the previous DMA frame and LED reset period to finish.
        static uint32_t last_dma_start_ticks = 0;
        uint32_t dma_now = funSysTick32();
        if (!WS2812BLEDInUse && leds_frame.is_enabled &&
            dma_now - last_dma_start_ticks >= 10u * WS2812_TICKS_PER_MS) {
            Neo_task();
            WS2812BDMAStart(NR_LEDS);
            last_dma_start_ticks = dma_now;
        }
        Delay_Ms(1);
    }
}
