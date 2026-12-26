#include "ch32fun.h"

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

#define SDA_PIN PC1
#define SCL_PIN PC2
#define SLAVE_ADDRESS 0x09
#define REGISTER_LENGTH 8
#define WRITE_MAGIC 0xA0
#define READ_MAGIC 0xA1

enum {
    BUS_IDLE,
    RX_BITS,
    ACK_PREP,
    ACK_BIT,
    TX_BITS,
    MASTER_ACK,
    BUS_IGNORE
};

enum {
    RX_MAGIC,
    RX_INDEX,
    RX_LENGTH,
    RX_DATA,
    RX_CUSTOM
};

static volatile uint8_t registers[REGISTER_LENGTH];
static uint8_t bus_state = BUS_IDLE;
static uint8_t rx_state = RX_MAGIC;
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

// Called for an unknown magic byte and each remaining byte in that command.
void ON_CUSTOM_CMD_BYTE(uint8_t received) {
    (void)received;
}

static void send_tx_bit(void) {
    if ((tx_byte >> (7 - bit_count)) & 1)
        DIGITAL_WRITE(SDA_PIN, 1);
    else
        DIGITAL_WRITE(SDA_PIN, 0);
}

static void load_tx_byte(void) {
    if (read_left && reg_ptr < REGISTER_LENGTH) {
        tx_byte = registers[reg_ptr++];
        read_left--;
    }
    else {
        tx_byte = 0;
    }
    bit_count = 0;
    bus_state = TX_BITS;
    send_tx_bit();
}

static void receive_command_byte(uint8_t value) {
    if (rx_state == RX_MAGIC) {
        if (value == WRITE_MAGIC) {
            read_mode = 0;
            rx_state = RX_INDEX;
        }
        else if (value == READ_MAGIC) {
            read_mode = 1;
            rx_state = RX_INDEX;
        }
        else {
            rx_state = RX_CUSTOM;
            ON_CUSTOM_CMD_BYTE(value);
        }
    }
    else if (rx_state == RX_INDEX) {
        reg_ptr = value;
        rx_state = read_mode ? RX_LENGTH : RX_DATA;
    }
    else if (rx_state == RX_LENGTH) {
        uint8_t available = reg_ptr < REGISTER_LENGTH ? REGISTER_LENGTH - reg_ptr : 0;
        read_left = value < available ? value : available;
        rx_state = RX_DATA;
    }
    else if (rx_state == RX_DATA && !read_mode && reg_ptr < REGISTER_LENGTH) {
        registers[reg_ptr++] = value;
    }
    else if (rx_state == RX_CUSTOM) {
        ON_CUSTOM_CMD_BYTE(value);
    }
}

int main(void) {
    SystemInit();
    funGpioInitAll();

    // Use GPIO open-drain for SDA; the master drives SCL.
    DIGITAL_WRITE(SDA_PIN, 1);
    PIN_OPENDRAIN_MODE(SDA_PIN);
    PIN_INPUT_MODE(SCL_PIN);

    uint8_t previous_scl = DIGITAL_READ(SCL_PIN);
    uint8_t previous_sda = DIGITAL_READ(SDA_PIN);

    while (1) {
        uint8_t scl = DIGITAL_READ(SCL_PIN);
        uint8_t sda = DIGITAL_READ(SDA_PIN);

        if (scl && previous_sda && !sda) {
            // START: begin receiving the slave address byte.
            bus_state = RX_BITS;
            receiving_address = 1;
            bit_count = 0;
            shift_byte = 0;
        }
        else if (scl && !previous_sda && sda) {
            // STOP: release SDA and reset protocol state for the next transaction.
            bus_state = BUS_IDLE;
            rx_state = RX_MAGIC;
            read_mode = 0;
            read_left = 0;
            DIGITAL_WRITE(SDA_PIN, 1);
        }
        else if (!previous_scl && scl) {
            // On SCL rising edges, sample received bits and master ACKs.
            // RX_BITS means the master is sending the address or a command byte.
            if (bus_state == RX_BITS) {
                shift_byte = (shift_byte << 1) | sda;

                if (++bit_count == 8) {
                    bit_count = 0;
                    if (receiving_address) {
                        receiving_address = 0;
                        ack_value = (shift_byte >> 1) == SLAVE_ADDRESS;

                        if (ack_value) {
                            ack_next_state = (shift_byte & 1) ? TX_BITS : RX_BITS;
                            if (!(shift_byte & 1)) {
                                rx_state = RX_MAGIC;
                                read_mode = 0;
                            }
                        }
                        else {
                            ack_next_state = BUS_IGNORE;
                        }
                    }
                    else {
                        receive_command_byte(shift_byte);
                        ack_value = 1;
                        ack_next_state = RX_BITS;
                    }
                    shift_byte = 0;
                    bus_state = ACK_PREP;
                }
            }
            // ACK_BIT means the ninth clock is sampling our ACK or NACK.
            else if (bus_state == ACK_BIT) {
                ack_clocked = 1;
            }
            // TX_BITS means the master is clocking out one of our data bits.
            else if (bus_state == TX_BITS) {
                if (bit_count < 8) bit_count++;
            }
            // MASTER_ACK means the master is acknowledging the byte we sent.
            else if (bus_state == MASTER_ACK) {
                master_acked = !sda;
            }
        }
        else if (previous_scl && !scl) {
            // On SCL falling edges, drive slave ACKs and outgoing data bits.
            // ACK_PREP drives SDA for the ninth clock after a received byte.
            if (bus_state == ACK_PREP) {
                if (ack_value) DIGITAL_WRITE(SDA_PIN, 0);
                else DIGITAL_WRITE(SDA_PIN, 1);
                ack_clocked = 0;
                bus_state = ACK_BIT;
            }
            // ACK_BIT completes the ninth clock and advances to the next phase.
            else if (bus_state == ACK_BIT && ack_clocked) {
                DIGITAL_WRITE(SDA_PIN, 1);
                if (ack_next_state == TX_BITS) load_tx_byte();
                else bus_state = ack_next_state;
            }
            // TX_BITS sets the next data bit while SCL is low.
            else if (bus_state == TX_BITS) {
                if (bit_count == 8) {
                    DIGITAL_WRITE(SDA_PIN, 1);
                    bus_state = MASTER_ACK;
                }
                else {
                    send_tx_bit();
                }
            }
            // MASTER_ACK either starts the next byte or ends transmission.
            else if (bus_state == MASTER_ACK) {
                if (master_acked) load_tx_byte();
                else {
                    bus_state = BUS_IGNORE;
                    DIGITAL_WRITE(SDA_PIN, 1);
                }
            }
        }

        previous_scl = scl;
        previous_sda = sda;
    }
}
