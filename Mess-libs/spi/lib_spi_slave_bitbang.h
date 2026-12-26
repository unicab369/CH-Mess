/* SPI bitbang slave library. MIT License. Copyright (c) 2025 unicab369. */
#ifndef LIB_SPI_SLAVE_BITBANG_H
#define LIB_SPI_SLAVE_BITBANG_H

#include "ch32fun.h"

#ifndef DIGITAL_READ
#define DIGITAL_READ(pin) funDigitalRead((pin))
#endif

#ifndef DIGITAL_WRITE
#define DIGITAL_WRITE(pin, value) funDigitalWrite((pin), (value))
#endif

#ifndef PIN_IN_FLOAT
#define PIN_IN_FLOAT(pin) funPinMode((pin), GPIO_CFGLR_IN_FLOAT)
#endif

#ifndef PIN_OUT_PP
#define PIN_OUT_PP(pin) funPinMode((pin), GPIO_CFGLR_OUT_10Mhz_PP)
#endif

static uint8_t spi_bb_selected;
static uint8_t spi_bb_prev_sck;
static uint8_t spi_bb_bits;
static uint8_t spi_bb_rx;
static uint8_t spi_bb_tx;

// Optional application handler, called after each complete MOSI byte.
void ON_SPI_RECEIVE(uint8_t received) __attribute__((weak));

static inline void slave_bb_init(uint32_t mosi_pin, uint32_t miso_pin,
                                 uint32_t sck_pin, uint32_t cs_pin) {
    // Use GPIO only; leave MISO floating until the master selects us.
    RCC->APB2PCENR |= RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC | RCC_APB2Periph_GPIOD;
    PIN_IN_FLOAT(mosi_pin);
    PIN_IN_FLOAT(sck_pin);
    PIN_IN_FLOAT(cs_pin);
    PIN_IN_FLOAT(miso_pin);
    // Start with no active transfer or partially received byte.
    spi_bb_selected = 0;
    spi_bb_prev_sck = 0;
    spi_bb_bits = 0;
    spi_bb_rx = 0;
    spi_bb_tx = 0;
}

static inline void slave_bb_poll(uint32_t mosi_pin, uint32_t miso_pin,
                                 uint32_t sck_pin, uint32_t cs_pin) {
    // CS high ends the transfer and releases MISO for other devices.
    if (DIGITAL_READ(cs_pin)) {
        if (spi_bb_selected) {
            PIN_IN_FLOAT(miso_pin); // Release MISO when deselected.
            spi_bb_selected = 0;
        }
        return;
    }

    uint8_t sck = DIGITAL_READ(sck_pin);
    // First poll with CS low: reset the byte state and drive the first MISO bit.
    if (!spi_bb_selected) {
        spi_bb_bits = 0;
        spi_bb_rx = 0;
        spi_bb_tx = 0; // First response byte is 0x00.
        DIGITAL_WRITE(miso_pin, 0);
        PIN_OUT_PP(miso_pin);
        spi_bb_prev_sck = sck;
        spi_bb_selected = 1;
        return;
    }

    // Mode 0: sample MOSI on rising SCK, change MISO on falling SCK.
    if (!spi_bb_prev_sck && sck) {
        // Shift in one MOSI bit, most significant bit first.
        spi_bb_rx = (spi_bb_rx << 1) | DIGITAL_READ(mosi_pin);
        spi_bb_bits++;
        // A full byte is ready for the application.
        if (spi_bb_bits == 8 && ON_SPI_RECEIVE) {
            ON_SPI_RECEIVE(spi_bb_rx);
        }
    }
    else if (spi_bb_prev_sck && !sck) {
        // After bit eight, the received byte becomes the next response byte.
        if (spi_bb_bits == 8) {
            spi_bb_tx = spi_bb_rx;
            spi_bb_rx = 0;
            spi_bb_bits = 0;
        }
        // Set the MISO bit before the master's next rising clock edge.
        DIGITAL_WRITE(miso_pin, !!(spi_bb_tx & (0x80u >> spi_bb_bits)));
    }
    // Remember SCK so the next poll can detect a new edge.
    spi_bb_prev_sck = sck;
}

#endif
