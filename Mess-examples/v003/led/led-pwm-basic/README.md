# CH32V003 LED double blink

This example uses TIM2 interrupts to flash an LED connected to PD4 twice,
with 50 ms between flashes, then waits one second and repeats. The example
assumes an active-high LED connection from PD4 through a current-limiting
resistor to ground.

Build and flash with `make fl` from this directory.
