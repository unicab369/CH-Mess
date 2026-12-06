// Connect the WS2812 data input to PC6 and share ground with the CH32V003.
#include "ch32fun.h"
#include "../../../../Mess-libs/ws2812/fun_ws2812_gpio.h"

int main(void) {
    SystemInit();
    fun_gpio_ws2812_setup(PC6, 0);

    for (;;) {
        Delay_Ms(100);
    }
}
