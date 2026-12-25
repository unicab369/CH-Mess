/*
 * Single-File-Header for SSD1306 emulated I2C interface
 * 02-12-2025 cnlohr
 * 12-23-2026 unithecat mod
 * Note: handwritten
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
	DIGITAL_WRITE(scl, 1);
	PIN_PUSHPULL_MODE(sda);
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
		// it only works with if/else statement why?
		if (data & 0x80) DIGITAL_WRITE(sda, 1);
		else DIGITAL_WRITE(sda, 0);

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

unsigned char i2c_bb_probe(unsigned char address, int scl, int sda) {
	i2c_bb_sendstart(scl, sda);
	unsigned char failed = i2c_bb_sendbyte(address << 1, scl, sda);
	i2c_bb_sendstop(scl, sda);
	return !failed;
}

// Returns 0 when every byte is acknowledged, or nonzero on a NACK.
unsigned char i2c_bb_write(unsigned char address, const unsigned char *data, unsigned char length, int scl, int sda) {
	i2c_bb_sendstart(scl, sda);
	// Shift the 7-bit address left and send a write bit (0).
	if (i2c_bb_sendbyte(address << 1, scl, sda)) {
		// Stop the transaction if the device does not acknowledge its address.
		i2c_bb_sendstop(scl, sda);
		return 1;
	}

	// Send each payload byte; stop early if the device NACKs one.
	for (unsigned char i = 0; i < length; ++i) {
		if (i2c_bb_sendbyte(data[i], scl, sda)) {
			i2c_bb_sendstop(scl, sda);
			return 1;
		}
	}

	i2c_bb_sendstop(scl, sda);
	return 0;
}

// Read one byte; acknowledge is nonzero to ACK, zero to NACK the final byte.
unsigned char i2c_bb_readbyte(int scl, int sda, unsigned char acknowledge) {
	unsigned char data = 0;
	PIN_PULLUP_MODE(sda);
	DIGITAL_WRITE(sda, 1);

	for (unsigned char bit = 0; bit < 8; ++bit) {
		I2C_DELAY(1);
		DIGITAL_WRITE(scl, 1);
		I2C_DELAY(1);
		data = (data << 1) | DIGITAL_READ(sda);
		DIGITAL_WRITE(scl, 0);
	}

	PIN_PUSHPULL_MODE(sda);
	DIGITAL_WRITE(sda, acknowledge ? 0 : 1);
	I2C_DELAY(1);
	DIGITAL_WRITE(scl, 1);
	I2C_DELAY(1);
	DIGITAL_WRITE(scl, 0);
	DIGITAL_WRITE(sda, 1);
	return data;
}

unsigned char i2c_bb_read(unsigned char address, unsigned char *data, unsigned char length, int scl, int sda) {
	i2c_bb_sendstart(scl, sda);
	if (i2c_bb_sendbyte((address << 1) | 1, scl, sda)) {
		i2c_bb_sendstop(scl, sda);
		return 1;
	}

	for (unsigned char i = 0; i < length; ++i)
		data[i] = i2c_bb_readbyte(scl, sda, i + 1 < length);

	i2c_bb_sendstop(scl, sda);
	return 0;
}
