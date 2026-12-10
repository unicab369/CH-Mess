# CH32V003 PWM LED dimming

This example uses TIM2_CH1 on PD4 to fade an LED up and down. TIM2 generates
the 1 kHz PWM signal in hardware; the main loop changes its duty cycle every
10 ms.

Connect PD4 through a current-limiting resistor to the LED, then to GND. This
assumes the LED is active high. Build and flash with `make fl` from this folder.
