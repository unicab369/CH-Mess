# CH32V003 pin reference

| Device | Signal | CH32V003 pin |
| --- | --- | --- |
| SD card | CS | PD2 |
| ST7735 display | CS | PD0 |
| ST7735 display | D/C | PC3 |
| ST7735 display | RESET | PC4 |
| Joystick | X / VRx (ADC0) | PA2 |
| Joystick | Y / VRy (ADC1) | PA1 |
| Rotary encoder | A / CLK (TIM2_CH1/ETR) | PD4 |
| Rotary encoder | B / DT (TIM2_CH2) | PD3 |
| SSD1306 display | SDA | PC1 |
| SSD1306 display | SCL | PC2 |

## CH32V003F4P6 package pin layout

The F4P6 is the 20-pin TSSOP package. This top-view layout assumes the pin-1
mark/notch is at the top:

```text
                              ┌───────┐
 PD4 / *ENC-A           1 ────┤       ├──── 20  PD3 / *ENC-B
 PD5 / UTX              2 -───┤       ├──── 19  PD2 / *SD CS
 PD6 / URX              3 -───┤       ├──── 18  PD1 / SWIO
 PD7 / NRST             4 ────┤       ├──── 17  PC7 / MISO
 PA1 / OSCI / *JOY-Y    5 ────┤       ├──── 16  PC6 / MOSI
 PA2 / OSCO / *JOY-X    6 ────┤       ├──── 15  PC5 / SCK
 VSS / GND              7 ────┤       ├──── 14  PC4 / *ST RST
 PD0 / *ST CS           8 ────┤       ├──── 13  PC3 / *ST DC
 VDD / 3V3              9 ────┤       ├──── 12  PC2 / SCL
 PC0 /                 10 ────┤       ├──── 11  PC1 / SDA
                              └───────┘
```

see the [CH32V003 datasheet pinout](https://ch32-riscv-ug.github.io/CH32V003/datasheet_en/CH32V003DS0.PDF#page=12).

http://nic.vajn.icu/PDF/WCH-IC/RISC-V/CH32V003_RM.pdf
