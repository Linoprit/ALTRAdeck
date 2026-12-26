extern "C" {

#include <ctype.h>
#include <cmath>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "extmod/vfs.h"
#include "py/mperrno.h"
#include "py/objstr.h"
#include "py/runtime.h"
#include "py/stream.h"
#include "py/misc.h"

#include "fxbuf.h"
#include "../../ALTRAassets/fonts/mono_terminal_10_builtin.h"

extern const mp_obj_type_t mp_type_point;
extern const mp_obj_type_t mp_type_poly;

static mp_obj_t altra_fxbuf_wrap(mp_obj_t buffer, size_t width, size_t height) {
    altra_fxbuf_obj_t *self = mp_obj_malloc(altra_fxbuf_obj_t, &mp_type_fxbuf);
    self->buffer = buffer;
    self->width = width;
    self->height = height;
    self->trans_col = 0;
    self->collis_box = mp_call_function_1(MP_OBJ_FROM_PTR(&mp_type_poly),
        mp_obj_new_list(0, NULL));
    self->font_name = mp_const_none;
    self->font = &mono_terminal_10_font;
    self->font_bitmap = mp_const_none;
    self->font_glyph_data = mp_const_none;
    self->font_first = mono_terminal_10_font.first;
    self->font_last = mono_terminal_10_font.last;
    self->font_y_advance = mono_terminal_10_font.y_advance;
    self->text_size_x = 1;
    self->text_size_y = 1;
    return MP_OBJ_FROM_PTR(self);
}

static uint16_t altra_fxbuf_rgb888_to_rgb565(uint32_t color) {
    return (uint16_t)(((color >> 8) & 0xf800)
        | ((color >> 5) & 0x07e0)
        | ((color >> 3) & 0x001f));
}

static size_t altra_fxbuf_buffer_size(size_t width, size_t height) {
    if (width == 0 || height == 0 || width > UINT16_MAX || height > UINT16_MAX
        || width > SIZE_MAX / 2 / height) {
        mp_raise_ValueError(MP_ERROR_TEXT("fxbuf dimensions are too large"));
    }
    return width * height * 2;
}

mp_obj_t altra_fxbuf_get_trans_col(mp_obj_t self_in) {
    const altra_fxbuf_obj_t *self = static_cast<const altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(self_in));
    return mp_obj_new_int(self->trans_col);
}

mp_obj_t altra_fxbuf_set_trans_col(mp_obj_t self_in, mp_obj_t value_in) {
    mp_int_t value = mp_obj_get_int(value_in);
    if (value < 0 || value > 0xffffff) {
        mp_raise_ValueError(MP_ERROR_TEXT("trans_col must be an RGB888 color"));
    }

    altra_fxbuf_obj_t *self = static_cast<altra_fxbuf_obj_t *>(MP_OBJ_TO_PTR(self_in));
    self->trans_col = value;
    return mp_const_none;
}

mp_obj_t altra_fxbuf_get_collis_box(mp_obj_t self_in) {
    const altra_fxbuf_obj_t *self = static_cast<const altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(self_in));
    return self->collis_box;
}

mp_obj_t altra_fxbuf_set_collis_box(mp_obj_t self_in, mp_obj_t value_in) {
    if (!mp_obj_is_type(value_in, &mp_type_poly)) {
        mp_raise_TypeError(MP_ERROR_TEXT("collis_box must be a poly"));
    }

    altra_fxbuf_obj_t *self = static_cast<altra_fxbuf_obj_t *>(MP_OBJ_TO_PTR(self_in));
    self->collis_box = value_in;
    return mp_const_none;
}

mp_obj_t altra_fxbuf_to_rgb565(mp_obj_t color_in) {
    mp_int_t color = mp_obj_get_int(color_in);
    if (color < 0 || color > 0xffffff) {
        mp_raise_ValueError(MP_ERROR_TEXT("RGB888 color must be in range 0..0xFFFFFF"));
    }

    mp_obj_t channels[] = {
        mp_obj_new_int((color >> 19) & 0x1f),
        mp_obj_new_int((color >> 10) & 0x3f),
        mp_obj_new_int((color >> 3) & 0x1f),
    };
    return mp_obj_new_tuple(MP_ARRAY_SIZE(channels), channels);
}

mp_obj_t altra_fxbuf_to_color(mp_obj_t red_in, mp_obj_t green_in, mp_obj_t blue_in) {
    mp_int_t red = mp_obj_get_int(red_in);
    mp_int_t green = mp_obj_get_int(green_in);
    mp_int_t blue = mp_obj_get_int(blue_in);
    if (red < 0 || red > 255 || green < 0 || green > 255 || blue < 0 || blue > 255) {
        mp_raise_ValueError(MP_ERROR_TEXT("RGB888 channels must be in range 0..255"));
    }

    uint32_t color = ((uint32_t)red << 16) | ((uint32_t)green << 8) | (uint32_t)blue;
    return mp_obj_new_int_from_uint(color);
}

bool altra_fxbuf_get_info(mp_obj_t obj, size_t *width, size_t *height) {
    if (!mp_obj_is_type(obj, &mp_type_fxbuf)) {
        return false;
    }
    const altra_fxbuf_obj_t *self = static_cast<const altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(obj));
    *width = self->width;
    *height = self->height;
    return true;
}

void altra_fxbuf_attr(mp_obj_t self_in, qstr attr, mp_obj_t *dest) {
    altra_fxbuf_obj_t *self = static_cast<altra_fxbuf_obj_t *>(MP_OBJ_TO_PTR(self_in));
    if (dest[0] == MP_OBJ_NULL) {
        if (attr == MP_QSTR_width) {
            dest[0] = mp_obj_new_int_from_uint(self->width);
        } else if (attr == MP_QSTR_height) {
            dest[0] = mp_obj_new_int_from_uint(self->height);
        } else if (attr == MP_QSTR_collis_box) {
            dest[0] = self->collis_box;
        } else {
            dest[1] = MP_OBJ_SENTINEL;
        }
    } else if (dest[1] != MP_OBJ_NULL) {
        if (attr == MP_QSTR_collis_box) {
            altra_fxbuf_set_collis_box(self_in, dest[1]);
            dest[0] = MP_OBJ_NULL;
        } else {
            dest[1] = MP_OBJ_SENTINEL;
        }
    }
}

mp_int_t altra_fxbuf_get_buffer(mp_obj_t self_in, mp_buffer_info_t *bufinfo,
    mp_uint_t flags) {
    altra_fxbuf_obj_t *self = static_cast<altra_fxbuf_obj_t *>(MP_OBJ_TO_PTR(self_in));
    return mp_get_buffer(self->buffer, bufinfo, flags) ? 0 : 1;
}

mp_obj_t altra_fxbuf_get_raw(mp_obj_t self_in) {
    const altra_fxbuf_obj_t *self = static_cast<const altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(self_in));
    return self->buffer;
}

void altra_fxbuf_fill(mp_obj_t self_in, mp_int_t color) {
    altra_fxbuf_obj_t *self = static_cast<altra_fxbuf_obj_t *>(MP_OBJ_TO_PTR(self_in));
    mp_buffer_info_t raw;
    mp_get_buffer_raise(self->buffer, &raw, MP_BUFFER_WRITE);
    uint16_t *pixels = static_cast<uint16_t *>(raw.buf);
    size_t count = self->width * self->height;
    uint16_t rgb565 = (uint16_t)color;
    for (size_t i = 0; i < count; ++i) {
        pixels[i] = rgb565;
    }
}

void altra_fxbuf_blit(mp_obj_t self_in, mp_obj_t source_in, mp_int_t x,
    mp_int_t y) {
    if (!mp_obj_is_type(self_in, &mp_type_fxbuf)
        || !mp_obj_is_type(source_in, &mp_type_fxbuf)) {
        mp_raise_TypeError(MP_ERROR_TEXT("blit expects an fxbuf source"));
    }

    altra_fxbuf_obj_t *destination = static_cast<altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(self_in));
    const altra_fxbuf_obj_t *source = static_cast<const altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(source_in));
    if (x >= (mp_int_t)destination->width || y >= (mp_int_t)destination->height
        || x <= -(mp_int_t)source->width || y <= -(mp_int_t)source->height) {
        return;
    }

    size_t source_x = x < 0 ? (size_t)-x : 0;
    size_t source_y = y < 0 ? (size_t)-y : 0;
    size_t destination_x = x > 0 ? (size_t)x : 0;
    size_t destination_y = y > 0 ? (size_t)y : 0;
    size_t copy_width = MIN(source->width - source_x,
        destination->width - destination_x);
    size_t copy_height = MIN(source->height - source_y,
        destination->height - destination_y);
    mp_buffer_info_t destination_raw;
    mp_buffer_info_t source_raw;
    mp_get_buffer_raise(destination->buffer, &destination_raw, MP_BUFFER_WRITE);
    mp_get_buffer_raise(source->buffer, &source_raw, MP_BUFFER_READ);
    uint16_t *destination_pixels = static_cast<uint16_t *>(destination_raw.buf);
    const uint16_t *source_pixels = static_cast<const uint16_t *>(source_raw.buf);
    uint16_t trans_key = altra_fxbuf_rgb888_to_rgb565(source->trans_col);

    for (size_t row = 0; row < copy_height; ++row) {
        uint16_t *destination_row = destination_pixels
            + (destination_y + row) * destination->width + destination_x;
        const uint16_t *source_row = source_pixels
            + (source_y + row) * source->width + source_x;
        for (size_t column = 0; column < copy_width; ++column) {
            uint16_t pixel = source_row[column];
            if (pixel != trans_key) {
                destination_row[column] = pixel;
            }
        }
    }
}

static altra_fxbuf_obj_t *altra_fxbuf_from_obj(mp_obj_t self_in) {
    return static_cast<altra_fxbuf_obj_t *>(MP_OBJ_TO_PTR(self_in));
}

static void altra_fxbuf_set_pixel(altra_fxbuf_obj_t *self, mp_int_t x,
    mp_int_t y, mp_int_t color) {
    if (x < 0 || y < 0 || (size_t)x >= self->width || (size_t)y >= self->height) {
        return;
    }
    mp_buffer_info_t raw;
    mp_get_buffer_raise(self->buffer, &raw, MP_BUFFER_WRITE);
    static_cast<uint16_t *>(raw.buf)[(size_t)y * self->width + (size_t)x]
        = (uint16_t)color;
}

void altra_fxbuf_scroll(mp_obj_t self_in, mp_int_t x, mp_int_t y) {
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    mp_buffer_info_t raw;
    mp_get_buffer_raise(self->buffer, &raw, MP_BUFFER_WRITE);
    uint16_t *pixels = static_cast<uint16_t *>(raw.buf);
    size_t count = self->width * self->height;
    uint16_t *copy = m_new(uint16_t, count);
    memcpy(copy, pixels, count * sizeof(uint16_t));
    memset(pixels, 0, count * sizeof(uint16_t));
    for (size_t row = 0; row < self->height; ++row) {
        for (size_t column = 0; column < self->width; ++column) {
            mp_int_t source_x = (mp_int_t)column - x;
            mp_int_t source_y = (mp_int_t)row - y;
            if (source_x >= 0 && source_x < (mp_int_t)self->width
                && source_y >= 0 && source_y < (mp_int_t)self->height) {
                pixels[row * self->width + column]
                    = copy[(size_t)source_y * self->width + (size_t)source_x];
            }
        }
    }
    m_del(uint16_t, copy, count);
}

void altra_fxbuf_draw_line(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t x1, mp_int_t y1, mp_int_t color) {
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    mp_int_t dx = labs((long)(x1 - x0));
    mp_int_t sx = x0 < x1 ? 1 : -1;
    mp_int_t dy = -labs((long)(y1 - y0));
    mp_int_t sy = y0 < y1 ? 1 : -1;
    mp_int_t error = dx + dy;
    for (;;) {
        altra_fxbuf_set_pixel(self, x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        mp_int_t e2 = 2 * error;
        if (e2 >= dy) {
            error += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            error += dx;
            y0 += sy;
        }
    }
}

void altra_fxbuf_draw_fast_vline(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t h, mp_int_t color) {
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    mp_int_t y1 = h >= 0 ? y + h - 1 : y + h + 1;
    if (y1 < y) {
        mp_int_t tmp = y;
        y = y1;
        y1 = tmp;
    }
    for (mp_int_t row = y; row <= y1; ++row) {
        altra_fxbuf_set_pixel(self, x, row, color);
    }
}

void altra_fxbuf_draw_fast_hline(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t color) {
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    mp_int_t x1 = w >= 0 ? x + w - 1 : x + w + 1;
    if (x1 < x) {
        mp_int_t tmp = x;
        x = x1;
        x1 = tmp;
    }
    for (mp_int_t column = x; column <= x1; ++column) {
        altra_fxbuf_set_pixel(self, column, y, color);
    }
}

void altra_fxbuf_draw_rect(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t h, mp_int_t color) {
    if (w == 0 || h == 0) {
        return;
    }
    if (w < 0) {
        x += w + 1;
        w = -w;
    }
    if (h < 0) {
        y += h + 1;
        h = -h;
    }
    altra_fxbuf_draw_fast_hline(self_in, x, y, w, color);
    altra_fxbuf_draw_fast_hline(self_in, x, y + h - 1, w, color);
    altra_fxbuf_draw_fast_vline(self_in, x, y, h, color);
    altra_fxbuf_draw_fast_vline(self_in, x + w - 1, y, h, color);
}

void altra_fxbuf_fill_rect(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t h, mp_int_t color) {
    if (w <= 0 || h <= 0) {
        return;
    }
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    mp_int_t x1 = x + w;
    mp_int_t y1 = y + h;
    mp_int_t left = x < 0 ? 0 : x;
    mp_int_t top = y < 0 ? 0 : y;
    mp_int_t right = x1 > (mp_int_t)self->width ? (mp_int_t)self->width : x1;
    mp_int_t bottom = y1 > (mp_int_t)self->height ? (mp_int_t)self->height : y1;
    if (left >= right || top >= bottom) {
        return;
    }
    mp_buffer_info_t raw;
    mp_get_buffer_raise(self->buffer, &raw, MP_BUFFER_WRITE);
    uint16_t *pixels = static_cast<uint16_t *>(raw.buf);
    for (mp_int_t row = top; row < bottom; ++row) {
        uint16_t *line = pixels + (size_t)row * self->width;
        for (mp_int_t column = left; column < right; ++column) {
            line[column] = (uint16_t)color;
        }
    }
}

void altra_fxbuf_draw_circle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t r, mp_int_t color) {
    if (r < 0) {
        return;
    }
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    mp_int_t f = 1 - r;
    mp_int_t dd_f_x = 1;
    mp_int_t dd_f_y = -2 * r;
    mp_int_t x = 0;
    mp_int_t y = r;
    while (x <= y) {
        altra_fxbuf_set_pixel(self, x0 + x, y0 + y, color);
        altra_fxbuf_set_pixel(self, x0 - x, y0 + y, color);
        altra_fxbuf_set_pixel(self, x0 + x, y0 - y, color);
        altra_fxbuf_set_pixel(self, x0 - x, y0 - y, color);
        altra_fxbuf_set_pixel(self, x0 + y, y0 + x, color);
        altra_fxbuf_set_pixel(self, x0 - y, y0 + x, color);
        altra_fxbuf_set_pixel(self, x0 + y, y0 - x, color);
        altra_fxbuf_set_pixel(self, x0 - y, y0 - x, color);
        if (f >= 0) {
            --y;
            dd_f_y += 2;
            f += dd_f_y;
        }
        ++x;
        dd_f_x += 2;
        f += dd_f_x;
    }
}

void altra_fxbuf_fill_circle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t r, mp_int_t color) {
    if (r < 0) {
        return;
    }
    for (mp_int_t y = -r; y <= r; ++y) {
        mp_int_t half = (mp_int_t)sqrt((double)(r * r - y * y));
        altra_fxbuf_draw_fast_hline(self_in, x0 - half, y0 + y, 2 * half + 1, color);
    }
}

void altra_fxbuf_fill_quarter_circle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t r, mp_uint_t corners, mp_int_t color) {
    if (r < 0) {
        return;
    }
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    for (mp_int_t dy = -r; dy <= r; ++dy) {
        mp_int_t dx_limit = (mp_int_t)sqrt((double)(r * r - dy * dy));
        for (mp_int_t dx = -dx_limit; dx <= dx_limit; ++dx) {
            mp_uint_t corner = 0;
            if (dx >= 0 && dy >= 0) corner = 1;
            else if (dx < 0 && dy >= 0) corner = 2;
            else if (dx < 0 && dy < 0) corner = 4;
            else corner = 8;
            if (corners & corner) {
                altra_fxbuf_set_pixel(self, x0 + dx, y0 + dy, color);
            }
        }
    }
}

void altra_fxbuf_draw_ellipse(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t rw, mp_int_t rh, mp_int_t color) {
    if (rw < 0 || rh < 0) {
        return;
    }
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    mp_int_t rx = rw;
    mp_int_t ry = rh;
    for (mp_int_t y = -ry; y <= ry; ++y) {
        mp_int_t dx = ry == 0 ? rx : (mp_int_t)(rx * sqrt((double)MAX(0, ry * ry - y * y)) / ry);
        altra_fxbuf_set_pixel(self, x0 - dx, y0 + y, color);
        altra_fxbuf_set_pixel(self, x0 + dx, y0 + y, color);
    }
    for (mp_int_t x = -rx; x <= rx; ++x) {
        mp_int_t dy = rx == 0 ? ry : (mp_int_t)(ry * sqrt((double)MAX(0, rx * rx - x * x)) / rx);
        altra_fxbuf_set_pixel(self, x0 + x, y0 - dy, color);
        altra_fxbuf_set_pixel(self, x0 + x, y0 + dy, color);
    }
}

void altra_fxbuf_fill_ellipse(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t rw, mp_int_t rh, mp_int_t color) {
    if (rw < 0 || rh < 0) {
        return;
    }
    for (mp_int_t y = -rh; y <= rh; ++y) {
        mp_int_t dx = rh == 0 ? rw : (mp_int_t)(rw * sqrt((double)MAX(0, rh * rh - y * y)) / rh);
        altra_fxbuf_draw_fast_hline(self_in, x0 - dx, y0 + y, 2 * dx + 1, color);
    }
}

void altra_fxbuf_draw_triangle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t x1, mp_int_t y1, mp_int_t x2, mp_int_t y2, mp_int_t color) {
    altra_fxbuf_draw_line(self_in, x0, y0, x1, y1, color);
    altra_fxbuf_draw_line(self_in, x1, y1, x2, y2, color);
    altra_fxbuf_draw_line(self_in, x2, y2, x0, y0, color);
}

void altra_fxbuf_fill_triangle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t x1, mp_int_t y1, mp_int_t x2, mp_int_t y2, mp_int_t color) {
    if (y0 > y1) { mp_int_t t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y0 > y2) { mp_int_t t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
    if (y1 > y2) { mp_int_t t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
    for (mp_int_t y = y0; y <= y2; ++y) {
        mp_int_t xa = x0;
        mp_int_t xb = x0;
        if (y1 != y0) {
            xa = x0 + (x1 - x0) * (y - y0) / (y1 - y0);
        }
        if (y2 != y0) {
            xb = x0 + (x2 - x0) * (y - y0) / (y2 - y0);
        }
        if (y >= y1 && y2 != y1) {
            xa = x1 + (x2 - x1) * (y - y1) / (y2 - y1);
        }
        if (xa > xb) {
            mp_int_t t = xa;
            xa = xb;
            xb = t;
        }
        altra_fxbuf_draw_fast_hline(self_in, xa, y, xb - xa + 1, color);
    }
}

void altra_fxbuf_draw_round_rect(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t h, mp_int_t radius, mp_int_t color) {
    if (radius < 0) radius = 0;
    if (radius > w / 2) radius = w / 2;
    if (radius > h / 2) radius = h / 2;
    altra_fxbuf_draw_fast_hline(self_in, x + radius, y, w - 2 * radius, color);
    altra_fxbuf_draw_fast_hline(self_in, x + radius, y + h - 1, w - 2 * radius, color);
    altra_fxbuf_draw_fast_vline(self_in, x, y + radius, h - 2 * radius, color);
    altra_fxbuf_draw_fast_vline(self_in, x + w - 1, y + radius, h - 2 * radius, color);
    altra_fxbuf_draw_line(self_in, x + radius, y, x + w - radius - 1, y, color);
    altra_fxbuf_draw_line(self_in, x + radius, y + h - 1, x + w - radius - 1, y + h - 1, color);
}

void altra_fxbuf_fill_round_rect(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t h, mp_int_t radius, mp_int_t color) {
    if (radius < 0) radius = 0;
    if (radius > w / 2) radius = w / 2;
    if (radius > h / 2) radius = h / 2;
    altra_fxbuf_fill_rect(self_in, x + radius, y, w - 2 * radius, h, color);
    altra_fxbuf_fill_rect(self_in, x, y + radius, w, h - 2 * radius, color);
    altra_fxbuf_fill_quarter_circle(self_in, x + radius, y + radius, radius, 4, color);
    altra_fxbuf_fill_quarter_circle(self_in, x + w - radius - 1, y + radius, radius, 8, color);
    altra_fxbuf_fill_quarter_circle(self_in, x + radius, y + h - radius - 1, radius, 1, color);
    altra_fxbuf_fill_quarter_circle(self_in, x + w - radius - 1, y + h - radius - 1, radius, 2, color);
}

void altra_fxbuf_draw_rotated_rect(mp_obj_t self_in, mp_int_t cx, mp_int_t cy,
    mp_int_t w, mp_int_t h, mp_int_t angle, mp_int_t color) {
    double radians = angle * M_PI / 180.0;
    double cosine = cos(radians);
    double sine = sin(radians);
    mp_int_t corners[4][2] = {
        {(mp_int_t)(-w / 2), (mp_int_t)(-h / 2)},
        {(mp_int_t)(w / 2), (mp_int_t)(-h / 2)},
        {(mp_int_t)(w / 2), (mp_int_t)(h / 2)},
        {(mp_int_t)(-w / 2), (mp_int_t)(h / 2)},
    };
    mp_int_t px[4];
    mp_int_t py[4];
    for (mp_int_t i = 0; i < 4; ++i) {
        px[i] = cx + (mp_int_t)round(corners[i][0] * cosine - corners[i][1] * sine);
        py[i] = cy + (mp_int_t)round(corners[i][0] * sine + corners[i][1] * cosine);
    }
    for (mp_int_t i = 0; i < 4; ++i) {
        altra_fxbuf_draw_line(self_in, px[i], py[i], px[(i + 1) % 4], py[(i + 1) % 4], color);
    }
}

void altra_fxbuf_fill_rotated_rect(mp_obj_t self_in, mp_int_t cx, mp_int_t cy,
    mp_int_t w, mp_int_t h, mp_int_t angle, mp_int_t color) {
    double radians = angle * M_PI / 180.0;
    double cosine = cos(radians);
    double sine = sin(radians);
    mp_int_t corners[4][2] = {
        {(mp_int_t)(-w / 2), (mp_int_t)(-h / 2)},
        {(mp_int_t)(w / 2), (mp_int_t)(-h / 2)},
        {(mp_int_t)(w / 2), (mp_int_t)(h / 2)},
        {(mp_int_t)(-w / 2), (mp_int_t)(h / 2)},
    };
    mp_int_t px[4];
    mp_int_t py[4];
    mp_int_t min_x = INT32_MAX;
    mp_int_t max_x = INT32_MIN;
    mp_int_t min_y = INT32_MAX;
    mp_int_t max_y = INT32_MIN;
    for (mp_int_t i = 0; i < 4; ++i) {
        px[i] = cx + (mp_int_t)round(corners[i][0] * cosine - corners[i][1] * sine);
        py[i] = cy + (mp_int_t)round(corners[i][0] * sine + corners[i][1] * cosine);
        min_x = MIN(min_x, px[i]);
        max_x = MAX(max_x, px[i]);
        min_y = MIN(min_y, py[i]);
        max_y = MAX(max_y, py[i]);
    }
    for (mp_int_t y = min_y; y <= max_y; ++y) {
        mp_int_t crossings[4];
        mp_int_t count = 0;
        for (mp_int_t i = 0, j = 3; i < 4; j = i++) {
            if ((py[i] > y) != (py[j] > y)) {
                crossings[count++] = px[i] + (y - py[i]) * (px[j] - px[i]) / (py[j] - py[i]);
            }
        }
        for (mp_int_t i = 0; i < count; ++i) {
            for (mp_int_t j = i + 1; j < count; ++j) {
                if (crossings[j] < crossings[i]) {
                    mp_int_t t = crossings[i];
                    crossings[i] = crossings[j];
                    crossings[j] = t;
                }
            }
        }
        for (mp_int_t i = 0; i + 1 < count; i += 2) {
            altra_fxbuf_draw_fast_hline(self_in, crossings[i], y,
                crossings[i + 1] - crossings[i] + 1, color);
        }
    }
}

mp_obj_t altra_fxbuf_load_font(mp_obj_t self_in, mp_obj_t name_in) {
    if (!mp_obj_is_str(name_in)) {
        mp_raise_TypeError(MP_ERROR_TEXT("font_name must be a string"));
    }

    size_t length;
    const char *name = mp_obj_str_get_data(name_in, &length);
    if (length >= 3 && memcmp(name + length - 3, ".py", 3) == 0) {
        length -= 3;
    }
    if (length == 0 || length > 64) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid font name"));
    }

    for (size_t i = 0; i < length; ++i) {
        if (!((name[i] >= 'a' && name[i] <= 'z')
                || (name[i] >= 'A' && name[i] <= 'Z')
                || (name[i] >= '0' && name[i] <= '9')
                || name[i] == '_')) {
            mp_raise_ValueError(MP_ERROR_TEXT("font name must be a module name"));
        }
    }

    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    if (length == strlen("mono_terminal_10")
        && memcmp(name, "mono_terminal_10", length) == 0) {
        self->font = &mono_terminal_10_font;
        self->font_bitmap = mp_const_none;
        self->font_glyph_data = mp_const_none;
        self->font_first = self->font->first;
        self->font_last = self->font->last;
        self->font_y_advance = self->font->y_advance;
        self->font_name = name_in;
        return mp_const_none;
    }

    mp_obj_t module = mp_import_name(qstr_from_str("ALTRAassets.fonts"), mp_const_true,
        MP_OBJ_NEW_SMALL_INT(0));
    mp_obj_t load_data = mp_load_attr(module, MP_QSTR_load_font_data);
    mp_obj_t normalized_name = mp_obj_new_str(name, length);
    mp_obj_t font_data = mp_call_function_1(load_data, normalized_name);
    size_t data_len;
    mp_obj_t *data_items;
    mp_obj_get_array(font_data, &data_len, &data_items);
    if (data_len != 5) {
        mp_raise_ValueError(MP_ERROR_TEXT("font data must contain five fields"));
    }

    mp_int_t first = mp_obj_get_int(data_items[0]);
    mp_int_t last = mp_obj_get_int(data_items[1]);
    mp_int_t y_advance = mp_obj_get_int(data_items[2]);
    if (first < 0 || last < first || last > UINT16_MAX
        || y_advance < 0 || y_advance > UINT8_MAX) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid font character range or line height"));
    }
    mp_buffer_info_t bitmap;
    mp_buffer_info_t glyphs;
    mp_get_buffer_raise(data_items[3], &bitmap, MP_BUFFER_READ);
    mp_get_buffer_raise(data_items[4], &glyphs, MP_BUFFER_READ);
    size_t glyph_count = (size_t)(last - first + 1);
    if (glyphs.len != glyph_count * 7) {
        mp_raise_ValueError(MP_ERROR_TEXT("font glyph data has an invalid size"));
    }
    const uint8_t *glyph_bytes = static_cast<const uint8_t *>(glyphs.buf);
    for (size_t i = 0; i < glyph_count; ++i) {
        const uint8_t *glyph = glyph_bytes + i * 7;
        size_t offset = glyph[0] | ((size_t)glyph[1] << 8);
        size_t width = glyph[2];
        size_t height = glyph[3];
        size_t glyph_bytes_needed = (width * height + 7) / 8;
        if (offset > bitmap.len || glyph_bytes_needed > bitmap.len - offset) {
            mp_raise_ValueError(MP_ERROR_TEXT("font glyph exceeds bitmap data"));
        }
    }

    self->font = NULL;
    self->font_bitmap = data_items[3];
    self->font_glyph_data = data_items[4];
    self->font_first = first;
    self->font_last = last;
    self->font_y_advance = y_advance;
    self->font_name = name_in;
    return mp_const_none;
}

mp_obj_t altra_fxbuf_set_text_size(mp_obj_t self_in, mp_obj_t sx_in,
    mp_obj_t sy_in) {
    mp_int_t sx = mp_obj_get_int(sx_in);
    mp_int_t sy = sy_in == MP_OBJ_NULL ? sx : mp_obj_get_int(sy_in);
    if (sx < 1 || sy < 1) {
        mp_raise_ValueError(MP_ERROR_TEXT("text size must be positive"));
    }
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    self->text_size_x = (mp_uint_t)sx;
    self->text_size_y = (mp_uint_t)sy;
    return mp_const_none;
}

mp_obj_t altra_fxbuf_get_line_height(mp_obj_t self_in) {
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    return mp_obj_new_int(self->font_y_advance * self->text_size_y);
}

static const uint8_t altra_fxbuf_font5x7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, {0x00,0x00,0x5f,0x00,0x00},
    {0x00,0x07,0x00,0x07,0x00}, {0x14,0x7f,0x14,0x7f,0x14},
    {0x24,0x2a,0x7f,0x2a,0x12}, {0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50}, {0x00,0x05,0x03,0x00,0x00},
    {0x00,0x1c,0x22,0x41,0x00}, {0x00,0x41,0x22,0x1c,0x00},
    {0x14,0x08,0x3e,0x08,0x14}, {0x08,0x08,0x3e,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00}, {0x08,0x08,0x08,0x08,0x08},
    {0x00,0x60,0x60,0x00,0x00}, {0x20,0x10,0x08,0x04,0x02},
    {0x3e,0x51,0x49,0x45,0x3e}, {0x00,0x42,0x7f,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46}, {0x21,0x41,0x45,0x4b,0x31},
    {0x18,0x14,0x12,0x7f,0x10}, {0x27,0x45,0x45,0x45,0x39},
    {0x3c,0x4a,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1e},
    {0x00,0x36,0x36,0x00,0x00}, {0x00,0x56,0x36,0x00,0x00},
    {0x08,0x14,0x22,0x41,0x00}, {0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08}, {0x02,0x01,0x51,0x09,0x06},
    {0x32,0x49,0x79,0x41,0x3e}, {0x7e,0x11,0x11,0x11,0x7e},
    {0x7f,0x49,0x49,0x49,0x36}, {0x3e,0x41,0x41,0x41,0x22},
    {0x7f,0x41,0x41,0x22,0x1c}, {0x7f,0x49,0x49,0x49,0x41},
    {0x7f,0x09,0x09,0x09,0x01}, {0x3e,0x41,0x49,0x49,0x7a},
    {0x7f,0x08,0x08,0x08,0x7f}, {0x00,0x41,0x7f,0x41,0x00},
    {0x20,0x40,0x41,0x3f,0x01}, {0x7f,0x08,0x14,0x22,0x41},
    {0x7f,0x40,0x40,0x40,0x40}, {0x7f,0x02,0x0c,0x02,0x7f},
    {0x7f,0x04,0x08,0x10,0x7f}, {0x3e,0x41,0x41,0x41,0x3e},
    {0x7f,0x09,0x09,0x09,0x06}, {0x3e,0x41,0x51,0x21,0x5e},
    {0x7f,0x09,0x19,0x29,0x46}, {0x46,0x49,0x49,0x49,0x31},
    {0x01,0x01,0x7f,0x01,0x01}, {0x3f,0x40,0x40,0x40,0x3f},
    {0x1f,0x20,0x40,0x20,0x1f}, {0x7f,0x20,0x18,0x20,0x7f},
    {0x63,0x14,0x08,0x14,0x63}, {0x03,0x04,0x78,0x04,0x03},
    {0x61,0x51,0x49,0x45,0x43}, {0x00,0x7f,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20}, {0x00,0x41,0x41,0x7f,0x00},
    {0x04,0x02,0x01,0x02,0x04}, {0x40,0x40,0x40,0x40,0x40},
    {0x00,0x01,0x02,0x04,0x00}, {0x20,0x54,0x54,0x54,0x78},
    {0x7f,0x48,0x44,0x44,0x38}, {0x38,0x44,0x44,0x44,0x20},
    {0x38,0x44,0x44,0x48,0x7f}, {0x38,0x54,0x54,0x54,0x18},
    {0x08,0x7e,0x48,0x48,0x20}, {0x18,0x24,0x24,0x24,0x7c},
    {0x7f,0x08,0x04,0x04,0x78}, {0x00,0x44,0x7d,0x40,0x00},
    {0x20,0x40,0x44,0x3d,0x00}, {0x7f,0x10,0x28,0x44,0x00},
    {0x00,0x41,0x7f,0x40,0x00}, {0x7c,0x04,0x18,0x04,0x78},
    {0x7c,0x08,0x04,0x04,0x78}, {0x38,0x44,0x44,0x44,0x38},
    {0x7c,0x14,0x14,0x14,0x08}, {0x08,0x14,0x14,0x18,0x7c},
    {0x7c,0x08,0x04,0x04,0x08}, {0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3f,0x44,0x40,0x20}, {0x3c,0x40,0x40,0x20,0x7c},
    {0x1c,0x20,0x40,0x20,0x1c}, {0x3c,0x40,0x30,0x40,0x3c},
    {0x44,0x28,0x10,0x28,0x44}, {0x0c,0x50,0x50,0x50,0x3c},
    {0x44,0x64,0x54,0x4c,0x44}, {0x00,0x08,0x36,0x41,0x00},
};

static bool altra_fxbuf_get_glyph(altra_fxbuf_obj_t *self, mp_uint_t character,
    const uint8_t **bitmap, altra_gfxglyph_t *glyph) {
    if (character < self->font_first || character > self->font_last) {
        return false;
    }

    size_t index = character - self->font_first;
    if (self->font != NULL) {
        *bitmap = self->font->bitmap;
        *glyph = self->font->glyph[index];
        return true;
    }

    mp_buffer_info_t bitmap_buffer;
    mp_buffer_info_t glyph_buffer;
    mp_get_buffer_raise(self->font_bitmap, &bitmap_buffer, MP_BUFFER_READ);
    mp_get_buffer_raise(self->font_glyph_data, &glyph_buffer, MP_BUFFER_READ);
    const uint8_t *data = static_cast<const uint8_t *>(glyph_buffer.buf) + index * 7;
    glyph->bitmap_offset = data[0] | ((uint16_t)data[1] << 8);
    glyph->width = data[2];
    glyph->height = data[3];
    glyph->x_advance = data[4];
    glyph->x_offset = data[5] < 128 ? data[5] : (mp_int_t)data[5] - 256;
    glyph->y_offset = data[6] < 128 ? data[6] : (mp_int_t)data[6] - 256;
    *bitmap = static_cast<const uint8_t *>(bitmap_buffer.buf);
    return true;
}

mp_int_t altra_fxbuf_draw_char(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_uint_t c, mp_int_t color, mp_int_t bg, mp_uint_t size_x,
    mp_uint_t size_y) {
    if (size_x == 0) size_x = 1;
    if (size_y == 0) size_y = 1;
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    const uint8_t *bitmap;
    altra_gfxglyph_t glyph;
    if (altra_fxbuf_get_glyph(self, c, &bitmap, &glyph)) {
        for (mp_uint_t row = 0; row < glyph.height; ++row) {
            for (mp_uint_t column = 0; column < glyph.width; ++column) {
                mp_uint_t bit = (mp_uint_t)glyph.bitmap_offset * 8
                    + row * glyph.width + column;
                bool set = (bitmap[bit / 8] & (0x80u >> (bit & 7))) != 0;
                mp_int_t pixel_x = x + glyph.x_offset * size_x + column * size_x;
                mp_int_t pixel_y = y + glyph.y_offset * size_y + row * size_y;
                for (mp_uint_t sy = 0; sy < size_y; ++sy) {
                    for (mp_uint_t sx = 0; sx < size_x; ++sx) {
                        altra_fxbuf_set_pixel(self, pixel_x + sx, pixel_y + sy,
                            set ? color : bg);
                    }
                }
            }
        }
        return (mp_int_t)glyph.x_advance * (mp_int_t)size_x;
    }
    if (self->font != NULL || self->font_bitmap != mp_const_none) {
        return 6 * (mp_int_t)size_x;
    }
    mp_uint_t index = c >= 32 && c < 127 ? c - 32 : 0;
    for (mp_uint_t column = 0; column < 5; ++column) {
        uint8_t line = altra_fxbuf_font5x7[index][column];
        for (mp_uint_t row = 0; row < 7; ++row) {
            mp_int_t pixel_x = x + column * size_x;
            mp_int_t pixel_y = y + row * size_y;
            mp_int_t pixel = (line & (1u << row)) ? color : bg;
            for (mp_uint_t sy = 0; sy < size_y; ++sy) {
                for (mp_uint_t sx = 0; sx < size_x; ++sx) {
                    altra_fxbuf_set_pixel(self, pixel_x + sx, pixel_y + sy, pixel);
                }
            }
        }
    }
    for (mp_uint_t sx = 0; sx < size_x; ++sx) {
        for (mp_uint_t row = 0; row < 7 * size_y; ++row) {
            altra_fxbuf_set_pixel(self, x + 5 * size_x + sx, y + row, bg);
        }
    }
    return 6 * (mp_int_t)size_x;
}

mp_obj_t altra_fxbuf_draw_string(mp_obj_t self_in, mp_obj_t string_in,
    mp_int_t x, mp_int_t y, mp_int_t color, mp_int_t bg) {
    size_t length;
    const char *text = mp_obj_str_get_data(string_in, &length);
    altra_fxbuf_obj_t *self = altra_fxbuf_from_obj(self_in);
    mp_int_t px = x;
    mp_int_t string_width = 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)text[i];
        mp_int_t advance = altra_fxbuf_draw_char(self_in, px, y, c, color, bg,
            self->text_size_x, self->text_size_y);
        px += advance;
        string_width += advance;
    }
    return mp_obj_new_int(string_width);
}

mp_obj_t altra_fxbuf_make_new(const mp_obj_type_t *type, size_t n_args,
    size_t n_kw, const mp_obj_t *args) {
    (void)type;
    mp_arg_check_num(n_args, n_kw, 2, 2, false);
    mp_int_t width = mp_obj_get_int(args[0]);
    mp_int_t height = mp_obj_get_int(args[1]);
    if (width < 1 || height < 1 || width > UINT16_MAX || height > UINT16_MAX) {
        mp_raise_ValueError(MP_ERROR_TEXT("fxbuf dimensions must be in range 1..65535"));
    }

    size_t buffer_size = altra_fxbuf_buffer_size(width, height);
    uint8_t *pixels = m_new0(uint8_t, buffer_size);
    mp_obj_t buffer = mp_obj_new_bytearray_by_ref(buffer_size, pixels);
    return altra_fxbuf_wrap(buffer, width, height);
}

static mp_obj_t altra_fxbuf_make_path(mp_obj_t filename_in, const char *suffix) {
    if (!mp_obj_is_str(filename_in)) {
        mp_raise_TypeError(MP_ERROR_TEXT("filename must be a string"));
    }

    GET_STR_DATA_LEN(filename_in, filename_data, filename_len);
    size_t suffix_len = strlen(suffix);
    size_t base_len = filename_len;
    if ((base_len >= 5 && memcmp(filename_data + base_len - 5, ".data", 5) == 0)
        || (base_len >= 5 && memcmp(filename_data + base_len - 5, ".json", 5) == 0)) {
        base_len -= 5;
    }

    vstr_t path;
    vstr_init(&path, base_len + suffix_len);
    vstr_add_strn(&path, (const char *)filename_data, base_len);
    vstr_add_strn(&path, suffix, suffix_len);
    return mp_obj_new_str_from_vstr(&path);
}

static mp_obj_t altra_fxbuf_open_file(mp_obj_t path, const char *mode) {
    mp_obj_t args[] = {
        path,
        mp_obj_new_str_from_cstr(mode),
    };
    return mp_call_function_n_kw(MP_OBJ_FROM_PTR(&mp_vfs_open_obj),
        MP_ARRAY_SIZE(args), 0, args);
}

static void altra_fxbuf_write_file(mp_obj_t path, const void *data, size_t len) {
    mp_obj_t file = altra_fxbuf_open_file(path, "wb");
    int errcode;
    mp_uint_t written = mp_stream_rw(file, (void *)data, len, &errcode, MP_STREAM_RW_WRITE);
    if (errcode != 0) {
        mp_stream_close(file);
        mp_raise_OSError(errcode);
    }
    if (written != len) {
        mp_stream_close(file);
        mp_raise_OSError(MP_EIO);
    }
    mp_stream_close(file);
}

static mp_obj_t altra_fxbuf_read_file(mp_obj_t path) {
    mp_obj_t file = altra_fxbuf_open_file(path, "rb");
    mp_obj_t dest[2];
    mp_load_method(file, MP_QSTR_read, dest);
    mp_obj_t data = mp_call_method_n_kw(0, 0, dest);
    mp_stream_close(file);
    return data;
}

static const char *altra_fxbuf_skip_space(const char *p) {
    while (*p != '\0' && isspace((unsigned char)*p)) {
        ++p;
    }
    return p;
}

static bool altra_fxbuf_read_json_uint(const char *json, const char *key, size_t *value) {
    char key_pattern[16];
    size_t key_len = strlen(key);
    if (key_len + 3 > sizeof(key_pattern)) {
        return false;
    }
    key_pattern[0] = '"';
    memcpy(key_pattern + 1, key, key_len);
    key_pattern[key_len + 1] = '"';
    key_pattern[key_len + 2] = '\0';

    const char *p = strstr(json, key_pattern);
    if (p == NULL) {
        return false;
    }
    p = altra_fxbuf_skip_space(p + key_len + 2);
    if (*p++ != ':') {
        return false;
    }
    p = altra_fxbuf_skip_space(p);
    if (!isdigit((unsigned char)*p)) {
        return false;
    }

    errno = 0;
    char *end;
    unsigned long long parsed = strtoull(p, &end, 10);
    if (errno == ERANGE || end == p || parsed > SIZE_MAX) {
        return false;
    }
    *value = (size_t)parsed;
    return true;
}

static bool altra_fxbuf_expect_json_char(const char **cursor, char expected) {
    const char *p = altra_fxbuf_skip_space(*cursor);
    if (*p != expected) {
        return false;
    }
    *cursor = p + 1;
    return true;
}

static bool altra_fxbuf_read_json_int(const char **cursor, mp_int_t *value) {
    const char *p = altra_fxbuf_skip_space(*cursor);
    if (*p != '-' && !isdigit((unsigned char)*p)) {
        return false;
    }

    errno = 0;
    char *end;
    long long parsed = strtoll(p, &end, 10);
    if (errno == ERANGE || end == p) {
        return false;
    }
    mp_int_t converted = (mp_int_t)parsed;
    if ((long long)converted != parsed) {
        return false;
    }
    *value = converted;
    *cursor = end;
    return true;
}

static bool altra_fxbuf_read_json_collis_box(const char *json,
    mp_obj_t *collis_box) {
    const char *p = strstr(json, "\"collis_box\"");
    if (p == NULL) {
        *collis_box = MP_OBJ_NULL;
        return true;
    }

    p = altra_fxbuf_skip_space(p + strlen("\"collis_box\""));
    if (*p++ != ':') {
        return false;
    }
    if (!altra_fxbuf_expect_json_char(&p, '[')) {
        return false;
    }

    mp_obj_t points = mp_obj_new_list(0, NULL);
    p = altra_fxbuf_skip_space(p);
    while (*p != ']') {
        if (!altra_fxbuf_expect_json_char(&p, '[')) {
            return false;
        }
        mp_int_t x;
        mp_int_t y;
        if (!altra_fxbuf_read_json_int(&p, &x)
            || !altra_fxbuf_expect_json_char(&p, ',')
            || !altra_fxbuf_read_json_int(&p, &y)
            || !altra_fxbuf_expect_json_char(&p, ']')) {
            return false;
        }
        mp_obj_t point = mp_call_function_2(MP_OBJ_FROM_PTR(&mp_type_point),
            mp_obj_new_int(x), mp_obj_new_int(y));
        mp_obj_list_append(points, point);

        p = altra_fxbuf_skip_space(p);
        if (*p == ']') {
            break;
        }
        if (*p++ != ',') {
            return false;
        }
        p = altra_fxbuf_skip_space(p);
    }
    ++p;
    *collis_box = mp_call_function_1(MP_OBJ_FROM_PTR(&mp_type_poly), points);
    return true;
}

static uint16_t altra_fxbuf_read_le16(const uint8_t *data) {
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static uint32_t altra_fxbuf_read_le32(const uint8_t *data) {
    return (uint32_t)data[0]
        | ((uint32_t)data[1] << 8)
        | ((uint32_t)data[2] << 16)
        | ((uint32_t)data[3] << 24);
}

static void altra_fxbuf_swap_rgb565_endian(mp_obj_t buffer, size_t width,
    size_t height) {
    mp_buffer_info_t raw;
    mp_get_buffer_raise(buffer, &raw, MP_BUFFER_RW);
    size_t required = altra_fxbuf_buffer_size(width, height);
    if (required > raw.len) {
        mp_raise_ValueError(MP_ERROR_TEXT("RGB565 buffer is too small for its dimensions"));
    }

    uint8_t *data = static_cast<uint8_t *>(raw.buf);
    for (size_t i = 0; i < required; i += 2) {
        uint8_t byte = data[i];
        data[i] = data[i + 1];
        data[i + 1] = byte;
    }
}

static mp_obj_t altra_fxbuf_decode_bmp(const mp_buffer_info_t *raw, size_t *width_out,
    size_t *height_out, bool swap_endian) {
    const uint8_t *bmp = static_cast<const uint8_t *>(raw->buf);
    if (raw->len < 54 || bmp[0] != 'B' || bmp[1] != 'M') {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid or truncated BMP file"));
    }

    uint32_t file_size = altra_fxbuf_read_le32(bmp + 2);
    uint32_t pixel_offset = altra_fxbuf_read_le32(bmp + 10);
    uint32_t dib_size = altra_fxbuf_read_le32(bmp + 14);
    int32_t bmp_width = (int32_t)altra_fxbuf_read_le32(bmp + 18);
    int32_t bmp_height = (int32_t)altra_fxbuf_read_le32(bmp + 22);
    uint16_t planes = altra_fxbuf_read_le16(bmp + 26);
    uint16_t bits_per_pixel = altra_fxbuf_read_le16(bmp + 28);
    uint32_t compression = altra_fxbuf_read_le32(bmp + 30);
    uint64_t abs_height = bmp_height < 0 ? -(int64_t)bmp_height : bmp_height;
    if (dib_size < 40 || (uint64_t)14 + dib_size > raw->len
        || (file_size != 0 && file_size > raw->len)
        || pixel_offset < 14 + dib_size || pixel_offset > raw->len
        || bmp_width <= 0 || abs_height == 0 || bmp_width > UINT16_MAX
        || abs_height > UINT16_MAX) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid BMP header or dimensions"));
    }

    if (planes != 1 || bits_per_pixel != 16 || compression != 3) {
        mp_raise_ValueError(MP_ERROR_TEXT("BMP framebuffer data must use RGB565 bitfields"));
    }

    size_t masks_offset;
    if (dib_size >= 52) {
        masks_offset = 14 + 40;
    } else if (dib_size == 40) {
        masks_offset = 14 + dib_size;
    } else {
        mp_raise_ValueError(MP_ERROR_TEXT("unsupported BMP bitfield header"));
    }
    if (masks_offset > pixel_offset || pixel_offset - masks_offset < 12
        || altra_fxbuf_read_le32(bmp + masks_offset) != 0xf800
        || altra_fxbuf_read_le32(bmp + masks_offset + 4) != 0x07e0
        || altra_fxbuf_read_le32(bmp + masks_offset + 8) != 0x001f) {
        mp_raise_ValueError(MP_ERROR_TEXT("BMP color masks are not RGB565"));
    }

    size_t width = bmp_width;
    size_t height = (size_t)abs_height;
    uint64_t row_size = ((uint64_t)width * 2 + 3) & ~UINT64_C(3);
    uint64_t pixel_data_size = row_size * height;
    if (pixel_data_size > raw->len - pixel_offset) {
        mp_raise_ValueError(MP_ERROR_TEXT("truncated BMP pixel data"));
    }

    size_t buffer_size = altra_fxbuf_buffer_size(width, height);
    uint8_t *pixels = m_new0(uint8_t, buffer_size);
    mp_obj_t buffer = mp_obj_new_bytearray_by_ref(buffer_size, pixels);

    mp_buffer_info_t decoded;
    mp_get_buffer_raise(buffer, &decoded, MP_BUFFER_WRITE);
    pixels = static_cast<uint8_t *>(decoded.buf);
    for (size_t y = 0; y < height; ++y) {
        size_t source_y = bmp_height > 0 ? height - 1 - y : y;
        const uint8_t *source = bmp + pixel_offset + source_y * row_size;
        memcpy(pixels + y * width * 2, source, width * 2);
    }
    if (swap_endian) {
        altra_fxbuf_swap_rgb565_endian(buffer, width, height);
    }

    *width_out = width;
    *height_out = height;
    return buffer;
}

mp_obj_t altra_fxbuf_save_with_endian(mp_obj_t self_in, mp_obj_t filename_in,
    bool swap_endian) {
    size_t width;
    size_t height;
    if (!altra_fxbuf_get_info(self_in, &width, &height)) {
        mp_raise_TypeError(MP_ERROR_TEXT("save expects an fxbuf"));
    }

    const altra_fxbuf_obj_t *self = static_cast<const altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(self_in));
    mp_buffer_info_t raw;
    mp_get_buffer_raise(self->buffer, &raw, MP_BUFFER_READ);

    mp_obj_t data_path = altra_fxbuf_make_path(filename_in, ".data");
    mp_obj_t json_path = altra_fxbuf_make_path(filename_in, ".json");
    const void *data = raw.buf;
    mp_obj_t swapped_data = MP_OBJ_NULL;
    if (swap_endian) {
        swapped_data = mp_obj_new_bytearray(raw.len, raw.buf);
        altra_fxbuf_swap_rgb565_endian(swapped_data, width, height);
        mp_buffer_info_t swapped;
        mp_get_buffer_raise(swapped_data, &swapped, MP_BUFFER_READ);
        data = swapped.buf;
    }
    altra_fxbuf_write_file(data_path, data, raw.len);

    vstr_t metadata;
    vstr_init(&metadata, 64);
    vstr_printf(&metadata,
        "{\"width\":%u,\"height\":%u,\"trans_col\":%d,\"collis_box\":[",
        (unsigned)width, (unsigned)height, (int)self->trans_col);
    mp_obj_t points_obj = mp_load_attr(self->collis_box, MP_QSTR_points);
    size_t point_count;
    mp_obj_t *points;
    mp_obj_get_array(points_obj, &point_count, &points);
    for (size_t i = 0; i < point_count; ++i) {
        mp_obj_t point = points[i];
        mp_int_t x = mp_obj_get_int(mp_load_attr(point, MP_QSTR_x));
        mp_int_t y = mp_obj_get_int(mp_load_attr(point, MP_QSTR_y));
        vstr_printf(&metadata, "%s[" INT_FMT "," INT_FMT "]",
            i == 0 ? "" : ",", x, y);
    }
    vstr_printf(&metadata, "]}\n");
    altra_fxbuf_write_file(json_path, vstr_str(&metadata), vstr_len(&metadata));
    vstr_clear(&metadata);
    return mp_const_none;
}

mp_obj_t altra_fxbuf_save(mp_obj_t self_in, mp_obj_t filename_in) {
    return altra_fxbuf_save_with_endian(self_in, filename_in, false);
}

mp_obj_t altra_fxbuf_load_from_file_with_endian(mp_obj_t filename_in,
    bool swap_endian) {
    if (!mp_obj_is_str(filename_in)) {
        mp_raise_TypeError(MP_ERROR_TEXT("filename must be a string"));
    }

    GET_STR_DATA_LEN(filename_in, filename_data, filename_len);
    if (filename_len >= 4
        && memcmp(filename_data + filename_len - 4, ".bmp", 4) == 0) {
        mp_obj_t bmp_data = altra_fxbuf_read_file(filename_in);
        mp_buffer_info_t raw_bmp;
        mp_get_buffer_raise(bmp_data, &raw_bmp, MP_BUFFER_READ);

        size_t width;
        size_t height;
        mp_obj_t buffer = altra_fxbuf_decode_bmp(&raw_bmp, &width, &height,
            swap_endian);
        return altra_fxbuf_wrap(buffer, width, height);
    }

    mp_obj_t data_path = altra_fxbuf_make_path(filename_in, ".data");
    mp_obj_t json_path = altra_fxbuf_make_path(filename_in, ".json");
    mp_obj_t raw_data = altra_fxbuf_read_file(data_path);
    mp_obj_t json_data = altra_fxbuf_read_file(json_path);

    mp_buffer_info_t raw;
    mp_buffer_info_t metadata;
    mp_get_buffer_raise(raw_data, &raw, MP_BUFFER_READ);
    mp_get_buffer_raise(json_data, &metadata, MP_BUFFER_READ);
    char *json = m_new(char, metadata.len + 1);
    memcpy(json, metadata.buf, metadata.len);
    json[metadata.len] = '\0';

    size_t width;
    size_t height;
    bool valid = altra_fxbuf_read_json_uint(json, "width", &width)
        && altra_fxbuf_read_json_uint(json, "height", &height);
    size_t trans_col = 0;
    if (valid && strstr(json, "\"trans_col\"") != NULL) {
        valid = altra_fxbuf_read_json_uint(json, "trans_col", &trans_col)
            && trans_col <= 0xffffff;
    }
    mp_obj_t collis_box = MP_OBJ_NULL;
    if (valid) {
        valid = altra_fxbuf_read_json_collis_box(json, &collis_box);
    }
    m_del(char, json, metadata.len + 1);
    if (!valid) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid fxbuf metadata"));
    }

    size_t buffer_size = altra_fxbuf_buffer_size(width, height);
    if (raw.len != buffer_size) {
        mp_raise_ValueError(MP_ERROR_TEXT("RGB565 data size does not match metadata"));
    }
    mp_obj_t buffer = mp_obj_new_bytearray(raw.len, raw.buf);
    if (swap_endian) {
        altra_fxbuf_swap_rgb565_endian(buffer, width, height);
    }
    mp_obj_t fxbuf = altra_fxbuf_wrap(buffer, width, height);
    altra_fxbuf_set_trans_col(fxbuf, mp_obj_new_int_from_uint(trans_col));
    if (collis_box != MP_OBJ_NULL) {
        altra_fxbuf_set_collis_box(fxbuf, collis_box);
    }
    return fxbuf;
}

mp_obj_t altra_fxbuf_load_from_file(mp_obj_t filename_in) {
    return altra_fxbuf_load_from_file_with_endian(filename_in, false);
}

}
