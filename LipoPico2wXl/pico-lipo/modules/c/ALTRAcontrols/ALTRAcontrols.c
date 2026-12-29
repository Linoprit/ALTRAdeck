#include "py/runtime.h"

#include "ALTRAcontrols.h"

static MP_DEFINE_CONST_FUN_OBJ_1(altra_joystick_cycle_obj,
    altra_joystick_cycle);
static MP_DEFINE_CONST_FUN_OBJ_1(altra_joystick_calibrate_obj,
    altra_joystick_calibrate);

static const mp_rom_map_elem_t altra_joystick_locals_table[] = {
    { MP_ROM_QSTR(MP_QSTR_cycle), MP_ROM_PTR(&altra_joystick_cycle_obj) },
    { MP_ROM_QSTR(MP_QSTR_calibrate),
        MP_ROM_PTR(&altra_joystick_calibrate_obj) },
};
static MP_DEFINE_CONST_DICT(altra_joystick_locals, altra_joystick_locals_table);

MP_DEFINE_CONST_OBJ_TYPE(
    mp_type_joystick,
    MP_QSTR_joystick,
    MP_TYPE_FLAG_NONE,
    make_new, altra_joystick_make_new,
    attr, altra_joystick_attr,
    locals_dict, &altra_joystick_locals
    );

static const mp_rom_map_elem_t altra_control_id_enum_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_CONTROL_ID_ENUM) },
    { MP_ROM_QSTR(MP_QSTR_CTRL_NONE), MP_ROM_INT(0) },
    { MP_ROM_QSTR(MP_QSTR_CTRL_JOY_1), MP_ROM_INT(1) },
    { MP_ROM_QSTR(MP_QSTR_CTRL_JOY_2), MP_ROM_INT(2) },
    { MP_ROM_QSTR(MP_QSTR_CTRL_KEYBOARD), MP_ROM_INT(3) },
};
static MP_DEFINE_CONST_DICT(altra_control_id_enum_globals,
    altra_control_id_enum_table);

static const mp_obj_module_t altra_control_id_enum_module = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&altra_control_id_enum_globals,
};

static const mp_rom_map_elem_t altra_controls_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_ALTRAcontrols) },
    { MP_ROM_QSTR(MP_QSTR_joystick), MP_ROM_PTR(&mp_type_joystick) },
    { MP_ROM_QSTR(MP_QSTR_CONTROL_ID_ENUM),
        MP_ROM_PTR(&altra_control_id_enum_module) },
    { MP_ROM_QSTR(MP_QSTR_CTRL_NONE), MP_ROM_INT(0) },
    { MP_ROM_QSTR(MP_QSTR_CTRL_JOY_1), MP_ROM_INT(1) },
    { MP_ROM_QSTR(MP_QSTR_CTRL_JOY_2), MP_ROM_INT(2) },
    { MP_ROM_QSTR(MP_QSTR_CTRL_KEYBOARD), MP_ROM_INT(3) },
};
static MP_DEFINE_CONST_DICT(altra_controls_globals, altra_controls_globals_table);

const mp_obj_module_t altra_controls_module = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&altra_controls_globals,
};

MP_REGISTER_MODULE(MP_QSTR_ALTRAcontrols, altra_controls_module);