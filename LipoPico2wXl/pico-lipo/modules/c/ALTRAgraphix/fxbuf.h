#ifndef ALTRAGRAPHIX_FXBUF_H
#define ALTRAGRAPHIX_FXBUF_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "py/obj.h"

#if defined(__cplusplus)
extern "C" {
#endif

extern const mp_obj_type_t mp_type_fxbuf;

typedef struct altra_gfxglyph {
    uint16_t bitmap_offset;
    uint8_t width;
    uint8_t height;
    uint8_t x_advance;
    int8_t x_offset;
    int8_t y_offset;
} altra_gfxglyph_t;

typedef struct altra_gfxfont {
    const uint8_t *bitmap;
    const altra_gfxglyph_t *glyph;
    uint16_t first;
    uint16_t last;
    uint8_t y_advance;
} altra_gfxfont_t;

typedef struct _altra_fxbuf_obj_t {
    mp_obj_base_t base;
    mp_obj_t buffer;
    size_t width;
    size_t height;
    int32_t trans_col;
    mp_obj_t collis_box;
    mp_obj_t font_name;
    const altra_gfxfont_t *font;
    mp_obj_t font_bitmap;
    mp_obj_t font_glyph_data;
    uint16_t font_first;
    uint16_t font_last;
    uint8_t font_y_advance;
    mp_uint_t text_size_x;
    mp_uint_t text_size_y;
} altra_fxbuf_obj_t;

mp_obj_t altra_fxbuf_make_new(const mp_obj_type_t *type, size_t n_args,
    size_t n_kw, const mp_obj_t *args);
void altra_fxbuf_attr(mp_obj_t self_in, qstr attr, mp_obj_t *dest);
mp_int_t altra_fxbuf_get_buffer(mp_obj_t self_in, mp_buffer_info_t *bufinfo,
    mp_uint_t flags);
mp_obj_t altra_fxbuf_get_raw(mp_obj_t self_in);
mp_obj_t altra_fxbuf_save(mp_obj_t self_in, mp_obj_t filename_in);
mp_obj_t altra_fxbuf_save_with_endian(mp_obj_t self_in, mp_obj_t filename_in,
    bool swap_endian);
mp_obj_t altra_fxbuf_load_from_file(mp_obj_t filename_in);
mp_obj_t altra_fxbuf_load_from_file_with_endian(mp_obj_t filename_in,
    bool swap_endian);
mp_obj_t altra_fxbuf_get_trans_col(mp_obj_t self_in);
mp_obj_t altra_fxbuf_set_trans_col(mp_obj_t self_in, mp_obj_t value_in);
mp_obj_t altra_fxbuf_get_collis_box(mp_obj_t self_in);
mp_obj_t altra_fxbuf_set_collis_box(mp_obj_t self_in, mp_obj_t value_in);
mp_obj_t altra_fxbuf_to_rgb565(mp_obj_t color_in);
mp_obj_t altra_fxbuf_to_color(mp_obj_t red_in, mp_obj_t green_in, mp_obj_t blue_in);
void altra_fxbuf_fill(mp_obj_t self_in, mp_int_t color);
void altra_fxbuf_blit(mp_obj_t self_in, mp_obj_t source_in, mp_int_t x, mp_int_t y);
void altra_fxbuf_scroll(mp_obj_t self_in, mp_int_t x, mp_int_t y);
void altra_fxbuf_draw_line(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t x1, mp_int_t y1, mp_int_t color);
void altra_fxbuf_draw_fast_vline(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t h, mp_int_t color);
void altra_fxbuf_draw_fast_hline(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t color);
void altra_fxbuf_draw_rect(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t h, mp_int_t color);
void altra_fxbuf_fill_rect(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t h, mp_int_t color);
void altra_fxbuf_draw_circle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t r, mp_int_t color);
void altra_fxbuf_fill_circle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t r, mp_int_t color);
void altra_fxbuf_fill_quarter_circle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t r, mp_uint_t corners, mp_int_t color);
void altra_fxbuf_draw_ellipse(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t rw, mp_int_t rh, mp_int_t color);
void altra_fxbuf_fill_ellipse(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t rw, mp_int_t rh, mp_int_t color);
void altra_fxbuf_draw_triangle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t x1, mp_int_t y1, mp_int_t x2, mp_int_t y2, mp_int_t color);
void altra_fxbuf_fill_triangle(mp_obj_t self_in, mp_int_t x0, mp_int_t y0,
    mp_int_t x1, mp_int_t y1, mp_int_t x2, mp_int_t y2, mp_int_t color);
void altra_fxbuf_draw_round_rect(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t h, mp_int_t radius, mp_int_t color);
void altra_fxbuf_fill_round_rect(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_int_t w, mp_int_t h, mp_int_t radius, mp_int_t color);
void altra_fxbuf_draw_rotated_rect(mp_obj_t self_in, mp_int_t cx, mp_int_t cy,
    mp_int_t w, mp_int_t h, mp_int_t angle, mp_int_t color);
void altra_fxbuf_fill_rotated_rect(mp_obj_t self_in, mp_int_t cx, mp_int_t cy,
    mp_int_t w, mp_int_t h, mp_int_t angle, mp_int_t color);
mp_obj_t altra_fxbuf_load_font(mp_obj_t self_in, mp_obj_t name_in);
mp_obj_t altra_fxbuf_set_text_size(mp_obj_t self_in, mp_obj_t sx_in,
    mp_obj_t sy_in);
mp_obj_t altra_fxbuf_get_line_height(mp_obj_t self_in);
mp_int_t altra_fxbuf_draw_char(mp_obj_t self_in, mp_int_t x, mp_int_t y,
    mp_uint_t c, mp_int_t color, mp_int_t bg, mp_uint_t size_x,
    mp_uint_t size_y);
mp_obj_t altra_fxbuf_draw_string(mp_obj_t self_in, mp_obj_t string_in,
    mp_int_t x, mp_int_t y, mp_int_t color, mp_int_t bg);
bool altra_fxbuf_get_info(mp_obj_t obj, size_t *width, size_t *height);

#if defined(__cplusplus)
}
#endif

#endif
