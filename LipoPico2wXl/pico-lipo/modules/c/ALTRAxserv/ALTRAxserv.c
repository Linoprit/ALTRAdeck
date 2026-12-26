#include "py/runtime.h"

#include "ALTRAxserv.h"

static MP_DEFINE_CONST_FUN_OBJ_1(altra_xserv_get_renderbuf_obj,
    altra_xserv_get_renderbuf);
static MP_DEFINE_CONST_FUN_OBJ_2(altra_xserv_await_transfer_obj,
    altra_xserv_await_transfer);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_xserv_is_new_frame_obj,
    altra_xserv_is_new_frame);
static MP_DEFINE_CONST_FUN_OBJ_KW(altra_xserv_startx_obj, 1,
    altra_xserv_startx);

static MP_DEFINE_CONST_FUN_OBJ_2(altra_xserv_backlight_obj,
    altra_xserv_backlight);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_xserv_backlight_on_obj,
    altra_xserv_backlight_on);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_xserv_backlight_off_obj,
    altra_xserv_backlight_off);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_xserv_reset_obj, altra_xserv_reset);
static MP_DEFINE_CONST_FUN_OBJ_2(altra_xserv_set_rotation_obj,
    altra_xserv_set_rotation);
static MP_DEFINE_CONST_FUN_OBJ_2(altra_xserv_switch_mode_obj,
    altra_xserv_switch_mode);
static MP_DEFINE_CONST_FUN_OBJ_2(altra_xserv_write_data_obj,
    altra_xserv_write_data);
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(altra_xserv_write_command_obj,
    2, 32, altra_xserv_write_command);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_xserv_begin_transaction_obj,
    altra_xserv_begin_transaction);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_xserv_end_transaction_obj,
    altra_xserv_end_transaction);
static MP_DEFINE_CONST_FUN_OBJ_2(altra_xserv_dump_to_file_obj,
    altra_xserv_dump_to_file);

static const mp_rom_map_elem_t altra_xserv_locals_table[] = {
    { MP_ROM_QSTR(MP_QSTR_get_renderbuf),
        MP_ROM_PTR(&altra_xserv_get_renderbuf_obj) },
    { MP_ROM_QSTR(MP_QSTR_await_transfer),
        MP_ROM_PTR(&altra_xserv_await_transfer_obj) },
    { MP_ROM_QSTR(MP_QSTR_is_new_frame),
        MP_ROM_PTR(&altra_xserv_is_new_frame_obj) },
    { MP_ROM_QSTR(MP_QSTR_startx), MP_ROM_PTR(&altra_xserv_startx_obj) },
    { MP_ROM_QSTR(MP_QSTR_backlight), MP_ROM_PTR(&altra_xserv_backlight_obj) },
    { MP_ROM_QSTR(MP_QSTR_backlight_on),
        MP_ROM_PTR(&altra_xserv_backlight_on_obj) },
    { MP_ROM_QSTR(MP_QSTR_backlight_off),
        MP_ROM_PTR(&altra_xserv_backlight_off_obj) },
    { MP_ROM_QSTR(MP_QSTR_reset), MP_ROM_PTR(&altra_xserv_reset_obj) },
    { MP_ROM_QSTR(MP_QSTR_set_rotation),
        MP_ROM_PTR(&altra_xserv_set_rotation_obj) },
    { MP_ROM_QSTR(MP_QSTR_switch_mode),
        MP_ROM_PTR(&altra_xserv_switch_mode_obj) },
    { MP_ROM_QSTR(MP_QSTR_write_data), MP_ROM_PTR(&altra_xserv_write_data_obj) },
    { MP_ROM_QSTR(MP_QSTR_write_command),
        MP_ROM_PTR(&altra_xserv_write_command_obj) },
    { MP_ROM_QSTR(MP_QSTR_write_cmd), MP_ROM_PTR(&altra_xserv_write_command_obj) },
    { MP_ROM_QSTR(MP_QSTR_begin_transaction),
        MP_ROM_PTR(&altra_xserv_begin_transaction_obj) },
    { MP_ROM_QSTR(MP_QSTR_end_transaction),
        MP_ROM_PTR(&altra_xserv_end_transaction_obj) },
    { MP_ROM_QSTR(MP_QSTR_dump_to_file),
        MP_ROM_PTR(&altra_xserv_dump_to_file_obj) },
    { MP_ROM_QSTR(MP_QSTR_XMODE_NONE), MP_ROM_INT(0) },
    { MP_ROM_QSTR(MP_QSTR_XMODE_TEXT), MP_ROM_INT(1) },
    { MP_ROM_QSTR(MP_QSTR_XMODE_GFXT), MP_ROM_INT(2) },
    { MP_ROM_QSTR(MP_QSTR_XMODE_GFXP), MP_ROM_INT(3) },
};
static MP_DEFINE_CONST_DICT(altra_xserv_locals, altra_xserv_locals_table);

MP_DEFINE_CONST_OBJ_TYPE(
    mp_type_xserv,
    MP_QSTR_xserv,
    MP_TYPE_FLAG_NONE,
    make_new, altra_xserv_make_new,
    attr, altra_xserv_attr,
    locals_dict, &altra_xserv_locals
    );