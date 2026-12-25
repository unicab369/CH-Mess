#include <stdint.h>
#include <stdio.h>
#include "ch32fun.h"

#define I2C_DELAY(x) ADD_N_NOPS(x*10)
#include "../../../../Mess-libs/i2c/lib_i2c_bitbang.h"

#define I2C_SCL PC2
#define I2C_SDA PC1

static uint8_t bh1750_address;
static uint8_t sht3x_address;

static void read_bh1750(void) {
	uint8_t power_on = 0x01;
	uint8_t command = 0x20; // One-time high-resolution measurement.
	uint8_t data[2];
	if (!bh1750_address) {
		printf("BH1750 address not found\n");
		return;
	}
	if (i2c_bb_write(bh1750_address, &power_on, 1, I2C_SCL, I2C_SDA) ||
		i2c_bb_write(bh1750_address, &command, 1, I2C_SCL, I2C_SDA)) {
		printf("BH1750 command failed at 0x%02X\n", bh1750_address);
		return;
	}

	Delay_Ms(180);
	if (i2c_bb_read(bh1750_address, data, 2, I2C_SCL, I2C_SDA)) {
		printf("BH1750 read failed\n");
		return;
	}
	// Combine the two data bytes into the sensor's 16-bit light reading.
	uint16_t raw_lux = ((uint16_t)data[0] << 8) | data[1];
	// Convert to tenths of a lux: the BH1750 reading is scaled by 1.2 per lux.
	uint16_t lux_tenths = ((uint32_t)raw_lux * 10) / 12;
	printf("BH1750: %u.%u lx\n", lux_tenths / 10, lux_tenths % 10);
}

static void read_sht3x(void) {
	uint8_t command[] = { 0x24, 0x00 }; // Single-shot, high repeatability, no clock stretching.
	uint8_t data[6];
	if (!sht3x_address) {
		printf("SHT3x address not found\n");
		return;
	}

	if (i2c_bb_write(sht3x_address, command, sizeof(command), I2C_SCL, I2C_SDA)) {
		printf("SHT3x measurement command failed at 0x%02X\n", sht3x_address);
		return;
	}
	Delay_Ms(20);
	if (i2c_bb_read(sht3x_address, data, sizeof(data), I2C_SCL, I2C_SDA)) {
		printf("SHT3x read failed at 0x%02X\n", sht3x_address);
		return;
	}

	uint16_t raw_temp = ((uint16_t)data[0] << 8) | data[1];
	uint16_t raw_humidity = ((uint16_t)data[3] << 8) | data[4];
	// Store Fahrenheit in hundredths, using the SHT3x conversion without floating point.
	int32_t temp_f_hundredths = -4900 + (int32_t)(((uint32_t)31500 * raw_temp) / 65535);
	// Store relative humidity in hundredths of a percent.
	uint16_t humidity_hundredths = ((uint32_t)10000 * raw_humidity) / 65535;

	// Split each hundredths value into its whole and fractional parts for printing.
	printf("SHT3X: %ld.%02ld F, %u.%02u%% RH\n",
		(long)(temp_f_hundredths / 100),
		(long)(temp_f_hundredths < 0 ? -(temp_f_hundredths % 100) : temp_f_hundredths % 100),
		(unsigned)(humidity_hundredths / 100),
		(unsigned)(humidity_hundredths % 100));
}

int main(void) {
	SystemInit();
	funGpioInitAll();
	i2c_bb_setup(I2C_SCL, I2C_SDA);

	for (uint8_t address = 0x08; address < 0x78; ++address) {
		if (!i2c_bb_probe(address, I2C_SCL, I2C_SDA)) continue;
		printf("I2C device: 0x%02X\n", address);
		if (address == 0x23 || address == 0x5C) bh1750_address = address;
		if (address == 0x44 || address == 0x45) sht3x_address = address;
	}

	for (;;) {
		read_bh1750();
		read_sht3x();
		printf("\n");
		Delay_Ms(1000);
	}
}
