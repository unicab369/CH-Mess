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

// #define SDA_RELEASE(pin) { funPinMode( pin, GPIO_CFGLR_IN_PUPD ); DIGITAL_WRITE( pin, 1 ); }
// #define SDA_IN(pin)   funDigitalRead( pin );
// #define SDA_DRIVE(pin) { DIGITAL_WRITE( pin, 1 ); funPinMode( pin, GPIO_CFGLR_OUT_10Mhz_PP ); }

#ifndef I2CSPEEDBASE
#define I2CSPEEDBASE 1
#endif

#ifndef I2CDELAY_FUNC
#define I2CDELAY_FUNC(x) ADD_N_NOPS(x*1)
#endif

static void i2c_bb_sendstart(int scl, int sda) {
	I2CDELAY_FUNC(I2CSPEEDBASE); DIGITAL_WRITE(scl, 1);
	I2CDELAY_FUNC(I2CSPEEDBASE); DIGITAL_WRITE(sda, 0);
	I2CDELAY_FUNC(I2CSPEEDBASE); DIGITAL_WRITE(scl, 0);
	I2CDELAY_FUNC(I2CSPEEDBASE);
}

void i2c_bb_sendstop(int scl, int sda) {
	I2CDELAY_FUNC(I2CSPEEDBASE); DIGITAL_WRITE(sda, 0);
	I2CDELAY_FUNC(I2CSPEEDBASE); DIGITAL_WRITE(scl, 0);
	I2CDELAY_FUNC(I2CSPEEDBASE); DIGITAL_WRITE(scl, 1);
	I2CDELAY_FUNC(I2CSPEEDBASE); DIGITAL_WRITE(sda, 1);
	I2CDELAY_FUNC(I2CSPEEDBASE);
}

//Return nonzero on failure.
unsigned char i2c_bb_sendbyte(unsigned char data, int scl, int sda) {
	unsigned int i;

	for( i = 0; i < 8; i++ ) {
		I2CDELAY_FUNC(I2CSPEEDBASE);
		DIGITAL_WRITE(sda, data & 0x80);
		data<<=1;
		I2CDELAY_FUNC(I2CSPEEDBASE);
		DIGITAL_WRITE(scl, 1);
		I2CDELAY_FUNC(2 * I2CSPEEDBASE);
		DIGITAL_WRITE(scl, 0);
	}

	//Immediately after sending last bit, open up DDDR for control.
	I2CDELAY_FUNC(I2CSPEEDBASE);
	DIGITAL_WRITE(sda, 1);
	// SDA_RELEASE(sda)
	PIN_PULLUP_MODE(sda);
	DIGITAL_WRITE(sda, 1);

	I2CDELAY_FUNC(I2CSPEEDBASE);
	DIGITAL_WRITE(scl, 1);

	I2CDELAY_FUNC(I2CSPEEDBASE);
	i = DIGITAL_READ(sda);
	// i = SDA_IN(sda);
	I2CDELAY_FUNC(I2CSPEEDBASE);
	DIGITAL_WRITE(scl, 0);
	I2CDELAY_FUNC(I2CSPEEDBASE);

	// SDA_DRIVE(sda);
	DIGITAL_WRITE(sda, 1);
	PIN_PUSHPULL_MODE(sda);
	DIGITAL_WRITE(sda, 1);
	// funPinMode( sda, GPIO_CFGLR_OUT_10Mhz_PP );
	PIN_PUSHPULL_MODE(sda);
	I2CDELAY_FUNC(I2CSPEEDBASE);
	return !!i;
}
