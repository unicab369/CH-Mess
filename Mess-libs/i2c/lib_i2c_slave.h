/*
 * I2C slave library
 * MIT License
 * Copyright (c) 2024 Renze Nicolai
 * 12-25-2026 unithecat - modified with assistant
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef LIB_I2C_SLAVE_H
#define LIB_I2C_SLAVE_H

#include "ch32fun.h"
#include <stdint.h>

#ifndef I2C_REGISTER_LENGTH
#define I2C_REGISTER_LENGTH 8
#endif

#ifndef I2C_WRITE_MAGIC
#define I2C_WRITE_MAGIC 0xA0
#endif

#ifndef I2C_READ_MAGIC
#define I2C_READ_MAGIC 0xA1
#endif

volatile uint8_t i2c_registers[I2C_REGISTER_LENGTH] = {0};

enum {
    I2C_RX_MAGIC,
    I2C_RX_INDEX,
    I2C_RX_LENGTH,
    I2C_RX_DATA,
    I2C_RX_CUSTOM
};

static volatile uint8_t reg_ptr;
static volatile uint8_t rx_state = I2C_RX_MAGIC;
static volatile uint8_t read_mode;
static volatile uint8_t read_left;

// Optional application interface for an unknown magic byte and its following bytes.
void ON_CUSTOM_CMD_BYTE(uint8_t received) __attribute__((weak));

// Initialize the I2C slave peripheral using the default I2C1 pins, PC1 SDA and PC2 SCL.
static inline void lib_i2c_slave_init(uint8_t address) {
    reg_ptr = 0;
    rx_state = I2C_RX_MAGIC;
    read_mode = 0;
    read_left = 0;

    // Explicitly select the default I2C1 pin mapping.
    RCC->APB2PCENR |= RCC_APB2Periph_AFIO;
    AFIO->PCFR1 &= ~(AFIO_PCFR1_I2C1_HIGH_BIT_REMAP | AFIO_PCFR1_I2C1_REMAP);
    funPinMode(PC1, GPIO_CFGLR_OUT_10Mhz_AF_OD); // SDA
    funPinMode(PC2, GPIO_CFGLR_OUT_10Mhz_AF_OD); // SCL

    // Enable and reset the I2C1 peripheral.
    RCC->APB1PCENR |= RCC_APB1Periph_I2C1;
    RCC->APB1PRSTR |= RCC_APB1Periph_I2C1;
    RCC->APB1PRSTR &= ~RCC_APB1Periph_I2C1;

    // Set the peripheral clock frequency and 7-bit slave address.
    I2C1->CTLR2 = (FUNCONF_SYSTEM_CORE_CLOCK / 1000000) & I2C_CTLR2_FREQ;
    I2C1->OADDR1 = address << 1;

    // Enable event, byte-buffer, and error interrupts.
    I2C1->CTLR2 |= I2C_CTLR2_ITEVTEN | I2C_CTLR2_ITBUFEN | I2C_CTLR2_ITERREN;
    NVIC_EnableIRQ(I2C1_EV_IRQn);
    NVIC_EnableIRQ(I2C1_ER_IRQn);

    // Enable I2C1 and acknowledge received bytes.
    I2C1->CTLR1 = I2C_CTLR1_PE | I2C_CTLR1_ACK;
}

void I2C1_EV_IRQHandler(void) __attribute__((interrupt));
void I2C1_EV_IRQHandler(void) {
    // Read STAR1, then STAR2 to clear ADDR when an address match is pending.
    uint16_t status = I2C1->STAR1;
    uint16_t address = I2C1->STAR2;

    // A new write transaction starts parsing at its magic byte.
    if ((status & I2C_STAR1_ADDR) && !(address & I2C_STAR2_TRA)) {
        rx_state = I2C_RX_MAGIC;
        read_mode = 0;
    }

    // Parse received command bytes: magic, register index, then length or data.
    if (status & I2C_STAR1_RXNE) {
        uint8_t value = I2C1->DATAR;

        // Select normal register write, bounded register read, or custom handling.
        if (rx_state == I2C_RX_MAGIC) {
            if (value == I2C_WRITE_MAGIC) {
                read_mode = 0;
                rx_state = I2C_RX_INDEX;
            }
            else if (value == I2C_READ_MAGIC) {
                read_mode = 1;
                rx_state = I2C_RX_INDEX;
            }
            else {
                rx_state = I2C_RX_CUSTOM;
                if (ON_CUSTOM_CMD_BYTE) {
                    ON_CUSTOM_CMD_BYTE(value);
                }
            }
        }
        else if (rx_state == I2C_RX_INDEX) {
            // Remember the starting register for this transfer.
            reg_ptr = value;
            rx_state = read_mode ? I2C_RX_LENGTH : I2C_RX_DATA;
        }
        else if (rx_state == I2C_RX_LENGTH) {
            // Clamp the requested read length to the remaining register array.
            uint8_t available = reg_ptr < I2C_REGISTER_LENGTH
                                    ? I2C_REGISTER_LENGTH - reg_ptr : 0;
            read_left = value < available ? value : available;
            rx_state = I2C_RX_DATA;
        }
        else if (rx_state == I2C_RX_DATA && !read_mode &&
                   reg_ptr < I2C_REGISTER_LENGTH) {
            // Store write data and advance the register pointer.
            i2c_registers[reg_ptr++] = value;
        }
        else if (rx_state == I2C_RX_CUSTOM && ON_CUSTOM_CMD_BYTE) {
            // Forward the rest of an unknown command to the application.
            ON_CUSTOM_CMD_BYTE(value);
        }
    }

    // Send register bytes up to the requested length, then zero-fill extra reads.
    if (status & I2C_STAR1_TXE) {
        if (read_mode && rx_state == I2C_RX_DATA && read_left > 0 &&
            reg_ptr < I2C_REGISTER_LENGTH
        ) {
            I2C1->DATAR = i2c_registers[reg_ptr++];
            read_left--;
        } else {
            I2C1->DATAR = 0;
        }
    }

    // Clear STOPF and reset the parser before the next transaction.
    if (status & I2C_STAR1_STOPF) {
        I2C1->CTLR1 |= I2C_CTLR1_PE; // Read STAR1 above, then write CTLR1 to clear STOPF.
        rx_state = I2C_RX_MAGIC;
        read_mode = 0;
        read_left = 0;
    }
}

void I2C1_ER_IRQHandler(void) __attribute__((interrupt));
void I2C1_ER_IRQHandler(void) {
    uint16_t status = I2C1->STAR1;
    if (status & I2C_STAR1_BERR) I2C1->STAR1 &= ~I2C_STAR1_BERR;
    if (status & I2C_STAR1_ARLO) I2C1->STAR1 &= ~I2C_STAR1_ARLO;
    if (status & I2C_STAR1_AF)   I2C1->STAR1 &= ~I2C_STAR1_AF;
    if (status & I2C_STAR1_OVR)  I2C1->STAR1 &= ~I2C_STAR1_OVR;
}

#endif
