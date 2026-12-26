// SPI mode 0 slave with software CS on PC4. Each transfer starts by sending
// 0x00; each following byte sends the byte received on the previous clock.
// The master must wait at least 10 us after pulling CS low before clocking.
#include "ch32fun.h"

#define CS_PIN PC4

int main(void) {
    SystemInit();
    funGpioInitAll();

    RCC->APB2PCENR |= RCC_APB2Periph_GPIOC | RCC_APB2Periph_SPI1;

    // PC4 is the software CS input; SPI1 uses PC5/PC6/PC7 for data.
    funPinMode(CS_PIN, GPIO_CFGLR_IN_FLOAT);
    funPinMode(PC5, GPIO_CFGLR_IN_FLOAT);
    funPinMode(PC6, GPIO_CFGLR_IN_FLOAT);
    funPinMode(PC7, GPIO_Speed_2MHz | GPIO_CNF_OUT_PP_AF);

    // Slave, software NSS, mode 0, 8-bit, full duplex.
    SPI1->CTLR1 = SPI_CTLR1_SSM;
    SPI1->CTLR2 = 0;
    uint8_t selected = 0;

    while (1) {
        if (funDigitalRead(CS_PIN)) {
            if (selected) {
                SPI1->CTLR1 &= ~SPI_CTLR1_SPE;
                selected = 0;
            }
        }
        else if (!selected) {
            SPI1->CTLR1 |= SPI_CTLR1_SPE;
            SPI1->DATAR = 0; // First response byte of this transfer.
            selected = 1;
        }
        else if (SPI1->STATR & SPI_STATR_RXNE) {
            uint8_t received = SPI1->DATAR;
            // SPI shifts both directions at once, so this byte is sent on
            // the master's next byte clock.
            SPI1->DATAR = received;
        }
    }
}
