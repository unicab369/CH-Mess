// Connect WS2812 DIN to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#define NR_LEDS 24
#include "../../../../Mess-libs/ws2812/fun_ws2812_gpio.h"

static volatile uint8_t hue_offset;

// Return one RGB color, packed MSB first, for the requested LED.
static uint32_t rainbow_led_callback(uint32_t ledno) {
    uint8_t hue = (uint8_t)(hue_offset + (ledno * 256u) / NR_LEDS);
    uint8_t region = hue / 43;
    uint8_t remainder = (hue - region * 43) * 6;
    uint8_t rising = remainder;
    uint8_t falling = 255 - remainder;
    uint8_t red, green, blue;

    switch (region) {
    case 0: red = 255; green = rising; blue = 0; break;
    case 1: red = falling; green = 255; blue = 0; break;
    case 2: red = 0; green = 255; blue = rising; break;
    case 3: red = 0; green = falling; blue = 255; break;
    case 4: red = rising; green = 0; blue = 255; break;
    default: red = 255; green = 0; blue = falling; break;
    }

    return ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue;
}

int main(void) {
    SystemInit();
    fun_gpio_ws2812_setup(PC6, rainbow_led_callback);

    for (;;) {
        // Shift the rainbow while the DMA interrupt reads colors per LED.
        hue_offset++;
        Delay_Ms(20);
    }
}
