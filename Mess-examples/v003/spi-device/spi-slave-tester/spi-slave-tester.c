#include "ch32fun.h"
#include <stdio.h>

#define CS_PIN PC4

// Tested with a CH32V003 hardware SPI slave: /4 works; /2 does not.
// With the bitbang slave, /256 works; /128 does not.
#define SPI_PRESCALER SPI_BaudRatePrescaler_256

static uint8_t spi_transfer(uint8_t value) {
    while (!(SPI1->STATR & SPI_STATR_TXE)) {}
    SPI1->DATAR = value;
    while (!(SPI1->STATR & SPI_STATR_RXNE)) {}
    return SPI1->DATAR;
}

int main(void) {
    SystemInit();
    funGpioInitAll();

    RCC->APB2PCENR |= RCC_APB2Periph_GPIOC | RCC_APB2Periph_SPI1;

    // Match the slave's default SPI1 pins and mode 0.
    funPinMode(CS_PIN, GPIO_CFGLR_OUT_10Mhz_PP);
    funDigitalWrite(CS_PIN, 1);
    funPinMode(PC5, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP_AF); // SCK
    funPinMode(PC6, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP_AF); // MOSI
    funPinMode(PC7, GPIO_CFGLR_IN_FLOAT);                   // MISO

    SPI1->CTLR1 = SPI_Mode_Master | SPI_PRESCALER | SPI_NSS_Soft;
    SPI1->CTLR2 = 0;
    SPI1->CTLR1 |= SPI_CTLR1_SPE;

    const uint8_t sent[] = {0x12, 0x34, 0x56, 0x00};
    uint8_t received[sizeof(sent)];

    while (1) {
        funDigitalWrite(CS_PIN, 0);
        Delay_Us(10);

        for (uint8_t i = 0; i < sizeof(sent); i++) {
            received[i] = spi_transfer(sent[i]);
            // Give the polling slave time to load its next response byte.
            Delay_Us(20);
        }

        while (SPI1->STATR & SPI_STATR_BSY) {}
        funDigitalWrite(CS_PIN, 1);

        uint8_t pass = received[0] == 0;
        for (uint8_t i = 1; i < sizeof(sent); i++) {
            if (received[i] != sent[i - 1]) pass = 0;
        }

        printf("SPI slave: %s | sent:", pass ? "PASS" : "FAIL");
        for (uint8_t i = 0; i < sizeof(sent); i++) printf(" %02X", sent[i]);
        printf(" | received:");
        for (uint8_t i = 0; i < sizeof(received); i++) printf(" %02X", received[i]);
        printf("\n");

        Delay_Ms(500);
    }
}
