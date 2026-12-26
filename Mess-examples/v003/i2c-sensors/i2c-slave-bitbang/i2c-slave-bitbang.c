#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c_slave-bitbang.h"

#define SDA_PIN PC1
#define SCL_PIN PC2
#define SLAVE_ADDRESS 0x09

// Called for an unknown magic byte and each remaining byte in that command.
void ON_CUSTOM_CMD_BYTE(uint8_t received) {
    (void)received;
}

int main(void) {
    SystemInit();
    funGpioInitAll();

    slave_bb_init(SCL_PIN, SDA_PIN);

    while (1) {
        slave_bb_poll(SCL_PIN, SDA_PIN, SLAVE_ADDRESS);
    }
}
