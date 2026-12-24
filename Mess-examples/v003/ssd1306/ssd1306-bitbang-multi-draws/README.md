# SSD1306 bitbang multi draws

Shows four demos on separate SSD1306 displays with the same I²C address. The
displays share PD6 as SCL and use separate SDA pins: PD4 (loading bar), PD3
(menu), PD5 (plot), and PC0 (polygon). Each SDA bus needs its own pull-up.

Build and flash with `make fl` from this directory.
