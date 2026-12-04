// modified from https://github.com/adafruit/Adafruit-GFX-Library

#include "ch32fun.h"
#include "../word_font.h"

#ifndef DIFF
#define DIFF(a, b)      ((a > b) ? (a - b) : (b - a))
#endif

#ifndef MIN
#define MIN(a, b)       ((a) < (b) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a, b)       ((a) > (b) ? (a) : (b))
#endif

#ifndef SWAP_16
#define SWAP_16(a, b)   { int16_t temp = a; a = b; b = temp; }
#endif

typedef struct {
	int16_t x;
	int16_t y;
} point16_t;

typedef struct {
    const font_t *font;
    uint16_t text_color;
    uint16_t bg_color;
    rotate_t rotate;
} textStyle_t;

//###########################################
//# INTERFACES
//###########################################

extern uint8_t TFT_WIDTH;
extern uint8_t TFT_HEIGHT;

void TFT_CS_LOW();
void TFT_CS_HIGH();

void TFT_SEND_PIXEL(uint16_t color);
void TFT_SET_WINDOW(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);

//###########################################
//# BASE METHODS
//###########################################

static uint16_t TFT_BG_COLOR = 0x0000u;

static inline void tft_render_area(
    int16_t x, int16_t y, uint16_t width, uint16_t height, uint16_t color
) {
    TFT_SET_WINDOW(x, y, x + width - 1, y + height - 1);
    for (uint32_t i = 0; i < (uint32_t)width * height; i++)
        TFT_SEND_PIXEL(color);
}

static inline void tft_set_background(uint16_t color) {
	TFT_BG_COLOR = color;
}

//# draw text in the selected orientation
void tft_render_str(
    const char *str, const textStyle_t *style,
    uint8_t x, uint8_t y
) {
    const font_t *font = style ? style->font : NULL;
    if (!str || !font || !font->width || !font->height) return;

    rotate_t orientation = style->rotate;
    uint8_t glyph_bytes = (font->row_major) ? font->height : font->width;
    uint8_t rotated = (orientation == ROTATE_90) || (orientation == ROTATE_270);
    uint8_t output_width = rotated ? font->height : font->width;
    uint8_t output_height = rotated ? font->width : font->height;
    uint16_t cursor = 0;

    while (*str) {
        uint8_t c = (uint8_t)*str++;
        if (c < 32 || c > 126) c = '.';
        const unsigned char *glyph = font->data + (uint16_t)(c - 32) * glyph_bytes;
        uint16_t char_x = x, char_y = y;

        if (rotated) char_y += cursor;
        else char_x += cursor;

        TFT_SET_WINDOW(char_x, char_y, char_x + output_width - 1,
                                    char_y + output_height - 1);

        for (uint8_t output_y = 0; output_y < output_height; ++output_y) {
            for (uint8_t output_x = 0; output_x < output_width; ++output_x) {
                uint8_t glyph_x, glyph_y;
                uint8_t row, mask;

                switch (orientation) {
                    case ROTATE_90:
                        glyph_x = output_y;
                        glyph_y = font->height - 1 - output_x;
                        break;
                    case ROTATE_180:
                        glyph_x = font->width - 1 - output_x;
                        glyph_y = font->height - 1 - output_y;
                        break;
                    case ROTATE_270:
                        glyph_x = font->width - 1 - output_y;
                        glyph_y = output_x;
                        break;
                    default:
                        glyph_x = output_x;
                        glyph_y = output_y;
                        break;
                }

                if (font->row_major) {
                    row = glyph[glyph_y];
                    mask = (uint8_t)(0b10000000 >> glyph_x);
                } else {
                    row = glyph[glyph_x];
                    mask = (uint8_t)(1 << glyph_y);
                }
                TFT_SEND_PIXEL((row & mask) ? style->text_color : style->bg_color);
            }
        }

        cursor += font->width + font->spacing;
    }
}

// Backward-compatible name for string rendering.
void tft_draw_str(
    const char *str, const textStyle_t *style,
    uint8_t x, uint8_t y
) {
    TFT_CS_LOW();
    tft_render_str(str, style, x, y);
    TFT_CS_HIGH();
}

void tft_render_aligned_str(
    const char *str, const textStyle_t *style,
    uint16_t x, uint16_t y, uint16_t area_width,
    align_t align
) {
    const font_t *font = style ? style->font : NULL;
    if (!str || !font || !font->width || !font->height) return;

    // Measure the text in pixels, including spacing between characters.
    uint32_t text_width;
    if (style->rotate == ROTATE_90 || style->rotate == ROTATE_270) {
        text_width = font->height;
    } else {
        text_width = 0;
        for (const char *c = str; *c; ++c)
            text_width += font->width + font->spacing;
        if (text_width) text_width -= font->spacing;
    }
    // Skip text that cannot fit inside the alignment area.
    if (text_width > area_width) return;

    // Offset x to center or right-align the text within the area.
    uint16_t remaining_width = area_width - text_width;
    if (align == ALIGN_CENTER)
        x += remaining_width >> 1; // divide 2
    else if (align == ALIGN_RIGHT)
        x += remaining_width;

    // String rendering takes 8-bit coordinates.
    if (x > 255 || y > 255) return;
    tft_render_str(str, style, x, y);
}

void tft_draw_aligned_str(
    const char *str, const textStyle_t *style,
    uint16_t x, uint16_t y, uint16_t area_width,
    align_t align
) {
    TFT_CS_LOW();
    tft_render_aligned_str(str, style, x, y, area_width, align);
    TFT_CS_HIGH();
}

//! draw filled_rect
void tft_draw_rect_fill(
    uint16_t x, uint16_t y,
    uint16_t width, uint16_t height, uint16_t color
) {
    TFT_CS_LOW();
    tft_render_area(x, y, width, height, color);
    TFT_CS_HIGH();
}

//! render vertical line
void tft_render_vLine(int16_t x, int16_t y, int16_t len, uint16_t color) {
    tft_render_area(x, y, 1, len, color);
}

void tft_draw_vLine(int16_t x, int16_t y, int16_t len, uint16_t color) {
	TFT_CS_LOW();
	tft_render_vLine(x, y, len, color);
	TFT_CS_HIGH();
}

//! render horizontal line
static void tft_render_hLine(int16_t x, int16_t y, int16_t len, uint16_t color) {
    tft_render_area(x, y, len, 1, color);
}

void tft_draw_hLine(int16_t x, int16_t y, int16_t len, uint16_t color) {
	TFT_CS_LOW();
	tft_render_hLine(x, y, len, color);
	TFT_CS_HIGH();
}

//! render pixel
static inline void tft_render_pixel(uint16_t x, uint16_t y, uint16_t color) {
    TFT_SET_WINDOW(x, y, x, y);
    TFT_SEND_PIXEL(color);
}

void tft_draw_pixel(uint16_t x, uint16_t y, uint16_t color) {
    TFT_CS_LOW();
    tft_render_pixel(x, y, color);
    TFT_CS_HIGH();
}

//###########################################
//# OTHER METHODS
//###########################################

//! render line (use bresenham algorithm)
void tft_render_line(
    int16_t x0, int16_t y0,
    int16_t x1, int16_t y1, uint16_t color, uint8_t thickness
) {
    uint8_t steep = DIFF(y1, y0) > DIFF(x1, x0);
    if (steep) {
        SWAP_16(x0, y0);
        SWAP_16(x1, y1);
    }
    if (x0 > x1) {
        SWAP_16(x0, x1);
        SWAP_16(y0, y1);
    }

    int16_t dx   = x1 - x0;
    int16_t dy   = DIFF(y1, y0);
    int16_t err  = dx >> 1;
    int16_t step = (y0 < y1) ? 1 : -1;
    int16_t half_thickness = thickness >> 1;

    for (; x0 <= x1; x0++) {
        for (int16_t w = -half_thickness; w <= half_thickness; w++) {
            if (steep) {
                TFT_SET_WINDOW(y0 + w, x0, y0 + w, x0);
            } else {
                TFT_SET_WINDOW(x0, y0 + w, x0, y0 + w);
            }
            TFT_SEND_PIXEL(color);
        }
        err -= dy;
        if (err < 0) {
            err += dx;
            y0 += step;
        }
    }
}

void tft_draw_line(
    int16_t x0, int16_t y0, int16_t x1, int16_t y1,
    uint16_t color, uint8_t thickness
) {
    TFT_CS_LOW();

    if (x0 == x1) {
        if (y0 > y1) SWAP_16(y0, y1);
        uint16_t line_width = MIN(thickness, TFT_WIDTH);
        tft_render_area(x0, y0, line_width, y1 - y0 + 1, color);
    } else if (y0 == y1) {
        if (x0 > x1) SWAP_16(x0, x1);
        uint16_t line_width = MIN(x1 - x0 + 1, TFT_WIDTH);
        tft_render_area(x0, y0, line_width, thickness, color);
    } else {
        tft_render_line(x0, y0, x1, y1, color, thickness);
    }
    TFT_CS_HIGH();
}

void tft_draw_rect(
    uint16_t x, uint16_t y,
    uint16_t width, uint16_t height, uint16_t color
) {
    if (width == 0 || height == 0) return;
    width = MIN(width, TFT_WIDTH);

    TFT_CS_LOW();
    tft_render_area(x, y, width, 1, color);
    tft_render_area(x, y + height - 1, width, 1, color);
    tft_render_area(x, y, 1, height, color);
    tft_render_area(x + width - 1, y, 1, height, color);
    TFT_CS_HIGH();
}

// Render a thick rectangle border without changing the CS state.
void tft_render_rect_thick(
    uint16_t x, uint16_t y,
    uint16_t width, uint16_t height,
    uint16_t color, uint8_t thickness
) {
    if (!width || !height || !thickness) return;

    // Cap the border so it cannot exceed half the rectangle's smaller side.
    thickness = MIN(thickness, (MIN(width, height) + 1) / 2);

    // The border covers the whole rectangle when either inner dimension is gone.
    if (2 * thickness >= width || 2 * thickness >= height) {
        tft_render_area(x, y, width, height, color);
        return;
    }

    // The side borders cover only the rows between the top and bottom bands.
    uint16_t middle_height = height - 2 * thickness;

    // Draw the top and bottom border band.
    tft_render_area(x, y, width, thickness, color);
    tft_render_area(x, y + height - thickness, width, thickness, color);
    // Draw the left and right borders between the horizontal bands.
    tft_render_area(x, y + thickness, thickness, middle_height, color);
    tft_render_area(x + width - thickness, y + thickness, thickness, middle_height, color);
}

// Draw a thick rectangle border; x, y, width, and height must stay on-screen.
void tft_draw_rect_thick(
    uint16_t x, uint16_t y,
    uint16_t width, uint16_t height,
    uint16_t color, uint8_t thickness
) {
    if (!width || !height || !thickness) return;

    TFT_CS_LOW();
    tft_render_rect_thick(x, y, width, height, color, thickness);
    TFT_CS_HIGH();
}

//# draw polygon
void tft_draw_poly(
    const point16_t* vertices, uint16_t num_vertices,
    uint16_t color, uint8_t thickness
) {
    if (num_vertices < 3) return; // A polygon must have at least 3 vertices

    for (uint16_t i = 0; i < num_vertices; i++) {
        point16_t p0 = vertices[i];
        point16_t p1 = vertices[(i + 1) % num_vertices]; // Wrap around to connect last vertex to first
        tft_draw_line(p0.x, p0.y, p1.x, p1.y, color, thickness);
    }
}

//# fill polygon
static void tft_draw_poly_fill(
    const point16_t* vertices, uint16_t num_vertices,
    uint16_t fill_color
) {
    if (num_vertices < 3) return;  // A polygon must have at least 3 vertices

    // Find the bounding box of the polygon
    int16_t min_y = vertices[0].y;
    int16_t max_y = vertices[0].y;

    for (uint16_t i = 1; i < num_vertices; i++) {
        min_y = MIN(min_y, vertices[i].y);
        max_y = MAX(max_y, vertices[i].y);
    }

    TFT_CS_LOW();

    // Scan through each row of the polygon
    for (int16_t y = min_y; y <= max_y; y++) {
        // Find all intersections with the polygon edges
        int16_t intersections[20]; // Adjust size as needed
        uint8_t num_intersections = 0;

        for (uint16_t i = 0; i < num_vertices; i++) {
            point16_t p0 = vertices[i];
            point16_t p1 = vertices[(i + 1) % num_vertices];

            // Skip horizontal edges
            if (p0.y == p1.y) continue;

            // Check if y is between the edge's y range
            if ((y >= p0.y && y < p1.y) || (y >= p1.y && y < p0.y)) {
                // Calculate intersection x coordinate
                int16_t x = p0.x + ((int32_t)(y - p0.y) * (p1.x - p0.x)) / (p1.y - p0.y);
                intersections[num_intersections++] = x;
            }
        }

        // OPTIMIZATION #1: Replace bubble sort with insertion sort
        for (uint8_t i = 1; i < num_intersections; i++) {
            int16_t key = intersections[i];
            int8_t j = i - 1;
            while (j >= 0 && intersections[j] > key) {
                intersections[j + 1] = intersections[j];
                j--;
            }
            intersections[j + 1] = key;
        }

        // Fill between pairs of intersections
        for (uint8_t i = 0; i < num_intersections; i += 2) {
            if (i + 1 >= num_intersections) break;
            int16_t x0 = intersections[i];
            int16_t x1 = intersections[i + 1];

            // Render each horizontal span without toggling CS per row.
            uint16_t span_width = MIN(x1 - x0 + 1, TFT_WIDTH);
            tft_render_area(x0, y, span_width, 1, fill_color);
        }
    }

    TFT_CS_HIGH();
}


//! render circle
// The algorithm finds one point, then reflects it into the other seven octants.
// Here’s the symmetry around the center C (with y drawn upward):
//         y+
//      P6    P5
//   P2          P1
// x− ---- C ------ x+
//   P4          P3
//      P8    P7
//         y−

// For a calculated (x, y), the eight points are:
// P1 = (+x, +y)    P2 = (−x, +y)
// P3 = (+x, −y)    P4 = (−x, −y)
// P5 = (+y, +x)    P6 = (−y, +x)
// P7 = (+y, −x)    P8 = (−y, −x)
static void tft_render_circle(
    point16_t center, int16_t radius, uint16_t color
) {
    int16_t x = 0;
    int16_t y = radius;
    int16_t err = 1 - radius; // Initial error term

    while (x <= y) {
        int16_t xx = center.x + x;
        int16_t x_x = center.x - x;
        int16_t xy = center.x + y;
        int16_t x_y = center.x - y;
        int16_t yy = center.y + y;
        int16_t y_y = center.y - y;
        int16_t yx = center.y + x;
        int16_t y_x = center.y - x;

        // Draw symmetric points in all octants
        tft_render_pixel(xx, yy, color); // Octant 1
        tft_render_pixel(x_x, yy, color); // Octant 2
        tft_render_pixel(xx, y_y, color); // Octant 3
        tft_render_pixel(x_x, y_y, color); // Octant 4
        tft_render_pixel(xy, yx, color); // Octant 5
        tft_render_pixel(x_y, yx, color); // Octant 6
        tft_render_pixel(xy, y_x, color); // Octant 7
        tft_render_pixel(x_y, y_x, color); // Octant 8

        if (err < 0) {
            err += 2 * x + 3;
        } else {
            err += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }

}

static void tft_draw_circle(
    point16_t center, int16_t radius, uint16_t color
) {
    if (radius < 0) return;
    TFT_CS_LOW();
    tft_render_circle(center, radius, color);
    TFT_CS_HIGH();
}


// fill circle
static void tft_draw_circle_fill(
    point16_t p0, int16_t radius, uint16_t color
) {
    if (radius < 0) return;

    // 181/256 is a close approximation of 1/sqrt(2), rounded down so the
    // center square's corners stay inside the circle.
    uint16_t square_radius = ((uint32_t)radius * 181u) >> 8;
    uint16_t square_width = 2u * square_radius + 1u;
    square_width = MIN(square_width, TFT_WIDTH);

    int16_t x = radius;
    int16_t y = 0;
    int16_t err = 0;
    // Keep the largest y extent for each x so each cap is drawn only once.
    int16_t cap_x = x;
    int16_t cap_y = y;

    TFT_CS_LOW();
    // Fill the centered square inside the circle.
    tft_render_area(p0.x - square_radius, p0.y - square_radius,
                    square_width, square_width, color);

    while (x >= y) {
        if (x != cap_x) {
            if (cap_x > square_radius) {
                uint16_t cap_span = 2 * cap_y + 1;
                // Fill the four curved regions outside the center square.
                tft_render_hLine(p0.x - cap_y, p0.y + cap_x, cap_span, color);
                tft_render_hLine(p0.x - cap_y, p0.y - cap_x, cap_span, color);
                tft_render_vLine(p0.x + cap_x, p0.y - cap_y, cap_span, color);
                tft_render_vLine(p0.x - cap_x, p0.y - cap_y, cap_span, color);
            }
            cap_x = x;
            cap_y = y;
        } else {
            cap_y = y;
        }

        if (err <= 0) {
            y++;
            err += 2 * y + 1;
        }
        if (err > 0) {
            x--;
            err -= 2 * x + 1;
        }
    }

    // Draw the last cap group; the loop may end before x changes again.
    if (cap_x > square_radius) {
        uint16_t cap_span = 2 * cap_y + 1;
        tft_render_hLine(p0.x - cap_y, p0.y + cap_x, cap_span, color);
        tft_render_hLine(p0.x - cap_y, p0.y - cap_x, cap_span, color);
        tft_render_vLine(p0.x + cap_x, p0.y - cap_y, cap_span, color);
        tft_render_vLine(p0.x - cap_x, p0.y - cap_y, cap_span, color);
    }

    TFT_CS_HIGH();
}

static void tft_draw_ring(
    point16_t center, int16_t radius, uint16_t color, uint8_t thickness
) {
    if (radius <= 0 || thickness == 0) return;
    uint16_t ring_count = MIN((uint16_t)radius, thickness);

    TFT_CS_LOW();
    for (uint16_t i = 0; i < ring_count; i++)
        tft_render_circle(center, radius - i, color);
    TFT_CS_HIGH();
}
