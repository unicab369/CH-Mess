# CH32V003 two-axis joystick

This example reads the joystick's two analog axis outputs and prints their ADC
values over the debug serial output.

| Joystick signal | CH32V003F4P6 pin | ADC channel |
| --- | --- | --- |
| X / VRx | PA2 (package pin 6) | ADC channel 0 |
| Y / VRy | PA1 (package pin 5) | ADC channel 1 |
| VCC | 3.3 V | — |
| GND | GND | — |

Connect the joystick's **VRx** and **VRy** outputs to PA2 and PA1 respectively.
Build and flash from this directory with `make fl`.
