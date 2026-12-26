// SPI mode 0 slave with software CS on PC4. Polling receives each byte and
// echoes it on the next clock. The receive hook can also process each byte.
// The master must wait at least 10 us after pulling CS low before clocking.

#include <stdio.h>
#include "ch32fun.h"
#include "../../../../Mess-libs/spi/lib_spi_slave.h"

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
    lib_spi_slave_setup(false);

    while (1) {
        lib_spi_slave_poll();

        // Print after CS rises so debug output cannot delay byte reception.
        if (funDigitalRead(SPI_SLAVE_CS_PIN) && received_count) {
            printf("Data:");
            for (uint8_t i = 0; i < received_count; i++) {
                printf(" %02X", received_bytes[i]);
            }
            printf("\n");
            received_count = 0;
        }
    }
}
