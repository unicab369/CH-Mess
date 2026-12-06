# CH32V003 rotary encoder

This example reads a quadrature rotary encoder using `fun_encoder` and prints
the relative position and counter direction over the debug serial output.

| Encoder signal | CH32V003F4P6 pin | Timer input |
| --- | --- | --- |
| A / CLK | PD4 (package pin 1) | TIM2_CH1/ETR |
| B / DT | PD3 (package pin 20) | TIM2_CH2 |
| Common | GND | — |

Connect the encoder's common pin to GND. Build and flash from this directory
with `make fl`. The reported counter direction may depend on the encoder's
orientation and wiring. Set `encoder.wrap_at_limit` to `0` to stop at the
signed position limits, or any nonzero value to wrap between them.
