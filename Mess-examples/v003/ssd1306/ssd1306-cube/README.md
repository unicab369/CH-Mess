# CH32V003 SSD1306 rotating cube

This example draws a wireframe cube centered on the display and rotates it around all three axes.
It uses fixed-point rotation and `ssd1306_render_line()` to draw the cube's twelve edges.
Every 32 frames, it prints separate average SysTick counts for rendering into the framebuffer
and transferring the frame to the OLED.

Build and flash from this directory with `make flash`.
