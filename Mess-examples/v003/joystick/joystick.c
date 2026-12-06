#include "ch32fun.h"
#include <stdio.h>

#include "../../../Mess-libs/modules/fun_joystick.h"

void FUN_JOYSTICK_ON_READ(uint16_t x, uint16_t y) {
    int32_t x_percent = fun_joystick_map(x, 0, 1023, 0, 100);
    int32_t y_percent = fun_joystick_map(y, 0, 1023, 0, 100);
    printf("X: %ld%%  Y: %ld%%\n", (long)x_percent, (long)y_percent);
}

int main(void) {
    SystemInit();
    funGpioInitAll();
    fun_joystick_setup();

    uint32_t last_read_ticks = funSysTick32();
    for (;;) {
        uint32_t now = funSysTick32();

        if (now - last_read_ticks >= 100 * DELAY_MS_TIME) {
            fun_joystick_task();
            last_read_ticks = now;
        }
    }
}
