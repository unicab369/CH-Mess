// MIT License
// 2026 unicab369
// Note: This code was generated

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.


#ifndef _FUN_SSD1306_GRAPHIC_H
#define _FUN_SSD1306_GRAPHIC_H

#include "fun_ssd1306.h"

typedef struct {
	const char *x_label;
	const char *y_label;
	uint8_t origin_x;
	uint8_t origin_y;
	uint8_t x_max;
	uint8_t y_max;
	uint8_t x_tick_interval;
	uint8_t y_tick_interval;
	uint8_t swap_axes;
} SSD1306_Plot;

typedef struct {
	const char *const *items;
	uint8_t total_count;  // Number of menu items in the items array.
	uint8_t visible_count; // Number of menu rows currently shown.
	uint8_t start_page;   // First SSD1306 page used by the menu window.
	uint8_t position;     // Index of the currently selected menu item.
	uint8_t scroll_page;  // Page offset used to scroll the visible menu window.
} menu_t;

static void _render_menu_window(
	const menu_t *menu, uint8_t first_item, uint8_t first_row, uint8_t row_count
) {
	for (uint8_t row = 0; row < row_count; ++row) {
		char line[SSD1306_STR_SIZE + 1u];
		uint8_t item_idx = first_item + row;
		uint8_t page = menu->scroll_page + first_row + row;
		if (page >= menu->visible_count) page -= menu->visible_count;
		page += menu->start_page;
		uint8_t pos = 2;
		const char *item = menu->items[item_idx];

		while (item && *item && pos < SSD1306_STR_SIZE)
			line[pos++] = *item++;
		line[0] = (item_idx == menu->position) ? '>' : ' ';
		line[1] = ' ';
		line[pos] = '\0';
		memset(frame_buffer[page], 0, SSD1306_W);
		ssd1306_render_str_line(line, page, 0, 1);
	}
}

void ssd1306_display_menu(menu_t *menu) {
	if (!menu || !menu->items || !menu->total_count) {
		if (menu) menu->visible_count = 0;
		return;
	}
	if (menu->position >= menu->total_count)
		menu->position = menu->total_count - 1u;

	if (menu->start_page >= SSD1306_PAGES) {
		menu->visible_count = 0;
		return;
	}
	menu->visible_count = MIN(menu->visible_count, SSD1306_PAGES - menu->start_page);
	menu->visible_count = MIN(menu->visible_count, menu->total_count);
	if (!menu->visible_count) return;

	// Keep the selected item within the visible menu window.
	uint8_t first_item = (menu->position >= menu->visible_count)
						? menu->position - menu->visible_count + 1u : 0;
	menu->scroll_page = 0;
	_render_menu_window(menu, first_item, 0, menu->visible_count);
	// Restrict start-line scrolling to the menu; rows above and below stay fixed.
	ssd1306_cmd(0xA3u);
	ssd1306_cmd(menu->start_page << 3);
	ssd1306_cmd(menu->visible_count << 3);
	ssd1306_cmd(0x40u);
	ssd1306_displayPages(menu->start_page, menu->start_page + menu->visible_count - 1u);
}

// Move by an item offset; the position stays within the menu bounds.
void ssd1306_menu_move(menu_t *menu, int8_t offset) {
	// A menu with no visible rows has nothing to update.
	if (!menu || !menu->visible_count) return;
	uint8_t visible_count = menu->visible_count;
	uint8_t last_visible_index = visible_count - 1u;
	uint8_t start_page = menu->start_page;

	// Apply the offset and clamp selection to the first or last item.
	uint8_t old_position = menu->position;
	int16_t new_position = (int16_t)old_position + offset;
	new_position = MAX(new_position, 0);

	if (new_position >= menu->total_count)
		new_position = menu->total_count - 1u;
	if (new_position == old_position) return;
	uint8_t position = (uint8_t)new_position;
	menu->position = position;

	// Find the first visible item before and after moving the selection.
	uint8_t old_first_item = (old_position >= visible_count)
							? old_position - visible_count + 1u : 0;
	uint8_t first_item = (position >= visible_count)
							? position - visible_count + 1u : 0;
	uint8_t scroll_page = menu->scroll_page;
	int16_t window_step = (int16_t)first_item - old_first_item;

	// SSD1306_PAGES means no full page needs updating when only the cursor moves.
	uint8_t exposed_page = SSD1306_PAGES;
	if (window_step) {
		// A jump skips rows, so redraw the complete window and reset its start line.
		if (window_step > 1 || window_step < -1) {
			menu->scroll_page = 0;
			_render_menu_window(menu, first_item, 0, visible_count);
			ssd1306_cmd(0x40u);
			ssd1306_displayPages(start_page, start_page + last_visible_index);
			return;
		}

		// Rotate the menu pages by one and draw the row entering the window.
		uint8_t moving_down = window_step > 0;
		uint8_t exposed_row = moving_down ? last_visible_index : 0;
		scroll_page += moving_down ? 1u : last_visible_index;
		if (scroll_page >= visible_count) scroll_page -= visible_count;
		menu->scroll_page = scroll_page;
		exposed_page = scroll_page + exposed_row;
		if (exposed_page >= visible_count) exposed_page -= visible_count;
		exposed_page += start_page;
		_render_menu_window(menu, first_item + exposed_row, exposed_row, 1);
		ssd1306_cmd(0x40u | (scroll_page << 3));
	}

	// Mark the selected item on its physical display page.
	uint8_t new_page = scroll_page + position - first_item;
	if (new_page >= visible_count) new_page -= visible_count;
	new_page += start_page;
	memcpy(frame_buffer[new_page], FONT_7x5['>' - 32u], 5u);

	// Clear the old marker if that item remains visible after scrolling.
	if (old_position >= first_item && old_position < first_item + visible_count) {
		uint8_t old_page = scroll_page + old_position - first_item;
		if (old_page >= visible_count) old_page -= visible_count;
		old_page += start_page;
		memcpy(frame_buffer[old_page], FONT_7x5[' ' - 32u], 5u);
		if (old_page != exposed_page)
			ssd1306_displayArea(old_page, old_page, 0, 5);
	}

	// Send the new row once; the other pages only need their marker bytes updated.
	if (exposed_page != SSD1306_PAGES)
		ssd1306_displayArea(exposed_page, exposed_page, 0, SSD1306_W);
	if (new_page != exposed_page)
		ssd1306_displayArea(new_page, new_page, 0, 5);
}

// Move the selection with wraparound at either end of the menu.
void ssd1306_menu_move_wrap(menu_t *menu, int16_t steps) {
	if (!menu || !menu->total_count || !menu->visible_count || !steps) return;

	// Keep ordinary adjacent moves on the incremental rendering path.
	if ((steps == 1 && menu->position < menu->total_count - 1u) ||
		(steps == -1 && menu->position > 0)) {
		ssd1306_menu_move(menu, (int8_t)steps);
		return;
	}

	// Wrap or skip multiple items, then redraw the menu once.
	int32_t new_position = ((int32_t)menu->position + steps) % menu->total_count;
	if (new_position < 0) new_position += menu->total_count;
	if (new_position == menu->position) return;
	menu->position = (uint8_t)new_position;
	ssd1306_display_menu(menu);
}

void ssd1306_reset_progress(
	uint8_t x, uint8_t y, uint8_t width, uint8_t height,
	uint8_t is_landscape, uint8_t *progress_state
) {
	if (!progress_state) return;
	uint8_t progress = *progress_state;
	if (!progress) return;
	// The state stores filled pixels along the progress direction, not a percentage.
	uint8_t last_page, col_end;
	ssd1306_toggle_invert();

	if (is_landscape) {
		// Clear the filled vertical columns, clipped by the stored progress length.
		uint16_t x_end = (uint16_t)x + progress - 1u;
		for (uint16_t x_pos = x; x_pos <= x_end; ++x_pos)
			ssd1306_render_verLine((uint8_t)x_pos, y, y + height - 1u, 1);
		last_page = (y + height - 1u) >> 3;
		col_end = (uint8_t)(x_end + 1u);
	} else {
		// Clear the filled horizontal rows for a portrait progress bar.
		uint16_t y_end = (uint16_t)y + progress - 1u;
		for (uint16_t y_pos = y; y_pos <= y_end; ++y_pos)
			ssd1306_render_horLine((uint8_t)y_pos, x, x + width - 1u);
		last_page = (uint8_t)(y_end >> 3);
		col_end = x + width;
	}

	// Invert drawing is used above to erase; restore normal drawing afterward.
	ssd1306_toggle_invert();
	ssd1306_displayArea(y >> 3, last_page, x, col_end);
	// A cleared bar has no filled pixels until the next progress update.
	*progress_state = 0;
}

// Draw and display the one-pixel outline around a progress bar's fill area.
void ssd1306_show_progress_outline(uint8_t x, uint8_t y, uint8_t width, uint8_t height) {
	if (!x || !y || !width || !height || x >= SSD1306_W || y >= SSD1306_H) return;

	uint8_t outline_x = x - 1u;
	uint8_t outline_y = y - 1u;
	uint16_t outline_x_end = MIN((uint16_t)x + width, SSD1306_W - 1u);
	uint16_t outline_y_end = MIN((uint16_t)y + height, SSD1306_H - 1u);

	// render_rect uses width/height as the offset to the final edge, so add one
	// to each inner dimension to place the border exactly one pixel outside it.
	ssd1306_render_rect(outline_x, outline_y, width + 1u, height + 1u);
	ssd1306_displayArea(outline_y >> 3, outline_y_end >> 3,
						outline_x, outline_x_end + 1u);
}

// Add and display only new pixels along the selected axis.
void ssd1306_show_progress(
	uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t progress,
	uint8_t is_landscape, uint8_t *progress_state
) {
	if (x >= SSD1306_W || y >= SSD1306_H ||
		!height || !width || !progress_state
	) return;

	// Clip the requested bar dimensions to the visible display area.
	uint16_t max_width = SSD1306_W - x;
	uint16_t max_height = SSD1306_H - y;
	if (width > max_width) width = max_width;
	if (height > max_height) height = max_height;

	uint8_t max_progress = is_landscape ? width : height;
	if (progress > max_progress) progress = max_progress;
	// Do nothing if no new pixels need to be added; the state is pixel-based.
	uint8_t previous = *progress_state;
	if (progress <= previous) return;
	*progress_state = progress;

	if (is_landscape) {
		// Fill only the new vertical columns and send just their display region.
		uint16_t x_start = (uint16_t)x + previous;
		uint16_t x_end = (uint16_t)x + progress;
		for (uint16_t x_pos = x_start; x_pos < x_end; ++x_pos)
			ssd1306_render_verLine((uint8_t)x_pos, y, y + height - 1u, 1);
		ssd1306_displayArea(y >> 3, (y + height - 1u) >> 3, (uint8_t)x_start, (uint8_t)x_end);
	} else {
		// Fill only the new horizontal rows and send just their display region.
		uint16_t y_start = (uint16_t)y + previous;
		uint16_t y_end = (uint16_t)y + progress;
		for (uint16_t y_pos = y_start; y_pos < y_end; ++y_pos)
			ssd1306_render_horLine((uint8_t)y_pos, x, x + width - 1u);
		ssd1306_displayArea((uint8_t)(y_start >> 3), (uint8_t)((y_end - 1u) >> 3), x, x + width);
	}
}

// Convert a percentage from 0 to 100 into pixel progress on the selected axis.
void ssd1306_show_percent(
	uint8_t x, uint8_t y, uint8_t height, uint8_t width, uint8_t percent,
	uint8_t is_landscape, uint8_t *progress_state
) {
	if (percent > 100u) percent = 100u;
	uint8_t span = is_landscape ? width : height;
	uint8_t progress = (uint16_t)span * percent / 100u;
	ssd1306_show_progress(x, y, width, height, progress, is_landscape, progress_state);
}

// Draw a clipped 2x2 marker with point as its top-left coordinate.
void ssd1306_render_marker2x2(uint8_t x, uint8_t y) {
	if (x >= SSD1306_W || y >= SSD1306_H) return;
	// Use 16-bit next coordinates so edge checks cannot wrap at 255.
	uint16_t x_next = (uint16_t)x + 1u;
	uint16_t y_next = (uint16_t)y + 1u;
	ssd1306_render_pixel_fast(x, y);

	// Add the neighboring pixels only when they are on screen.
	if (x_next < SSD1306_W)
		ssd1306_render_pixel_fast((uint8_t)x_next, y);

	if (y_next < SSD1306_H) {
		ssd1306_render_pixel_fast(x, (uint8_t)y_next);
		if (x_next < SSD1306_W)
			ssd1306_render_pixel_fast((uint8_t)x_next, (uint8_t)y_next);
	}
}


// Draw a clipped 3x3 marker centered on the given point using vertical spans.
void ssd1306_render_marker3x3(uint8_t x, uint8_t y) {
	if (x >= SSD1306_W || y >= SSD1306_H) return;
	uint8_t x_min = x ? (x - 1u) : 0;
	uint8_t y_min = y ? (y - 1u) : 0;
	uint8_t x_max = (x < SSD1306_W - 1u) ? x + 1u : x;
	uint8_t y_max = (y < SSD1306_H - 1u) ? y + 1u : y;

	for (uint16_t x_pos = x_min; x_pos <= x_max; ++x_pos)
		ssd1306_render_verLine((uint8_t)x_pos, y_min, y_max, 1);
}

// Convert graph values (x from the y-axis, y above the x-axis) to screen pixels.
uint8_t ssd1306_plot_coordinate_to_screen(
	const SSD1306_Plot *plot, uint8_t x, uint8_t y, uint8_t *screen_x, uint8_t *screen_y
) {
	if (!plot || !screen_x || !screen_y ||
		plot->x_max <= plot->origin_x || plot->y_max <= plot->origin_y ||
		plot->x_max >= SSD1306_W || plot->y_max >= SSD1306_H
	) return 0;

	uint8_t plot_width = plot->x_max - plot->origin_x;
	uint8_t plot_height = plot->y_max - plot->origin_y;

	if (plot->swap_axes) {
		if (x > plot_height || y > plot_width) return 0;
		*screen_x = plot->origin_x + y;
		*screen_y = plot->y_max - x;
	} else {
		if (x > plot_width || y > plot_height) return 0;
		*screen_x = plot->origin_x + x;
		*screen_y = plot->y_max - y;
	}
	return 1;
}

// Render each graph value with a marker selected by dot size.
void ssd1306_render_graph_markers(
	const SSD1306_Plot *plot, const Point_t *points, uint8_t length, uint8_t dot_size
) {
	if (!plot || !points) return;
	for (uint8_t i = 0; i < length; ++i) {
		uint8_t screen_x, screen_y;
		if (!ssd1306_plot_coordinate_to_screen(plot, points[i].x, points[i].y, &screen_x, &screen_y))
			continue;
		if (dot_size <= 1u)
			ssd1306_render_pixel(screen_x, screen_y);
		else if (dot_size == 2u)
			ssd1306_render_marker2x2(screen_x, screen_y);
		else
			ssd1306_render_marker3x3(screen_x, screen_y);
	}
}

// Render line segments between each consecutive pair of graph points.
void ssd1306_render_graph_line(
	const SSD1306_Plot *plot, const Point_t *points,
	uint8_t length, uint8_t thickness
) {
	if (!plot || !points || length < 2u) return;
	for (uint8_t i = 1; i < length; ++i) {
		uint8_t x0, y0, x1, y1;

		if (ssd1306_plot_coordinate_to_screen(plot, points[i - 1u].x, points[i - 1u].y, &x0, &y0) &&
			ssd1306_plot_coordinate_to_screen(plot, points[i].x, points[i].y, &x1, &y1)
		) {
			ssd1306_render_line((Point_t){ x0, y0 }, (Point_t){ x1, y1 }, thickness);
		}
	}
}

// Draw filled bars from each graph value down to the plot's x-axis.
void ssd1306_render_graph_bars(
	const SSD1306_Plot *plot, const Point_t *points, uint8_t length, uint8_t bar_width
) {
	if (!plot || !points || !bar_width) return;

	if (plot->swap_axes) {
		for (uint8_t i = 0; i < length; ++i) {
			uint8_t screen_x, screen_y;
			if (!ssd1306_plot_coordinate_to_screen(plot, points[i].x, points[i].y, &screen_x, &screen_y))
				continue;

			uint16_t width = screen_x - plot->origin_x;
			uint16_t height = MIN((uint16_t)bar_width - 1u, (uint16_t)plot->y_max - screen_y);
			ssd1306_render_rect_fill(plot->origin_x, screen_y, (uint8_t)width, (uint8_t)height);
		}
	} else {
		for (uint8_t i = 0; i < length; ++i) {
			uint8_t screen_x, screen_y;
			if (!ssd1306_plot_coordinate_to_screen(plot, points[i].x, points[i].y, &screen_x, &screen_y))
				continue;

			uint16_t width = (uint16_t)bar_width - 1u;
			width = MIN(width, (uint16_t)plot->x_max - screen_x);
			uint8_t height = plot->y_max - screen_y;
			ssd1306_render_rect_fill(screen_x, screen_y, (uint8_t)width, height);
		}
	}
}

// Fill the area between consecutive graph points and the plot's x-axis.
void ssd1306_render_graph_fill(
	const SSD1306_Plot *plot, const Point_t *points, uint8_t length
) {
	if (!plot || !points || length < 2u) return;
	for (uint8_t i = 1; i < length; ++i) {
		uint8_t x0, y0, x1, y1;
		if (!ssd1306_plot_coordinate_to_screen(plot, points[i - 1u].x, points[i - 1u].y, &x0, &y0) ||
			!ssd1306_plot_coordinate_to_screen(plot, points[i].x, points[i].y, &x1, &y1)
		) continue;

		Point_t segment[4] = {
			{ x0, y0 }, { x1, y1 },
			{ x1, plot->y_max },
			{ x0, plot->y_max },
		};
		ssd1306_render_poly_filled(segment, 4);
	}
}

// Render plot axes and tick marks. x_max and y_max are inclusive endpoint coordinates.
uint8_t ssd1306_render_plot_layout(SSD1306_Plot *plot) {
	if (!plot || plot->x_max <= plot->origin_x || plot->y_max <= plot->origin_y) return 0;
	const char *h_label, *v_label;
	uint8_t h_tick, v_tick;

	if (plot->swap_axes) {
		h_label = plot->y_label;
		v_label = plot->x_label;
		h_tick = plot->y_tick_interval;
		v_tick = plot->x_tick_interval;
	} else {
		h_label = plot->x_label;
		v_label = plot->y_label;
		h_tick = plot->x_tick_interval;
		v_tick = plot->y_tick_interval;
	}

	uint8_t right = plot->x_max;
	uint8_t bottom = plot->y_max;

	if (h_label) {
		uint16_t label_width = 0;
		for (const char *c = h_label; *c; ++c)
			label_width += font_7x5.width + 1u;
		if (label_width) label_width--;

		int16_t label_x = (int16_t)right - (int16_t)label_width;
		uint8_t label_y = SUB_IF_GREATER(bottom, font_7x5.height + 1u, 0);
		ssd1306_render_str(h_label, &font_7x5, (uint8_t)MAX(label_x + 1, 0),
							label_y, ROTATE_0);
	}

	if (v_label) {
		uint16_t label_height = 0;
		for (const char *c = v_label; *c; ++c)
			label_height += font_7x5.width + 1u;
		if (label_height) label_height--;

		uint16_t label_x = (uint16_t)plot->origin_x + 2u;
		uint16_t label_y = plot->origin_y;

		if (label_height &&
			label_x + font_7x5.height <= SSD1306_W &&
			label_y + label_height <= SSD1306_H
		) {
			ssd1306_render_str(v_label, &font_7x5, (uint8_t)label_x,
							(uint8_t)label_y, ROTATE_90);
		}
	}
	ssd1306_render_horLine(bottom, plot->origin_x, right);
	ssd1306_render_verLine(plot->origin_x, plot->origin_y, bottom, 1);

	if (h_tick) {
		for (uint16_t x = (uint16_t)plot->origin_x + h_tick; x < right; x += h_tick) {
			ssd1306_render_pixel((uint8_t)x, (uint8_t)(bottom + 1u));
			ssd1306_render_pixel((uint8_t)x, (uint8_t)(bottom + 2u));
		}
	}

	if (v_tick) {
		for (uint16_t y = plot->origin_y; y <= bottom; y += v_tick) {
			ssd1306_render_pixel((uint8_t)(plot->origin_x - 1u), (uint8_t)y);
			ssd1306_render_pixel((uint8_t)(plot->origin_x - 2u), (uint8_t)y);
		}
	}
	return 1;
}

#endif
