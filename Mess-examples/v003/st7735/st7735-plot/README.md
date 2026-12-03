# CH32V003 ST7735 plot

This example draws x and y axes with tick marks and plots a sine-wave-shaped
sample series on a 160×80 ST7735 display. It uses line drawing to connect the
samples. `PlotLayout` stores the x/y origin, maximum x/y data values, and tick
intervals. Its y origin is measured upward from the display's bottom edge.
`plot_setup()` uses that layout to size the plot and draw its axes and tick marks.
The x label is right-aligned above the x-axis, and the y label is rotated 90°
at the top of the y-axis.

| ST7735 module | CH32V003 |
| --- | --- |
| SCL / SCK | PC5 |
| SDA / MOSI | PC6 |
| CS | PA1 |
| DC / A0 | PD4 |
| RES / RESET | PA2 |
| MISO / SDO | Not used |
| LED / BL | 3.3 V (or board's backlight supply) |
| VCC | 3.3 V |
| GND | GND |

Build and flash from this directory with `make flash`.
