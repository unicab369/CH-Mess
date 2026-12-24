/*
 * Single-File-Header for SSD1306 emulated I2C interface
 * 02-12-2025 cnlohr
 * 12-23-2026 unithecat mod
 */

#ifndef DIGITAL_WRITE
#define DIGITAL_WRITE(pin, value) funDigitalWrite((pin), (value))
#endif

#ifndef DIGITAL_READ
#define DIGITAL_READ(pin) funDigitalRead((pin))
#endif

#ifndef PIN_PULLUP_MODE
#define PIN_PULLUP_MODE(pin) funPinMode(pin, GPIO_CFGLR_IN_PUPD)
#endif

#ifndef PIN_PUSHPULL_MODE
#define PIN_PUSHPULL_MODE(pin) funPinMode(pin, GPIO_CFGLR_OUT_10Mhz_PP)
#endif

#ifndef I2C_DELAY
#define I2C_DELAY(x) ADD_N_NOPS(x*1)
#endif

void i2c_bb_setup(int scl, int sda) {
	PIN_PUSHPULL_MODE(scl);
	PIN_PUSHPULL_MODE(sda);
	DIGITAL_WRITE(scl, 1);
	DIGITAL_WRITE(sda, 1);
}

static void i2c_bb_sendstart(int scl, int sda) {
	I2C_DELAY(1); DIGITAL_WRITE(scl, 1);
	I2C_DELAY(1); DIGITAL_WRITE(sda, 0);
	I2C_DELAY(1); DIGITAL_WRITE(scl, 0);
	I2C_DELAY(1);
}

static void i2c_bb_sendstop(int scl, int sda) {
	I2C_DELAY(1); DIGITAL_WRITE(sda, 0);
	I2C_DELAY(1); DIGITAL_WRITE(scl, 0);
	I2C_DELAY(1); DIGITAL_WRITE(scl, 1);
	I2C_DELAY(1); DIGITAL_WRITE(sda, 1);
	I2C_DELAY(1);
}

//Return nonzero on failure.
unsigned char i2c_bb_sendbyte(unsigned char data, int scl, int sda) {
	unsigned int i;

	for( i = 0; i < 8; i++ ) {
		I2C_DELAY(1);
		DIGITAL_WRITE(sda, data & 0x80);
		data<<=1;
		I2C_DELAY(1);
		DIGITAL_WRITE(scl, 1);
		I2C_DELAY(2);
		DIGITAL_WRITE(scl, 0);
	}

	//Immediately after sending last bit, open up DDDR for control.
	I2C_DELAY(1);
	DIGITAL_WRITE(sda, 1);
	PIN_PULLUP_MODE(sda);
	DIGITAL_WRITE(sda, 1);
	I2C_DELAY(1);
	DIGITAL_WRITE(scl, 1);

	I2C_DELAY(1);
	i = DIGITAL_READ(sda);
	I2C_DELAY(1);
	DIGITAL_WRITE(scl, 0);

	I2C_DELAY(1);
	DIGITAL_WRITE(sda, 1);
	PIN_PUSHPULL_MODE(sda);
	DIGITAL_WRITE(sda, 1);
	PIN_PUSHPULL_MODE(sda);
	I2C_DELAY(1);
	return !!i;
}

uint8_t i2c_bb_send_data(uint8_t address, int scl, int sda, uint8_t *data, int length) {
	i2c_bb_sendstart(scl, sda);
	uint8_t failed = i2c_bb_sendbyte(address << 1, scl, sda);

	for (int i = 0; i < length; ++i)
		failed |= i2c_bb_sendbyte(data[i], scl, sda);
	i2c_bb_sendstop(scl, sda);
	return failed;
}
