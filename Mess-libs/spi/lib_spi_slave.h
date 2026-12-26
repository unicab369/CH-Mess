/* SPI slave library. MIT License. Copyright (c) 2025 unicab369. */
#ifndef LIB_SPI_SLAVE_H
#define LIB_SPI_SLAVE_H

#include "ch32fun.h"
#include <stdbool.h>

#define SPI_SLAVE_CS_PIN PC4

static uint8_t spi_slave_selected;

// Define this in the application to handle each received MOSI byte.
// It runs in the SPI interrupt when interrupt mode is enabled.
void ON_SPI_RECEIVE(uint8_t received) __attribute__((weak));

void EXTI7_0_IRQHandler(void) INTERRUPT_DECORATOR;
void EXTI7_0_IRQHandler(void) {
    // EXTI7_0 serves lines 0-7; handle only the PC4 CS interrupt.
    if (EXTI->INTFR & EXTI_Line4) {
        EXTI->INTFR = EXTI_Line4;

        // The interrupt flag does not identify the edge. Read PC4 to tell
        // whether CS is now high (deselected) or low (selected).
        if (funDigitalRead(SPI_SLAVE_CS_PIN)) {
            SPI1->CTLR2 &= ~SPI_CTLR2_RXNEIE;
            SPI1->CTLR1 &= ~SPI_CTLR1_SPE;
            // Discard a final byte if CS rose before its receive IRQ ran.
            (void)SPI1->DATAR;
            (void)SPI1->STATR;
        }
        else {
            SPI1->CTLR1 |= SPI_CTLR1_SPE;
            SPI1->DATAR = 0; // First response byte of this transfer.
            SPI1->CTLR2 |= SPI_CTLR2_RXNEIE;
        }
    }
}

void SPI1_IRQHandler(void) INTERRUPT_DECORATOR;
void SPI1_IRQHandler(void) {
    if (SPI1->STATR & SPI_STATR_RXNE) {
        uint8_t received = SPI1->DATAR;
        // SPI shifts both directions at once. Send this on the next clock.
        SPI1->DATAR = received; // comment out if dont want to shift back the data
        if (ON_SPI_RECEIVE) ON_SPI_RECEIVE(received);
    }
}

static inline void lib_spi_slave_setup(bool use_interrupts) {
    RCC->APB2PCENR |= RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOC | RCC_APB2Periph_SPI1;

    // PC4 is the software CS input; SPI1 uses PC5/PC6/PC7 for data.
    funPinMode(SPI_SLAVE_CS_PIN, GPIO_CFGLR_IN_FLOAT);
    funPinMode(PC5, GPIO_CFGLR_IN_FLOAT);
    funPinMode(PC6, GPIO_CFGLR_IN_FLOAT);
    funPinMode(PC7, GPIO_Speed_2MHz | GPIO_CNF_OUT_PP_AF);

    // Slave, software NSS, mode 0, 8-bit, full duplex.
    SPI1->CTLR1 = SPI_CTLR1_SSM;
    SPI1->CTLR2 = 0;

    spi_slave_selected = 0;

    if (use_interrupts) {
        // Interrupt on both CS edges: falling selects, rising deselects.
        AFIO->EXTICR = (AFIO->EXTICR & ~(3u << 8)) | AFIO_EXTICR_EXTI4_PC;
        EXTI->FTENR |= EXTI_FTENR_TR4;
        EXTI->RTENR |= EXTI_RTENR_TR4;
        EXTI->INTFR = EXTI_Line4;
        EXTI->INTENR |= EXTI_INTENR_MR4;
        NVIC_EnableIRQ(SPI1_IRQn);
        NVIC_EnableIRQ(EXTI7_0_IRQn);
    }
}

static inline void lib_spi_slave_poll(void) {
    if (funDigitalRead(SPI_SLAVE_CS_PIN)) {
        if (spi_slave_selected) {
            SPI1->CTLR1 &= ~SPI_CTLR1_SPE;
            // Discard a final byte if CS rose before this poll.
            (void)SPI1->DATAR;
            (void)SPI1->STATR;
            spi_slave_selected = 0;
        }
    }
    else if (!spi_slave_selected) {
        SPI1->CTLR1 |= SPI_CTLR1_SPE;
        SPI1->DATAR = 0; // First response byte of this transfer.
        spi_slave_selected = 1;
    }
    else if (SPI1->STATR & SPI_STATR_RXNE) {
        uint8_t received = SPI1->DATAR;
        // The received byte goes out on the next clock.
        SPI1->DATAR = received;
        if (ON_SPI_RECEIVE) ON_SPI_RECEIVE(received);
    }
}

#endif
