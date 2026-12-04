// use some code from https://github.com/moononournation/Arduino_GFX

#include "ch32fun.h"
#include <stdint.h>
#include "lib_tft.h"
#include "spi_port.h"

// ST7735 Datasheet
// https://www.displayfuture.com/Display/datasheet/controller/ST7735.pdf
#define ST7735_RGB(r, g, b) ((r >> 3) | ((g & 0xFC) << 3) | ((b & 0xF8) << 8))

#define ST_BLACK       ST7735_RGB(0     , 0     , 0)
#define ST_WHITE       ST7735_RGB(0xFF  , 0xFF  , 0xFF)
#define ST_RED         ST7735_RGB(0xFF  , 0     , 0)
#define ST_GREEN       ST7735_RGB(0     , 0xFF  , 0)
#define ST_BLUE        ST7735_RGB(0     , 0     , 0xFF)
#define ST_PURPLE      ST7735_RGB(0x80  , 0     , 0x80)
#define ST_YELLOW      ST7735_RGB(0xFF  , 0xFF  , 0)
#define ST_CYAN        ST7735_RGB(0     , 0xFF  , 0xFF)
#define ST_MAGENTA     ST7735_RGB(0xFF  , 0     , 0xFF)
#define ST_ORANGE      ST7735_RGB(0xFF  , 0x80  , 0)

//###########################################
//# INTERFACES
//###########################################

#define ST7735_CASET        0x2A    // Column Address Set
#define ST7735_RASET        0x2B    // Row Address Set
#define ST7735_RAMWR        0x2C    // RAM Write

uint8_t ST7735_XOFFSET = 0;
uint8_t ST7735_YOFFSET = 0;

uint32_t ST7735_CS_PIN = SPI_PORT_PIN_NONE;

// Disable
void TFT_CS_HIGH() {
    if (ST7735_CS_PIN == SPI_PORT_PIN_NONE) return;
    funDigitalWrite(ST7735_CS_PIN, 1);
}

// Enable
void TFT_CS_LOW() {
    if (ST7735_CS_PIN == SPI_PORT_PIN_NONE) return;
    funDigitalWrite(ST7735_CS_PIN, 0);
}

void TFT_SEND_PIXEL(uint16_t color) {
    SPI_CMD_DATA_16(color);
}

void TFT_SET_WINDOW(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    SPI_CMD_8(ST7735_CASET);                // Column Address Set
    SPI_CMD_DATA_16(x0 + ST7735_XOFFSET);
    SPI_CMD_DATA_16(x1 + ST7735_XOFFSET);
    SPI_CMD_8(ST7735_RASET);                // Row Address Set
    SPI_CMD_DATA_16(y0 + ST7735_YOFFSET);
    SPI_CMD_DATA_16(y1 + ST7735_YOFFSET);
    SPI_CMD_8(ST7735_RAMWR);                // Memory Write
}

//###########################################
//# CONFIGURATIONS
//###########################################

#define ST7735_SWRESET      0x01
#define ST7735_SLEEPON      0x10    // Sleep ON
#define ST7735_SLEEPOFF     0x11    // Sleep OFF
#define ST7735_COLMODE      0x3A    // Color Mode bit/pixel
#define ST7735_RGB444       0x03  // 12-bit color
#define ST7735_RGB565       0x05  // 16-bit color
#define ST7735_RGB666       0x06  // 18-bit color

#define ST7735_INVERTON     0x21    // Invert ON
#define ST7735_INVERTOFF    0x20    // Invert OFF
#define ST7735_NORON        0x13    // Normal Display ON
#define ST7735_MADCTL       0x36    // Memory Access Control

#define ST7735_DISPON       0x29    // Display ON
#define ST7735_DISPOFF      0x28    // Display OFF
#define ST7735_GAMCTRP      0xE0    // Gamma Control Positive
#define ST7735_GAMCTRN      0xE1    // Gamma Control Neigative

// MADCTL - Memory Access Control bits
#define MADCTL_MY           (1u << 7)  // Row address order
#define MADCTL_MX           (1u << 6)  // Column address order
#define MADCTL_MV           (1u << 5)  // Row/Column exchange
#define MADCTL_ML           (1u << 4)  // Vertical refresh order
#define MADCTL_MH           (1u << 2)  // Horizontal refresh order
#define MADCTL_RGB          (1u << 3)  // Color order (0 = RGB, 1 = BGR)

uint8_t TFT_WIDTH = 160;
uint8_t TFT_HEIGHT = 80;
static uint8_t ST7735_LANDSCAPE_WIDTH = 160;
static uint8_t ST7735_LANDSCAPE_HEIGHT = 80;

void tft_set_mode(uint8_t mode) {
    // No flags       MX             MY             MX | MY
    // A B C          C B A          D E F          F E D
    // D E F          F E D          A B C          C B A

    // MV             MV | MX        MV | MY        MV | MX | MY
    // A D            D A            C F            F C
    // B E            E B            B E            E B
    // C F            F C            A D            D A

    // Input pixel order:
    // P1 P2 P3 P4 P5 P6

    // For a 3-column by 2-row window, MV swaps the axes and MY reverses the vertical direction. The pixels map like this:
    // P3 P6
    // P2 P5
    // P1 P4

    uint8_t madctl;
    switch (mode) {
        case 1:
            madctl = MADCTL_MX | MADCTL_MY;
            break;
        case 2:
            madctl = MADCTL_MX | MADCTL_MV;
            break;
        case 3:
            madctl = 0;
            break;
        default:
            madctl = MADCTL_MY | MADCTL_MV;
            break;
    }

    if (madctl & MADCTL_MV) {
        TFT_WIDTH = ST7735_LANDSCAPE_WIDTH;
        TFT_HEIGHT = ST7735_LANDSCAPE_HEIGHT;
        if (ST7735_LANDSCAPE_HEIGHT == 80) {
            ST7735_XOFFSET = 1;
            ST7735_YOFFSET = 26;
        }
    } else {
        TFT_WIDTH = ST7735_LANDSCAPE_HEIGHT;
        TFT_HEIGHT = ST7735_LANDSCAPE_WIDTH;
        if (ST7735_LANDSCAPE_HEIGHT == 80) {
            ST7735_XOFFSET = 26;
            ST7735_YOFFSET = 1;
        }
    }

    TFT_CS_LOW();
    SPI_CMD_8(ST7735_MADCTL);
    SPI_CMD_DATA_8(madctl);
    TFT_CS_HIGH();
}

static inline void tft_draw_fill(uint16_t color) {
    tft_draw_rect_fill(0, 0, TFT_WIDTH, TFT_HEIGHT, color);
    tft_set_background(color);
}

void st7735_init(
    uint8_t width, uint8_t height,
    uint32_t cs_pin, uint16_t background_color
) {
    ST7735_LANDSCAPE_WIDTH = width;
    ST7735_LANDSCAPE_HEIGHT = height;

    if (cs_pin != SPI_PORT_PIN_NONE) {
        ST7735_CS_PIN = cs_pin;
#if defined(CH582_CH583) || defined(CH571_CH573)
        funPinMode(cs_pin, GPIO_ModeOut_PP_5mA);
#else
        funPinMode(cs_pin, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
#endif
        funDigitalWrite(cs_pin, 1);
    }

    TFT_CS_LOW();

    //# Software reset
    SPI_CMD_8(ST7735_SWRESET);
    Delay_Ms(110);                      //! 1.8" display need at least 110ms
    SPI_CMD_8(ST7735_SLEEPOFF);
    Delay_Ms(20);

    //# Interface Pixel Format
    SPI_CMD_8(ST7735_COLMODE);
    SPI_CMD_DATA_8(ST7735_RGB565);

    //# Display inversion
    SPI_CMD_8(ST7735_INVERTON);
    //# Normal display on
    SPI_CMD_8(ST7735_NORON);

    tft_set_mode(0);
    TFT_CS_LOW();

    //# Gamma+ Adjustments Control (magic numbers)
    uint8_t gamma_pos[] = {
        0x09, 0x16, 0x09, 0x20, 0x21, 0x1B, 0x13, 0x19,
        0x17, 0x15, 0x1E, 0x2B, 0x04, 0x05, 0x02, 0x0E
    };
    SPI_CMD_8(ST7735_GAMCTRP);
    for (uint16_t i = 0; i < sizeof(gamma_pos); i++)
        SPI_CMD_DATA_8(gamma_pos[i]);

    //# Gamma- Adjustments Control (magic numbers)
    uint8_t gamma_neg[] = {
        0x0B, 0x14, 0x08, 0x1E, 0x22, 0x1D, 0x18, 0x1E,
        0x1B, 0x1A, 0x24, 0x2B, 0x06, 0x06, 0x02, 0x0F
    };
    SPI_CMD_8(ST7735_GAMCTRN);
    for (uint16_t i = 0; i < sizeof(gamma_neg); i++)
        SPI_CMD_DATA_8(gamma_neg[i]);
    // Delay_Ms(10);

    //# Display On
    SPI_CMD_8(ST7735_DISPON);
    // Delay_Ms(100);

    TFT_CS_HIGH();
    tft_draw_fill(background_color);
}

//###########################################
//# PROGRESS BAR
//###########################################

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint8_t stroke_width;
    uint16_t stroke_color;
    uint16_t bg_color;
    uint16_t progress_color;
    uint8_t percent;
} TFT_ProgressBar;

typedef struct {
    uint16_t stroke_width;
    uint16_t inner_width;
    uint16_t inner_height;
    uint16_t progress_width;
} TFT_ProgressBarLayout;

// Validate the bar and calculate its capped stroke and interior dimensions.
static inline int8_t _get_progress_layout(
    const TFT_ProgressBar *bar, TFT_ProgressBarLayout *layout, uint8_t percent
) {
    if (!bar || !layout || !bar->width || !bar->height) return -1;
    percent = MIN(percent, 100);

    // Cap the stroke at half the shorter side, leaving an inner pixel; 144x18 allows 8.
    uint16_t max_stroke_width = (MIN(bar->width, bar->height) - 1) / 2;
    layout->stroke_width = MIN(bar->stroke_width, max_stroke_width);
    layout->inner_width = bar->width - 2 * layout->stroke_width;
    layout->inner_height = bar->height - 2 * layout->stroke_width;
    layout->progress_width = (uint32_t)layout->inner_width * percent / 100;
    return percent;
}

// Draw the complete bar, including its border, background, and current fill.
void tft_draw_progress_bar(const TFT_ProgressBar *bar) {
    TFT_ProgressBarLayout layout;
    if (_get_progress_layout(bar, &layout, bar ? bar->percent : 0) < 0) return;

    TFT_CS_LOW();
    // Draw the outline
    if (layout.stroke_width) {
        tft_render_rect_thick(bar->x, bar->y, bar->width, bar->height,
                            bar->stroke_color, layout.stroke_width);
    }
    // Draw background
    tft_render_area(bar->x + layout.stroke_width, bar->y + layout.stroke_width,
                    layout.inner_width, layout.inner_height, bar->bg_color);
    // Draw progress
    if (layout.progress_width > 0) {
        tft_render_area(bar->x + layout.stroke_width, bar->y + layout.stroke_width,
                        layout.progress_width, layout.inner_height, bar->progress_color);
    }

    TFT_CS_HIGH();
}

// Update an already drawn progress bar by rendering only the changed columns.
void tft_update_progress_bar(TFT_ProgressBar *bar, uint8_t percent) {
    TFT_ProgressBarLayout layout;
    int8_t new_percent = _get_progress_layout(bar, &layout, percent);
    if (new_percent < 0) return;

    uint8_t previous_percent = MIN(bar->percent, 100);
    uint16_t previous_width = (uint32_t)layout.inner_width * previous_percent / 100;
    uint16_t updated_width = layout.progress_width;

    if (updated_width != previous_width) {
        uint16_t dx = bar->x + layout.stroke_width + MIN(previous_width, updated_width);
        uint16_t dy = bar->y + layout.stroke_width;
        uint16_t color = (updated_width > previous_width) ? bar->progress_color
                                                        : bar->bg_color;
        TFT_CS_LOW();
        tft_render_area(dx, dy, DIFF(previous_width, updated_width),
                                layout.inner_height, color);
        TFT_CS_HIGH();
    }

    bar->percent = new_percent;
}

//###########################################
//# MENU
//###########################################

#define TFT_MENU_MARGIN_X          8u

typedef struct {
    uint16_t selected_color; // Background color for the selected item.
    textStyle_t style;       // Text font, color, background, and rotation.
    uint8_t row_spacing;      // Extra vertical space above each item.
    uint8_t total_count;     // Number of items in the menu.
    uint8_t visible_count;   // Number of menu rows shown at once.
    uint8_t index;           // Index of the selected item.
    const char *const *items;
} TFT_Menu;

void tft_draw_menu_header(
    const char *str, const textStyle_t *style, uint8_t x, uint8_t y
) {
    if (!str || !style || !style->font) return;
    TFT_CS_LOW();
    tft_render_str(str, style, x, y);

    uint16_t line_y = y + style->font->height + 2;
    if (x < (TFT_WIDTH << 1) && line_y < TFT_HEIGHT)
        tft_render_hLine(x, line_y, TFT_WIDTH - 2 * x, style->text_color);
    TFT_CS_HIGH();
}

static void _render_menu_item(
    const TFT_Menu *menu, uint8_t row,
    uint8_t item_index, uint8_t selected
) {
    uint16_t row_height = menu->style.font->height + menu->row_spacing;
    uint16_t y = 20 + row * row_height;
    uint16_t bg_color = selected ? menu->selected_color : menu->style.bg_color;
    textStyle_t text_style = menu->style;
    text_style.bg_color = bg_color;
    const uint8_t text_x = 14;

    // Fill the row including its configured spacing above the text.
    tft_render_area(TFT_MENU_MARGIN_X, y - menu->row_spacing,
                    TFT_WIDTH - 2u * TFT_MENU_MARGIN_X, row_height, bg_color);

    if (item_index < menu->total_count) {
        const char *item = menu->items[item_index];
        if (item) tft_render_str(item, &text_style, text_x, y);
    }
}

void tft_draw_menu(const TFT_Menu *menu) {
    if (!menu || !menu->items || !menu->style.font ||
        !menu->total_count || !menu->visible_count) return;
    // Keep the selected item within the visible window.
    uint8_t first_item = (menu->index >= menu->visible_count)
                        ? (menu->index - menu->visible_count + 1) : 0;

    TFT_CS_LOW();
    for (uint8_t row = 0; row < menu->visible_count; ++row) {
        uint8_t item_idx = first_item + row;
        uint8_t selected = (item_idx < menu->total_count) && (item_idx == menu->index);
        _render_menu_item(menu, row, item_idx, selected);
    }
    TFT_CS_HIGH();
}

void tft_move_menu(TFT_Menu *menu, int8_t step) {
    if (!menu || !menu->items || !step) return;
    if (!menu->total_count || !menu->visible_count || !step) return;

    // Save the current selection and visible window before moving.
    uint8_t prev_pos = menu->index;
    uint8_t prev_first = (menu->index >= menu->visible_count)
                        ? (menu->index - menu->visible_count + 1) : 0;

    // Move the selection by step and wrap at either end of the menu.
    int16_t next_pos = ((int16_t)menu->index + step) % menu->total_count;
    if (next_pos < 0) next_pos += menu->total_count;
    menu->index = next_pos;
    uint8_t next_first = (menu->index >= menu->visible_count)
                        ? (menu->index - menu->visible_count + 1) : 0;

    if (prev_first != next_first) {
        // Redraw the full window if it scrolled
        tft_draw_menu(menu);
    } else {
        // otherwise update the two changed rows
        TFT_CS_LOW();
        _render_menu_item(menu, prev_pos - prev_first, prev_pos, 0);
        _render_menu_item(menu, menu->index - next_first, menu->index, 1);
        TFT_CS_HIGH();
    }
}

//###########################################
//# PLOT
//###########################################

#define TFT_PLOT_LINES  0b00000001
#define TFT_PLOT_POINTS 0b00000010

typedef struct {
    uint16_t x;
    uint16_t y; // Origin height measured upward from the bottom of the display.
    uint16_t max_x_value;
    uint16_t max_y_value;
    uint16_t x_interval;
    uint16_t y_interval;
    uint8_t config;
    const char *x_label;
    const char *y_label;
} PlotLayout;

typedef struct {
    point16_t *points;
    uint16_t capacity;
    uint16_t count;
    uint16_t next_index;
} TFT_PlotPointBuffer;

// Append a point, overwriting the oldest point when the buffer is full.
uint8_t tft_push_point(TFT_PlotPointBuffer *buffer, point16_t point) {
    if (!buffer || !buffer->points || !buffer->capacity ||
        buffer->count > buffer->capacity || buffer->next_index >= buffer->capacity
    ) return 0;

    buffer->points[buffer->next_index] = point;
    buffer->next_index = (buffer->next_index + 1u) % buffer->capacity;
    if (buffer->count < buffer->capacity) ++buffer->count;
    return 1;
}

// Render axes, ticks, and labels; the caller manages chip select.
uint8_t tft_render_plot_layout(PlotLayout *plot) {
    if (!plot || !plot->max_x_value || !plot->max_y_value || !TFT_WIDTH ||
        plot->x >= TFT_WIDTH - 1 || plot->y >= TFT_HEIGHT
    ) return 0;

    uint16_t pixel_width = TFT_WIDTH - 1 - plot->x;
    uint16_t origin_y = TFT_HEIGHT - 1 - plot->y;
    uint16_t pixel_height = origin_y;
    textStyle_t x_label_style = { &font_8x8, ST_WHITE, TFT_BG_COLOR, ROTATE_0 };
    textStyle_t y_label_style = { &font_8x8, ST_WHITE, TFT_BG_COLOR, ROTATE_90 };

    // Draw the axes from the origin to the plot's maximum screen coordinates.
    tft_render_vLine(plot->x, 0, pixel_height + 1, ST_WHITE);
    tft_render_hLine(plot->x, origin_y, pixel_width + 1, ST_WHITE);

    // Place x ticks.
    if (plot->x_interval) {
        for (uint32_t value = plot->x_interval; value < plot->max_x_value;
             value += plot->x_interval) {
            int16_t tick_x = plot->x + pixel_width * value / plot->max_x_value;
            if (origin_y >= 2)
                tft_render_vLine(tick_x, origin_y - 2, 3, ST_WHITE);
        }
    }

    // Place y ticks.
    if (plot->y_interval) {
        for (uint32_t value = plot->y_interval; value < plot->max_y_value;
             value += plot->y_interval) {
            int16_t tick_y = origin_y - pixel_height * value / plot->max_y_value;
            tft_render_hLine(plot->x, tick_y, 3, ST_WHITE);
        }
    }

    // Right-align the x label two pixels above the x-axis.
    if (plot->x_label && *plot->x_label) {
        uint16_t label_y = (origin_y >= font_8x8.height + 2)
            ? origin_y - font_8x8.height - 2 : 0;
        tft_render_aligned_str(plot->x_label, &x_label_style, plot->x, label_y,
                               pixel_width + 1, ALIGN_RIGHT);
    }

    // Put the rotated y label at the top of the y-axis, two pixels away.
    if (plot->y_label && *plot->y_label) {
        uint16_t label_x = plot->x >= font_8x8.height + 2
            ? plot->x - font_8x8.height - 2 : plot->x + 2;
        tft_render_str(plot->y_label, &y_label_style, label_x, 0);
    }
    return 1;
}

// Draw the complete plot setup with chip select asserted once.
uint8_t tft_draw_plot_layout(PlotLayout *plot, uint16_t background_color) {
    tft_set_background(background_color);
    TFT_CS_LOW();
    uint8_t result = tft_render_plot_layout(plot);
    TFT_CS_HIGH();
    return result;
}

// Render a uint8_t value series; the caller manages chip select.
uint8_t tft_render_plot_value(
    const PlotLayout *plot, const uint8_t *values, uint16_t count, uint16_t color
) {
    if (!plot || !values || !count || !plot->max_y_value || !TFT_WIDTH ||
        plot->x >= TFT_WIDTH - 1 || plot->y >= TFT_HEIGHT
    ) return 0;

    uint16_t pixel_width = TFT_WIDTH - 1 - plot->x;
    uint16_t origin_y = TFT_HEIGHT - 1 - plot->y;
    uint16_t last_index = count - 1;
    uint8_t draw_lines = plot->config & TFT_PLOT_LINES;
    uint8_t draw_points = plot->config & TFT_PLOT_POINTS;
    if (!draw_lines && !draw_points) draw_points = 1;

    uint16_t previous_x = plot->x;
    uint16_t previous_y = origin_y -
        (uint32_t)origin_y * MIN(values[0], plot->max_y_value) / plot->max_y_value;

    for (uint16_t i = 0; i < count; ++i) {
        uint16_t x = (count > 1) ? (plot->x + (uint32_t)pixel_width * i / last_index)
                                : plot->x;
        uint16_t y = origin_y -
            (uint32_t)origin_y * MIN(values[i], plot->max_y_value) / plot->max_y_value;

        if (i && draw_lines)
            tft_render_line(previous_x, previous_y, x, y, color, 1);
        if (draw_points)
            tft_render_pixel(x, y, color);
        previous_x = x;
        previous_y = y;
    }

    return 1;
}

// Draw a uint8_t value series using the line and point flags in plot->config.
uint8_t tft_draw_plot_value(
    const PlotLayout *plot, const uint8_t *values, uint16_t count, uint16_t color
) {
    TFT_CS_LOW();
    uint8_t result = tft_render_plot_value(plot, values, count, color);
    TFT_CS_HIGH();
    return result;
}

// Render circular-buffer points from oldest to newest; the caller manages CS.
uint8_t tft_render_plot_points(
    const PlotLayout *plot, const TFT_PlotPointBuffer *buffer, uint16_t color
) {
    if (!plot || !buffer || !buffer->points || !buffer->count ||
        !buffer->capacity || buffer->count > buffer->capacity ||
        buffer->next_index >= buffer->capacity || !plot->max_x_value ||
        !plot->max_y_value || !TFT_WIDTH || plot->x >= TFT_WIDTH - 1 ||
        plot->y >= TFT_HEIGHT
    ) return 0;

    uint16_t count = buffer->count;
    uint16_t capacity = buffer->capacity;
    uint16_t start_index = count == capacity ? buffer->next_index : 0;
    uint16_t pixel_width = TFT_WIDTH - 1 - plot->x;
    uint16_t origin_y = TFT_HEIGHT - 1 - plot->y;
    uint8_t draw_lines = plot->config & TFT_PLOT_LINES;
    uint8_t draw_points = plot->config & TFT_PLOT_POINTS;
    uint16_t previous_x = 0;
    uint16_t previous_y = 0;
    uint16_t previous_x_value = 0;
    if (!draw_lines && !draw_points) draw_points = 1;

    uint16_t index = start_index;
    for (uint16_t i = 0; i < count; ++i) {
        uint16_t x_value = MAX(buffer->points[index].x, 0);
        uint16_t y_value = MAX(buffer->points[index].y, 0);
        x_value = MIN(x_value, plot->max_x_value);
        y_value = MIN(y_value, plot->max_y_value);

        uint16_t x = plot->x + (uint32_t)pixel_width * x_value / plot->max_x_value;
        uint16_t y = origin_y - (uint32_t)origin_y * y_value / plot->max_y_value;

        if (i && draw_lines && x_value >= previous_x_value)
            tft_render_line(previous_x, previous_y, x, y, color, 1);
        if (draw_points)
            tft_render_pixel(x, y, color);
        previous_x = x;
        previous_y = y;
        previous_x_value = x_value;

        if (++index == capacity) index = 0;
    }
    return 1;
}

// Draw circular-buffer points from oldest to newest.
uint8_t tft_draw_plot_points(
    const PlotLayout *plot, const TFT_PlotPointBuffer *buffer, uint16_t color
) {
    TFT_CS_LOW();
    uint8_t result = tft_render_plot_points(plot, buffer, color);
    TFT_CS_HIGH();
    return result;
}

// Append one point and redraw the plot with its value and point series.
uint8_t tft_plot_push_point(
    PlotLayout *plot, TFT_PlotPointBuffer *buffer,
    point16_t point, uint16_t point_color
) {
    if (!plot || !buffer || !buffer->points || !buffer->capacity ||
        buffer->count > buffer->capacity || buffer->next_index >= buffer->capacity ||
        !plot->max_x_value || !plot->max_y_value || !TFT_WIDTH ||
        plot->x >= TFT_WIDTH - 1 || plot->y >= TFT_HEIGHT
    ) return 0;

    TFT_CS_LOW();
    tft_render_plot_points(plot, buffer, TFT_BG_COLOR);
    if (!tft_push_point(buffer, point)) {
        TFT_CS_HIGH();
        return 0;
    }
    tft_render_plot_layout(plot);
    tft_render_plot_points(plot, buffer, point_color);
    TFT_CS_HIGH();
    return 1;
}
