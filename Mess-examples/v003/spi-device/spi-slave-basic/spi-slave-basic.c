// SPI mode 0 slave with software CS on PC4. A PC4 interrupt starts and ends
// each transfer; an SPI interrupt echoes each received byte on the next clock.
// The master must wait at least 10 us after pulling CS low before clocking.
#include "ch32fun.h"
#include "../../../../Mess-libs/spi/lib_spi_slave.h"

int main(void) {
    SystemInit();
    funGpioInitAll();
    lib_spi_slave_setup(false);

    while (1) {
        // All transfer work is handled by the CS and SPI interrupts.
        lib_spi_slave_poll();
    }
}
