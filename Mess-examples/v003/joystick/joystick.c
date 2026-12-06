#include "ch32fun.h"
#include <stdio.h>

#include "../../../Mess-libs/modules/fun_joystick.h"

static void print_joystick(uint16_t x, uint16_t y) {
    printf("X: %u  Y: %u\n", x, y);
}

int main(void) {
    SystemInit();
    funGpioInitAll();
    fun_joystick_setup();

    for (;;) {
        fun_joystick_task(print_joystick);
        Delay_Ms(100);
    }
}
