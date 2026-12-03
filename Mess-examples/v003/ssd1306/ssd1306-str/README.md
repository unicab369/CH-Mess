# CH32V003 SSD1306 image and string benchmark

Times framebuffer updates with `render_str()` using the 5×7 and 8×8 fonts.
It benchmarks `render_str_scaled()` at 2× with both fonts using eight characters.
It also times `render_str_line()` followed by `ssd1306_displayArea()`.
It benchmarks rendering a 32×32 bitmap with `ssd1306_render_image()`.
`render_str_line()` copies up to 25 five-column glyphs into one framebuffer
page without sending them. The area transfer sends 125 bytes over I2C.

The display shows the text samples and the 32×32 bitmap.
Build and flash from this directory with `make flash`.
