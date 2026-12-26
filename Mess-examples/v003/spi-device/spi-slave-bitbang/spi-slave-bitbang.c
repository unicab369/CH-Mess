// SPI mode 0 bitbang slave: PC4 CS, PC5 SCK, PC6 MOSI, PC7 MISO.
// Each received byte is sent back during the next byte clock.
#include "ch32fun.h"
#include <stdio.h>
#include "../../../../Mess-libs/spi/lib_spi_slave_bitbang.h"

static uint8_t received_bytes[4];
static uint8_t received_count;

void ON_SPI_RECEIVE(uint8_t received) {
    if (received_count < sizeof(received_bytes)) {
        received_bytes[received_count++] = received;
    }
}

int main(void) {
    SystemInit();
    funGpioInitAll();
    slave_bb_init(PC6, PC7, PC5, PC4);

    while (1) {
        slave_bb_poll(PC6, PC7, PC5, PC4);

        // Debug printing must wait until CS is high or clock edges may be missed.
        if (DIGITAL_READ(PC4) && received_count) {
            printf("Data:");
            for (uint8_t i = 0; i < received_count; i++) {
                printf(" %02X", received_bytes[i]);
            }
            printf("\n");
            received_count = 0;
        }
    }
}
