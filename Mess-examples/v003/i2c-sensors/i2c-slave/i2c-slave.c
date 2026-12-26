#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c_slave.h"

#define I2C_SLAVE_ADDRESS 0x09

void ON_CUSTOM_CMD_BYTE(uint8_t received) {

}

int main(void) {
    SystemInit();
    funGpioInitAll();
    funPinMode(PD4, GPIO_CFGLR_OUT_10Mhz_PP); // Status LED.

    // Initialize the I2C slave.
    lib_i2c_slave_init(I2C_SLAVE_ADDRESS);

    while (1) {
        static uint8_t led_on;
        led_on = !led_on;
        funDigitalWrite(PD4, led_on);
        Delay_Ms(1000);
    }
}
