#include "py/runtime.h"

#include "fxbuf.h"

static mp_obj_t altra_fxbuf_save_fun(size_t n_args, const mp_obj_t *args) {
    return altra_fxbuf_save_with_endian(args[0], args[1],
        n_args == 3 && mp_obj_is_true(args[2]));
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_save_obj, 2, 3,
    altra_fxbuf_save_fun);

static mp_obj_t altra_fxbuf_load_fun(size_t n_args, const mp_obj_t *args) {
    return altra_fxbuf_load_from_file_with_endian(args[0],
        n_args == 2 && mp_obj_is_true(args[1]));
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_load_obj, 1, 2,
    altra_fxbuf_load_fun);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_fxbuf_get_trans_col_obj,
    altra_fxbuf_get_trans_col);
static MP_DEFINE_CONST_FUN_OBJ_2(altra_fxbuf_set_trans_col_obj,
    altra_fxbuf_set_trans_col);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_fxbuf_get_collis_box_obj,
    altra_fxbuf_get_collis_box);
static MP_DEFINE_CONST_FUN_OBJ_2(altra_fxbuf_set_collis_box_obj,
    altra_fxbuf_set_collis_box);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_fxbuf_get_raw_obj, altra_fxbuf_get_raw);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_fxbuf_to_rgb565_obj,
    altra_fxbuf_to_rgb565);
static MP_DEFINE_CONST_FUN_OBJ_3(altra_fxbuf_to_color_obj,
    altra_fxbuf_to_color);

static mp_obj_t altra_fxbuf_fill_method(mp_obj_t self_in, mp_obj_t color_in) {
    altra_fxbuf_fill(self_in, mp_obj_get_int(color_in));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(altra_fxbuf_fill_obj, altra_fxbuf_fill_method);

static mp_obj_t altra_fxbuf_blit_method(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    altra_fxbuf_blit(args[0], args[1], mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_blit_obj, 4, 4,
    altra_fxbuf_blit_method);

static mp_obj_t altra_fxbuf_scroll_method(mp_obj_t self, mp_obj_t x, mp_obj_t y) {
    altra_fxbuf_scroll(self, mp_obj_get_int(x), mp_obj_get_int(y));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_3(altra_fxbuf_scroll_obj, altra_fxbuf_scroll_method);

static mp_obj_t altra_fxbuf_draw_line_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_draw_line(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_line_obj, 6, 6,
    altra_fxbuf_draw_line_method);

static mp_obj_t altra_fxbuf_vline_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_draw_fast_vline(args[0], mp_obj_get_int(args[1]),
        mp_obj_get_int(args[2]), mp_obj_get_int(args[3]), mp_obj_get_int(args[4]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_fast_vline_obj, 5, 5,
    altra_fxbuf_vline_method);

static mp_obj_t altra_fxbuf_hline_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_draw_fast_hline(args[0], mp_obj_get_int(args[1]),
        mp_obj_get_int(args[2]), mp_obj_get_int(args[3]), mp_obj_get_int(args[4]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_fast_hline_obj, 5, 5,
    altra_fxbuf_hline_method);

#define ALTRA_FXBUF_DEFINE_RECT(name, function) \
static mp_obj_t altra_fxbuf_##name##_method(size_t n_args, const mp_obj_t *args) { \
    function(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]), \
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5])); \
    return mp_const_none; \
} \
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_##name##_obj, 6, 6, altra_fxbuf_##name##_method);

ALTRA_FXBUF_DEFINE_RECT(draw_rect, altra_fxbuf_draw_rect)
ALTRA_FXBUF_DEFINE_RECT(fill_rect, altra_fxbuf_fill_rect)

static mp_obj_t altra_fxbuf_circle_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_draw_circle(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_circle_obj, 5, 5,
    altra_fxbuf_circle_method);

static mp_obj_t altra_fxbuf_fill_circle_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_fill_circle(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_fill_circle_obj, 5, 5,
    altra_fxbuf_fill_circle_method);

static mp_obj_t altra_fxbuf_quarter_circle_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_fill_quarter_circle(args[0], mp_obj_get_int(args[1]),
        mp_obj_get_int(args[2]), mp_obj_get_int(args[3]), mp_obj_get_int(args[4]),
        mp_obj_get_int(args[5]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_fill_quarter_circle_obj, 6, 6,
    altra_fxbuf_quarter_circle_method);

#define ALTRA_FXBUF_DEFINE_ELLIPSE(name, function) \
static mp_obj_t altra_fxbuf_##name##_method(size_t n_args, const mp_obj_t *args) { \
    function(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]), \
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5])); \
    return mp_const_none; \
} \
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_##name##_obj, 6, 6, altra_fxbuf_##name##_method);

ALTRA_FXBUF_DEFINE_ELLIPSE(draw_ellipse, altra_fxbuf_draw_ellipse)
ALTRA_FXBUF_DEFINE_ELLIPSE(fill_ellipse, altra_fxbuf_fill_ellipse)

static mp_obj_t altra_fxbuf_triangle_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_draw_triangle(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5]),
        mp_obj_get_int(args[6]), mp_obj_get_int(args[7]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_triangle_obj, 8, 8,
    altra_fxbuf_triangle_method);

static mp_obj_t altra_fxbuf_fill_triangle_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_fill_triangle(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5]),
        mp_obj_get_int(args[6]), mp_obj_get_int(args[7]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_fill_triangle_obj, 8, 8,
    altra_fxbuf_fill_triangle_method);

static mp_obj_t altra_fxbuf_round_rect_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_draw_round_rect(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5]),
        mp_obj_get_int(args[6]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_round_rect_obj, 7, 7,
    altra_fxbuf_round_rect_method);

static mp_obj_t altra_fxbuf_fill_round_rect_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_fill_round_rect(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5]),
        mp_obj_get_int(args[6]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_fill_round_rect_obj, 7, 7,
    altra_fxbuf_fill_round_rect_method);

static mp_obj_t altra_fxbuf_rotated_rect_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_draw_rotated_rect(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5]),
        mp_obj_get_int(args[6]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_rotated_rect_obj, 7, 7,
    altra_fxbuf_rotated_rect_method);

static mp_obj_t altra_fxbuf_fill_rotated_rect_method(size_t n_args, const mp_obj_t *args) {
    altra_fxbuf_fill_rotated_rect(args[0], mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5]),
        mp_obj_get_int(args[6]));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_fill_rotated_rect_obj, 7, 7,
    altra_fxbuf_fill_rotated_rect_method);

static mp_obj_t altra_fxbuf_fill_screen_method(mp_obj_t self, mp_obj_t color) {
    altra_fxbuf_fill(self, mp_obj_get_int(color));
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_2(altra_fxbuf_fill_screen_obj,
    altra_fxbuf_fill_screen_method);

static MP_DEFINE_CONST_FUN_OBJ_2(altra_fxbuf_load_font_obj, altra_fxbuf_load_font);
static mp_obj_t altra_fxbuf_set_text_size_method(size_t n_args, const mp_obj_t *args) {
    return altra_fxbuf_set_text_size(args[0], args[1],
        n_args == 3 ? args[2] : MP_OBJ_NULL);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_set_text_size_obj, 2, 3,
    altra_fxbuf_set_text_size_method);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_fxbuf_get_line_height_obj,
    altra_fxbuf_get_line_height);

static mp_obj_t altra_fxbuf_draw_char_method(size_t n_args, const mp_obj_t *args) {
    return mp_obj_new_int(altra_fxbuf_draw_char(args[0],
        mp_obj_get_int(args[1]), mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]), mp_obj_get_int(args[4]), mp_obj_get_int(args[5]),
        mp_obj_get_int(args[6]),
        n_args == 8 ? mp_obj_get_int(args[7]) : mp_obj_get_int(args[6])));
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_char_obj, 7, 8,
    altra_fxbuf_draw_char_method);

static mp_obj_t altra_fxbuf_draw_string_method(size_t n_args,
    const mp_obj_t *args) {
    return altra_fxbuf_draw_string(args[0], args[1], mp_obj_get_int(args[2]),
        mp_obj_get_int(args[3]),
        n_args >= 5 ? mp_obj_get_int(args[4]) : 0xffff,
        n_args == 6 ? mp_obj_get_int(args[5]) : 0);
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_fxbuf_draw_string_obj, 4, 6,
    altra_fxbuf_draw_string_method);

static const mp_rom_map_elem_t altra_fxbuf_locals_table[] = {
    { MP_ROM_QSTR(MP_QSTR_save), MP_ROM_PTR(&altra_fxbuf_save_obj) },
    { MP_ROM_QSTR(MP_QSTR_get_trans_col), MP_ROM_PTR(&altra_fxbuf_get_trans_col_obj) },
    { MP_ROM_QSTR(MP_QSTR_set_trans_col), MP_ROM_PTR(&altra_fxbuf_set_trans_col_obj) },
    { MP_ROM_QSTR(MP_QSTR_get_collis_box), MP_ROM_PTR(&altra_fxbuf_get_collis_box_obj) },
    { MP_ROM_QSTR(MP_QSTR_set_collis_box), MP_ROM_PTR(&altra_fxbuf_set_collis_box_obj) },
    { MP_ROM_QSTR(MP_QSTR_get_raw), MP_ROM_PTR(&altra_fxbuf_get_raw_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill), MP_ROM_PTR(&altra_fxbuf_fill_obj) },
    { MP_ROM_QSTR(MP_QSTR_blit), MP_ROM_PTR(&altra_fxbuf_blit_obj) },
    { MP_ROM_QSTR(MP_QSTR_scroll), MP_ROM_PTR(&altra_fxbuf_scroll_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_line), MP_ROM_PTR(&altra_fxbuf_draw_line_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_fast_vline), MP_ROM_PTR(&altra_fxbuf_draw_fast_vline_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_fast_hline), MP_ROM_PTR(&altra_fxbuf_draw_fast_hline_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_rect), MP_ROM_PTR(&altra_fxbuf_draw_rect_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill_rect), MP_ROM_PTR(&altra_fxbuf_fill_rect_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_circle), MP_ROM_PTR(&altra_fxbuf_draw_circle_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill_circle), MP_ROM_PTR(&altra_fxbuf_fill_circle_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill_quarter_circle), MP_ROM_PTR(&altra_fxbuf_fill_quarter_circle_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_ellipse), MP_ROM_PTR(&altra_fxbuf_draw_ellipse_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill_ellipse), MP_ROM_PTR(&altra_fxbuf_fill_ellipse_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_triangle), MP_ROM_PTR(&altra_fxbuf_draw_triangle_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill_triangle), MP_ROM_PTR(&altra_fxbuf_fill_triangle_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_round_rect), MP_ROM_PTR(&altra_fxbuf_draw_round_rect_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill_round_rect), MP_ROM_PTR(&altra_fxbuf_fill_round_rect_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_rotated_rect), MP_ROM_PTR(&altra_fxbuf_draw_rotated_rect_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill_rotated_rect), MP_ROM_PTR(&altra_fxbuf_fill_rotated_rect_obj) },
    { MP_ROM_QSTR(MP_QSTR_fill_screen), MP_ROM_PTR(&altra_fxbuf_fill_screen_obj) },
    { MP_ROM_QSTR(MP_QSTR_load_font), MP_ROM_PTR(&altra_fxbuf_load_font_obj) },
    { MP_ROM_QSTR(MP_QSTR_set_font), MP_ROM_PTR(&altra_fxbuf_load_font_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_char), MP_ROM_PTR(&altra_fxbuf_draw_char_obj) },
    { MP_ROM_QSTR(MP_QSTR_set_text_size), MP_ROM_PTR(&altra_fxbuf_set_text_size_obj) },
    { MP_ROM_QSTR(MP_QSTR_get_line_height), MP_ROM_PTR(&altra_fxbuf_get_line_height_obj) },
    { MP_ROM_QSTR(MP_QSTR_draw_string), MP_ROM_PTR(&altra_fxbuf_draw_string_obj) },
};
static MP_DEFINE_CONST_DICT(altra_fxbuf_locals, altra_fxbuf_locals_table);

MP_DEFINE_CONST_OBJ_TYPE(
    mp_type_fxbuf,
    MP_QSTR_fxbuf,
    MP_TYPE_FLAG_NONE,
    make_new, altra_fxbuf_make_new,
    attr, altra_fxbuf_attr,
    buffer, altra_fxbuf_get_buffer,
    locals_dict, &altra_fxbuf_locals
    );

static const mp_rom_map_elem_t altra_fxbuf_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_altra_dot_fxbuf) },
    { MP_ROM_QSTR(MP_QSTR_fxbuf), MP_ROM_PTR(&mp_type_fxbuf) },
    { MP_ROM_QSTR(MP_QSTR_fxbuff), MP_ROM_PTR(&mp_type_fxbuf) },
    { MP_ROM_QSTR(MP_QSTR_load), MP_ROM_PTR(&altra_fxbuf_load_obj) },
    { MP_ROM_QSTR(MP_QSTR_to_rgb565), MP_ROM_PTR(&altra_fxbuf_to_rgb565_obj) },
    { MP_ROM_QSTR(MP_QSTR_to_color), MP_ROM_PTR(&altra_fxbuf_to_color_obj) },
};
static MP_DEFINE_CONST_DICT(altra_fxbuf_globals, altra_fxbuf_globals_table);

const mp_obj_module_t altra_fxbuf_module = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&altra_fxbuf_globals,
};
