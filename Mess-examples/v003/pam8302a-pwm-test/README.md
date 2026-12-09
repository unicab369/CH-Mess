# CH32V003 PWM melody with PAM8302A

TIM1_CH1 makes a square wave on PD2 for each note of a repeating melody.
A resistor divider lowers the 3.3 V signal before the amplifier input.
This wiring is for a PAM8302A breakout with **A+**, **A−**, **SD**, and
onboard input coupling capacitors, such as the Adafruit board.

| Connection | Wire to |
| --- | --- |
| CH32V003 PD2 / TIM1_CH1 | 47 kΩ resistor, then PAM8302A A+ |
| PAM8302A A+ | 2.2 kΩ resistor to GND |
| PAM8302A A+ | 100 nF capacitor to GND |
| PAM8302A A− | GND |
| CH32V003 GND | PAM8302A GND |
| PAM8302A VIN | 3.3 V or a supply within the board rating |
| PAM8302A SD | High, if exposed, to enable the amplifier |
| Speaker | PAM8302A OUT+ and OUT− |

The divider resistors and 100 nF capacitor meet at A+. The capacitor softens
the square wave's high-frequency harmonics, which can sound squeaky. The
breakout's onboard input capacitors provide DC blocking; do not add the
earlier 0.1 µF series capacitor. Start with the board's volume
potentiometer low and increase it gradually. The speaker connects only
between OUT+ and OUT−.

Set `TONE_VOLUME_PERCENT` near the top of `pam8302a-pwm-test.c` to adjust
volume in code: `0` mutes, `50` is the loudest setting, and smaller values
make narrower pulses. The note frequencies stay the same, but lower settings
also add harmonics and change the tone's character. Keep the resistor divider
and 100 nF capacitor connected. A setting of `50` gives the cleanest square
wave; use the board's volume potentiometer for a quieter sound when available.

Build with `make` and flash with `make fl`.
