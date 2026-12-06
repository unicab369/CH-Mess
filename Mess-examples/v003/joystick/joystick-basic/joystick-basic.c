#include "ch32fun.h"
#include <stdio.h>

#include "../../../../Mess-libs/modules/fun_joystick.h"

joystick_conf joystick_config;

void FUN_JOYSTICK_ON_READ(const joystick_conf *jstick, uint16_t x, uint16_t y) {
    (void)jstick;
    printf("X: %u  Y: %u\n", x, y);
}

int main(void) {
    SystemInit();
    funGpioInitAll();
    fun_joystick_setup(&joystick_config, 0, 1000);

    uint32_t last_read_ticks = funSysTick32();
    for (;;) {
        uint32_t now = funSysTick32();

        if (now - last_read_ticks >= 100 * DELAY_MS_TIME) {
            fun_joystick_task(&joystick_config);
            last_read_ticks = now;
        }
    }
}
