// Mode 0 bitbang SPI master: PC4 CS, PC5 SCK, PC6 MOSI, PC7 MISO.
// Sends four bytes and checks the slave's one-byte-delayed echo.
#include "ch32fun.h"
#include <stdio.h>

#define CS_PIN   PC4
#define SCK_PIN  PC5
#define MOSI_PIN PC6
#define MISO_PIN PC7

#ifndef SPI_BB_DELAY
#define SPI_BB_DELAY(x) ADD_N_NOPS(x*1)
#endif

static void spi_bb_transfer(
    uint32_t mosi_pin, uint32_t miso_pin,
    uint32_t sck_pin, uint32_t cs_pin,
    const uint8_t *data, uint8_t *received, uint8_t length
) {
    funDigitalWrite(cs_pin, 0);
    Delay_Us(10); // Let the slave detect CS and prepare its first byte.

    for (uint8_t i = 0; i < length; i++) {
        uint8_t value = 0;

        for (uint8_t bit = 0; bit < 8; bit++) {
            // Mode 0: present MOSI before the rising clock edge.
            funDigitalWrite(mosi_pin, !!(data[i] & (0x80u >> bit)));
            SPI_BB_DELAY(60);
            funDigitalWrite(sck_pin, 1);
            SPI_BB_DELAY(60);
            value = (value << 1) | funDigitalRead(miso_pin);
            funDigitalWrite(sck_pin, 0);
        }
        received[i] = value;
    }

    funDigitalWrite(cs_pin, 1);
}

int main(void) {
    SystemInit();
    funGpioInitAll();

    // Set idle levels before switching the pins to outputs.
    funDigitalWrite(CS_PIN, 1);
    funDigitalWrite(SCK_PIN, 0);
    funDigitalWrite(MOSI_PIN, 0);
    funPinMode(CS_PIN, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(SCK_PIN, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(MOSI_PIN, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(MISO_PIN, GPIO_CFGLR_IN_FLOAT);

    const uint8_t sent[] = {0x12, 0x34, 0x56, 0x00};
    uint8_t received[sizeof(sent)];

    while (1) {
        spi_bb_transfer(MOSI_PIN, MISO_PIN, SCK_PIN, CS_PIN,
                        sent, received, sizeof(sent));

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
