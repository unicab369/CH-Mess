#ifndef LIB_I2C_SLAVE_BITBANG_H
#define LIB_I2C_SLAVE_BITBANG_H

// Works with a 100 kHz I2C master; does not work at 400 kHz.

#include "ch32fun.h"
#include <stdint.h>

#ifndef DIGITAL_WRITE
#define DIGITAL_WRITE(pin, value) funDigitalWrite((pin), (value))
#endif

#ifndef DIGITAL_READ
#define DIGITAL_READ(pin) funDigitalRead((pin))
#endif

#ifndef PIN_OPENDRAIN_MODE
#define PIN_OPENDRAIN_MODE(pin) funPinMode((pin), GPIO_CFGLR_OUT_10Mhz_OD)
#endif

#ifndef PIN_INPUT_MODE
#define PIN_INPUT_MODE(pin) funPinMode((pin), GPIO_CFGLR_IN_FLOAT)
#endif

#ifndef REGISTER_LENGTH
#define REGISTER_LENGTH 8
#endif

#ifndef WRITE_MAGIC
#define WRITE_MAGIC 0xA0
#endif

#ifndef READ_MAGIC
#define READ_MAGIC 0xA1
#endif

volatile uint8_t i2c_slave_bitbang_registers[REGISTER_LENGTH];

enum {
    I2C_BB_BUS_IDLE,
    I2C_BB_RX_BITS,
    I2C_BB_ACK_PREP,
    I2C_BB_ACK_BIT,
    I2C_BB_TX_BITS,
    I2C_BB_MASTER_ACK,
    I2C_BB_BUS_IGNORE
};

enum {
    I2C_BB_RX_MAGIC,
    I2C_BB_RX_INDEX,
    I2C_BB_RX_LENGTH,
    I2C_BB_RX_DATA,
    I2C_BB_RX_CUSTOM
};

static uint8_t bus_state = I2C_BB_BUS_IDLE;
static uint8_t rx_state = I2C_BB_RX_MAGIC;
static uint8_t receiving_address;
static uint8_t read_mode;
static uint8_t read_left;
static uint8_t reg_ptr;
static uint8_t bit_count;
static uint8_t shift_byte;
static uint8_t ack_value;
static uint8_t ack_next_state;
static uint8_t ack_clocked;
static uint8_t tx_byte;
static uint8_t master_acked;
static uint8_t previous_scl;
static uint8_t previous_sda;

// Optional application handler for unknown magic and following command bytes.
void ON_CUSTOM_CMD_BYTE(uint8_t received) __attribute__((weak));

// Set the next outgoing data bit while SCL is low.
static inline void slave_bb_send_tx_bit(uint32_t sda_pin) {
    if ((tx_byte >> (7 - bit_count)) & 1)
        DIGITAL_WRITE(sda_pin, 1);
    else
        DIGITAL_WRITE(sda_pin, 0);
}

// Load the next requested register, or zero after the read limit is reached.
static inline void slave_bb_load_tx_byte(uint32_t sda_pin) {
    if (read_left && reg_ptr < REGISTER_LENGTH) {
        tx_byte = i2c_slave_bitbang_registers[reg_ptr++];
        read_left--;
    }
    else {
        tx_byte = 0;
    }
    bit_count = 0;
    bus_state = I2C_BB_TX_BITS;
    slave_bb_send_tx_bit(sda_pin);
}

// Parse the magic byte, register index, read length, and any write data.
static inline void slave_bb_receive_command_byte(uint8_t value) {
    if (rx_state == I2C_BB_RX_MAGIC) {
        if (value == WRITE_MAGIC) {
            read_mode = 0;
            rx_state = I2C_BB_RX_INDEX;
        }
        else if (value == READ_MAGIC) {
            read_mode = 1;
            rx_state = I2C_BB_RX_INDEX;
        }
        else {
            rx_state = I2C_BB_RX_CUSTOM;
            if (ON_CUSTOM_CMD_BYTE) ON_CUSTOM_CMD_BYTE(value);
        }
    }
    else if (rx_state == I2C_BB_RX_INDEX) {
        reg_ptr = value;
        rx_state = read_mode ? I2C_BB_RX_LENGTH : I2C_BB_RX_DATA;
    }
    else if (rx_state == I2C_BB_RX_LENGTH) {
        uint8_t available = reg_ptr < REGISTER_LENGTH
            ? REGISTER_LENGTH - reg_ptr : 0;
        read_left = value < available ? value : available;
        rx_state = I2C_BB_RX_DATA;
    }
    else if (rx_state == I2C_BB_RX_DATA && !read_mode &&
             reg_ptr < REGISTER_LENGTH) {
        i2c_slave_bitbang_registers[reg_ptr++] = value;
    }
    else if (rx_state == I2C_BB_RX_CUSTOM && ON_CUSTOM_CMD_BYTE) {
        ON_CUSTOM_CMD_BYTE(value);
    }
}

// Initialize the software slave. Call after funGpioInitAll().
static inline void slave_bb_init(uint32_t scl_pin, uint32_t sda_pin) {
    bus_state = I2C_BB_BUS_IDLE;
    rx_state = I2C_BB_RX_MAGIC;
    receiving_address = 0;
    read_mode = 0;
    read_left = 0;
    reg_ptr = 0;
    bit_count = 0;

    DIGITAL_WRITE(sda_pin, 1);
    PIN_OPENDRAIN_MODE(sda_pin);
    PIN_INPUT_MODE(scl_pin);
    previous_scl = DIGITAL_READ(scl_pin);
    previous_sda = DIGITAL_READ(sda_pin);
}

// Poll once per loop iteration; avoid long work between calls.
static inline void slave_bb_poll(uint32_t scl_pin, uint32_t sda_pin, uint8_t address) {
    uint8_t scl = DIGITAL_READ(scl_pin);
    uint8_t sda = DIGITAL_READ(sda_pin);

    // START: begin receiving the slave address byte.
    if (scl && previous_sda && !sda) {
        bus_state = I2C_BB_RX_BITS;
        receiving_address = 1;
        bit_count = 0;
        shift_byte = 0;
    }
    // STOP: release SDA and reset protocol state for the next transaction.
    else if (scl && !previous_sda && sda) {
        bus_state = I2C_BB_BUS_IDLE;
        rx_state = I2C_BB_RX_MAGIC;
        read_mode = 0;
        read_left = 0;
        DIGITAL_WRITE(sda_pin, 1);
    }
    // On SCL rising edges, sample received bits and master ACKs.
    else if (!previous_scl && scl) {
        // RX_BITS means the master is sending the address or a command byte.
        if (bus_state == I2C_BB_RX_BITS) {
            shift_byte = (shift_byte << 1) | sda;

            if (++bit_count == 8) {
                bit_count = 0;

                if (receiving_address) {
                    receiving_address = 0;
                    ack_value = (shift_byte >> 1) == address;

                    if (ack_value) {
                        ack_next_state = (shift_byte & 1)
                            ? I2C_BB_TX_BITS : I2C_BB_RX_BITS;
                        if (!(shift_byte & 1)) {
                            rx_state = I2C_BB_RX_MAGIC;
                            read_mode = 0;
                        }
                    }
                    else {
                        ack_next_state = I2C_BB_BUS_IGNORE;
                    }
                }
                else {
                    slave_bb_receive_command_byte(shift_byte);
                    ack_value = 1;
                    ack_next_state = I2C_BB_RX_BITS;
                }
                shift_byte = 0;
                bus_state = I2C_BB_ACK_PREP;
            }
        }
        // ACK_BIT means the ninth clock is sampling our ACK or NACK.
        else if (bus_state == I2C_BB_ACK_BIT) {
            ack_clocked = 1;
        }
        // TX_BITS means the master is clocking out one of our data bits.
        else if (bus_state == I2C_BB_TX_BITS) {
            if (bit_count < 8) bit_count++;
        }
        // MASTER_ACK means the master is acknowledging the byte we sent.
        else if (bus_state == I2C_BB_MASTER_ACK) {
            master_acked = !sda;
        }
    }
    // On SCL falling edges, drive slave ACKs and outgoing data bits.
    else if (previous_scl && !scl) {
        // ACK_PREP drives SDA for the ninth clock after a received byte.
        if (bus_state == I2C_BB_ACK_PREP) {
            if (ack_value) DIGITAL_WRITE(sda_pin, 0);
            else DIGITAL_WRITE(sda_pin, 1);
            ack_clocked = 0;
            bus_state = I2C_BB_ACK_BIT;
        }
        // ACK_BIT completes the ninth clock and advances to the next phase.
        else if (bus_state == I2C_BB_ACK_BIT && ack_clocked) {
            DIGITAL_WRITE(sda_pin, 1);
            if (ack_next_state == I2C_BB_TX_BITS) slave_bb_load_tx_byte(sda_pin);
            else bus_state = ack_next_state;
        }
        // TX_BITS sets the next data bit while SCL is low.
        else if (bus_state == I2C_BB_TX_BITS) {
            if (bit_count == 8) {
                DIGITAL_WRITE(sda_pin, 1);
                bus_state = I2C_BB_MASTER_ACK;
            }
            else {
                slave_bb_send_tx_bit(sda_pin);
            }
        }
        // MASTER_ACK either starts the next byte or ends transmission.
        else if (bus_state == I2C_BB_MASTER_ACK) {
            if (master_acked) slave_bb_load_tx_byte(sda_pin);
            else {
                bus_state = I2C_BB_BUS_IGNORE;
                DIGITAL_WRITE(sda_pin, 1);
            }
        }
    }

    previous_scl = scl;
    previous_sda = sda;
}

#endif
