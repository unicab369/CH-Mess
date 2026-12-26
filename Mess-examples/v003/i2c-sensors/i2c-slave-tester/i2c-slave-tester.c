#include <stdio.h>

#include "ch32fun.h"
#include "../../../../Mess-libs/i2c/lib_i2c.h"

#define SLAVE_ADDRESS 0x09
#define I2C_REGISTER_LENGTH 8
#define WRITE_MAGIC 0xA0
#define READ_MAGIC 0xA1

static i2c_device_t slave = {
    .clkr = I2C_CLK_100KHZ,
    .type = I2C_ADDR_7BIT,
    .addr = SLAVE_ADDRESS,
    .regb = 1,
};

static int write_registers(uint8_t start, const uint8_t *data, uint8_t length) {
    uint8_t command[2 + I2C_REGISTER_LENGTH];
    if (length > I2C_REGISTER_LENGTH) return 0;

    command[0] = WRITE_MAGIC;
    command[1] = start;
    for (uint8_t i = 0; i < length; ++i) command[i + 2] = data[i];
    return i2c_write_raw(&slave, command, length + 2) == I2C_OK;
}

static int read_registers(uint8_t start, uint8_t length, uint8_t *data) {
    const uint8_t command[] = {READ_MAGIC, start, length};
    return i2c_write_read_raw(&slave, command, sizeof(command), data, length) == I2C_OK;
}

int main(void) {
    SystemInit();
    funGpioInitAll();

    if (i2c_init(&slave) != I2C_OK) {
        printf("I2C init failed\n");
        while (1) { }
    }

    i2c_err_t ping = i2c_ping(SLAVE_ADDRESS);
    printf("slave ping: %s (error=%d)\n", ping == I2C_OK ? "PASS" : "FAIL", ping);
    if (ping != I2C_OK) while (1) { }

    const uint8_t expected[I2C_REGISTER_LENGTH] = {
        0x10, 0x21, 0x32, 0x43, 0x54, 0x65, 0x76, 0x87
    };
    uint8_t values[I2C_REGISTER_LENGTH];

    if (!write_registers(0, expected, I2C_REGISTER_LENGTH)) {
        printf("register write failed\n");
        while (1) { }
    }

    while (1) {
        if (read_registers(0, I2C_REGISTER_LENGTH, values)) {
            int matches = 1;
            for (uint8_t reg = 0; reg < I2C_REGISTER_LENGTH; ++reg) {
                printf("R%u: 0x%02X\n", reg, values[reg]);
                if (values[reg] != expected[reg]) matches = 0;
            }
            printf("write/read: %s\n", matches ? "PASS" : "FAIL");
            printf("---\n");
        } else {
            printf("register read failed\n");
        }
        Delay_Ms(1000);
    }
}
