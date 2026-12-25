all : flash

TARGET_MCU:=CH32V003
TARGET:=sensors-i2c

ADDITIONAL_C_FILES+= ../../../Mess-libs/i2c/lib_i2c.c

include ../../../ch32fun/ch32fun/ch32fun.mk

fl : cv_flash
clean : cv_clean
