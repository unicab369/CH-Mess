# CH32V003 ST7735 plot

This example draws x and y axes with tick marks and plots a sine-wave-shaped
sample series on a 160×80 ST7735 display. `PlotLayout` stores the x/y origin,
maximum x/y data values, tick intervals, labels, and plot style flags. Set
`config` to `TFT_PLOT_LINES`, `TFT_PLOT_POINTS`, or both. Its y origin is
measured upward from the display's bottom edge. `tft_draw_plot_layout()` sets the
text background color and draws the axes and tick marks. `tft_draw_plot_value()`
draws a uniformly spaced series, and
`tft_draw_plot_points()` overlays explicit x/y points in another color. The example
uses `tft_push_point()` to maintain a circular point buffer and redraws the plot
as new points arrive.
The x label is right-aligned above the x-axis, and the y label is rotated 90°
at the top of the y-axis.

| ST7735 module | CH32V003 |
| --- | --- |
| SCL / SCK | PC5 |
| SDA / MOSI | PC6 |
| CS | PD0 |
| DC / A0 | PA1 |
| RES / RESET | PA2 |
| MISO / SDO | Not used |
| LED / BL | 3.3 V (or board's backlight supply) |
| VCC | 3.3 V |
| GND | GND |

Build and flash from this directory with `make flash`.
