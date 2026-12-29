extern "C" {
#include "extmod/vfs.h"
#include "py/mphal.h"
#include "py/mperrno.h"
#include "py/runtime.h"
#include "py/stream.h"

#include "ALTRAcontrols.h"
}

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

constexpr mp_uint_t BUTTON_DEBOUNCE_MS = 5;
constexpr mp_int_t ADC_MAX_VALUE = 65535;

struct joystick_obj_t {
    mp_obj_base_t base;
    mp_obj_t adc_x;
    mp_obj_t adc_y;
    mp_obj_t button_1_pin;
    mp_obj_t button_2_pin;
    mp_int_t axis_x_min;
    mp_int_t axis_x_max;
    mp_int_t axis_x_center;
    mp_int_t axis_y_min;
    mp_int_t axis_y_max;
    mp_int_t axis_y_center;
    mp_int_t axis_deadzone;
    mp_int_t x_val;
    mp_int_t y_val;
    bool axis_x_flip;
    bool axis_y_flip;
    bool axis_swap;
    bool button_1;
    bool button_2;
    bool button_1_raw;
    bool button_2_raw;
    mp_uint_t button_1_changed;
    mp_uint_t button_2_changed;
    mp_int_t control_id;
    bool config_exists;
};

static joystick_obj_t *joystick_from_obj(mp_obj_t self_in) {
    return static_cast<joystick_obj_t *>(MP_OBJ_TO_PTR(self_in));
}

static mp_obj_t joystick_call_method(mp_obj_t obj, qstr method) {
    mp_obj_t method_args[2];
    mp_load_method(obj, method, method_args);
    return mp_call_method_n_kw(0, 0, method_args);
}

static mp_int_t joystick_pin_read(mp_obj_t pin) {
    return mp_obj_get_int(joystick_call_method(pin, MP_QSTR_value));
}

static mp_obj_t joystick_new_pin(mp_obj_t pin_type, mp_int_t pin_number) {
    mp_obj_t args[] = {
        mp_obj_new_int(pin_number),
        mp_load_attr(pin_type, MP_QSTR_IN),
        mp_load_attr(pin_type, MP_QSTR_PULL_UP),
    };
    return mp_call_function_n_kw(pin_type, MP_ARRAY_SIZE(args), 0, args);
}

static mp_obj_t joystick_open_file(const char *path, const char *mode) {
    mp_obj_t args[] = {
        mp_obj_new_str_from_cstr(path),
        mp_obj_new_str_from_cstr(mode),
    };
    return mp_call_function_n_kw(MP_OBJ_FROM_PTR(&mp_vfs_open_obj),
        MP_ARRAY_SIZE(args), 0, args);
}

static mp_obj_t joystick_config_value(mp_obj_t config, const char *name) {
    mp_obj_dict_t *dict = static_cast<mp_obj_dict_t *>(MP_OBJ_TO_PTR(config));
    mp_map_elem_t *elem = mp_map_lookup(&dict->map,
        MP_OBJ_NEW_QSTR(qstr_from_str(name)), MP_MAP_LOOKUP);
    return elem == nullptr ? MP_OBJ_NULL : elem->value;
}

static mp_obj_t joystick_config_read(const char *path) {
    mp_obj_t file = joystick_open_file(path, "rb");
    mp_obj_t read_args[2];
    mp_load_method(file, MP_QSTR_read, read_args);
    mp_obj_t raw_data = mp_call_method_n_kw(0, 0, read_args);
    mp_stream_close(file);

    mp_buffer_info_t buffer;
    mp_get_buffer_raise(raw_data, &buffer, MP_BUFFER_READ);
    mp_obj_t json_module = mp_import_name(qstr_from_str("json"), MP_OBJ_NULL,
        MP_OBJ_NEW_SMALL_INT(0));
    mp_obj_t loads = mp_load_attr(json_module, qstr_from_str("loads"));
    mp_obj_t json_text = mp_obj_new_str(static_cast<const char *>(buffer.buf),
        buffer.len);
    mp_obj_t config = mp_call_function_1(loads, json_text);
    if (!mp_obj_is_type(config, &mp_type_dict)) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick config must be a JSON object"));
    }
    return config;
}

static mp_int_t joystick_config_int(mp_obj_t config, const char *key,
    mp_int_t fallback, mp_int_t minimum, mp_int_t maximum) {
    mp_obj_t value = joystick_config_value(config, key);
    if (value == MP_OBJ_NULL) {
        return fallback;
    }
    mp_int_t result = mp_obj_get_int(value);
    if (result < minimum || result > maximum) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick config integer is out of range"));
    }
    return result;
}

static bool joystick_config_bool(mp_obj_t config, const char *key,
    bool fallback) {
    mp_obj_t value = joystick_config_value(config, key);
    if (value == MP_OBJ_NULL) {
        return fallback;
    }
    if (value != mp_const_true && value != mp_const_false) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick config flags must be booleans"));
    }
    return value == mp_const_true;
}

static void joystick_load_config(joystick_obj_t *self) {
    self->config_exists = false;
    self->axis_x_min = 0;
    self->axis_x_max = ADC_MAX_VALUE;
    self->axis_x_center = ADC_MAX_VALUE / 2;
    self->axis_y_min = 0;
    self->axis_y_max = ADC_MAX_VALUE;
    self->axis_y_center = ADC_MAX_VALUE / 2;
    self->axis_x_flip = false;
    self->axis_y_flip = false;
    self->axis_swap = false;
    self->axis_deadzone = 1000;

    char path[40];
    int path_len = snprintf(path, sizeof(path),
        "ALTRAassets/config/joystick_%d.json", (int)self->control_id);
    if (path_len < 0 || static_cast<size_t>(path_len) >= sizeof(path)) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick config path is too long"));
    }
    if (mp_vfs_import_stat(path) != MP_IMPORT_STAT_FILE) {
        return;
    }
    self->config_exists = true;

    mp_obj_t config = joystick_config_read(path);
    self->axis_x_min = joystick_config_int(config, "axis_x_min", 0, 0,
        ADC_MAX_VALUE);
    self->axis_x_max = joystick_config_int(config, "axis_x_max", ADC_MAX_VALUE,
        0, ADC_MAX_VALUE);
    self->axis_y_min = joystick_config_int(config, "axis_y_min", 0, 0,
        ADC_MAX_VALUE);
    self->axis_y_max = joystick_config_int(config, "axis_y_max", ADC_MAX_VALUE,
        0, ADC_MAX_VALUE);
    self->axis_x_flip = joystick_config_bool(config, "axis_x_flip", false);
    self->axis_y_flip = joystick_config_bool(config, "axis_y_flip", false);
    self->axis_swap = joystick_config_bool(config, "axis_swap", false);
    mp_obj_t deadzone = joystick_config_value(config, "axis_deadzone");
    if (deadzone == MP_OBJ_NULL) {
        deadzone = joystick_config_value(config, "dead_zone");
    }
    self->axis_deadzone = deadzone == MP_OBJ_NULL ? 1000 : mp_obj_get_int(deadzone);
    if (self->axis_deadzone < 0 || self->axis_deadzone > ADC_MAX_VALUE) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick dead zone is out of range"));
    }
    if (self->axis_x_min >= self->axis_x_max
        || self->axis_y_min >= self->axis_y_max) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick axis minimum must be less than maximum"));
    }
    self->axis_x_center = joystick_config_int(config, "axis_x_center",
        (self->axis_x_min + self->axis_x_max) / 2, 0, ADC_MAX_VALUE);
    self->axis_y_center = joystick_config_int(config, "axis_y_center",
        (self->axis_y_min + self->axis_y_max) / 2, 0, ADC_MAX_VALUE);
    if (self->axis_x_center < self->axis_x_min
        || self->axis_x_center > self->axis_x_max
        || self->axis_y_center < self->axis_y_min
        || self->axis_y_center > self->axis_y_max) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick center must be within axis limits"));
    }
}

static mp_int_t joystick_validate_axis_limit(mp_obj_t value) {
    mp_int_t limit = mp_obj_get_int(value);
    if (limit < 0 || limit > ADC_MAX_VALUE) {
        mp_raise_ValueError(MP_ERROR_TEXT("axis limits must be in range 0..65535"));
    }
    return limit;
}

static mp_int_t joystick_normalize(mp_int_t value, mp_int_t minimum,
    mp_int_t maximum, mp_int_t center, mp_int_t deadzone, bool flip) {
    if (value < minimum) {
        value = minimum;
    } else if (value > maximum) {
        value = maximum;
    }

    if (value >= center - deadzone && value <= center + deadzone) {
        return 0;
    }

    double normalized;
    if (value < center) {
        normalized = (value - center) * 255.0 / (center - minimum);
    } else {
        normalized = (value - center) * 255.0 / (maximum - center);
    }
    mp_int_t result = static_cast<mp_int_t>(lround(normalized));
    if (flip) {
        result = -result;
    }
    return result;
}

static void joystick_update_button(mp_obj_t pin, bool *raw_state,
    bool *state, mp_uint_t *changed_at, mp_uint_t now) {
    bool raw = joystick_pin_read(pin) == 0;
    if (raw != *raw_state) {
        *raw_state = raw;
        *changed_at = now;
    } else if (now - *changed_at >= BUTTON_DEBOUNCE_MS) {
        *state = raw;
    }
}

} // namespace

mp_obj_t altra_joystick_make_new(const mp_obj_type_t *type, size_t n_args,
    size_t n_kw, const mp_obj_t *args) {
    enum {
        ARG_control_id,
        ARG_analog_channel_x,
        ARG_analog_channel_y,
        ARG_button_1_pin,
        ARG_button_2_pin,
    };
    static const mp_arg_t allowed_args[] = {
        {MP_QSTR_control_id, MP_ARG_REQUIRED | MP_ARG_INT, {.u_int = 0}},
        {MP_QSTR_analog_channel_x, MP_ARG_REQUIRED | MP_ARG_INT, {.u_int = 0}},
        {MP_QSTR_analog_channel_y, MP_ARG_REQUIRED | MP_ARG_INT, {.u_int = 0}},
        {MP_QSTR_button_1_pin, MP_ARG_REQUIRED | MP_ARG_INT, {.u_int = 0}},
        {MP_QSTR_button_2_pin, MP_ARG_REQUIRED | MP_ARG_INT, {.u_int = 0}},
    };
    mp_arg_val_t values[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all_kw_array(n_args, n_kw, args, MP_ARRAY_SIZE(allowed_args),
        allowed_args, values);

    mp_int_t control_id = values[ARG_control_id].u_int;
    if (control_id != 1 && control_id != 2) {
        mp_raise_ValueError(MP_ERROR_TEXT("control_id must be CTRL_JOY_1 or CTRL_JOY_2"));
    }
    if (values[ARG_analog_channel_x].u_int < 0
        || values[ARG_analog_channel_y].u_int < 0
        || values[ARG_button_1_pin].u_int < 0
        || values[ARG_button_2_pin].u_int < 0) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick channels and pins must be non-negative"));
    }

    joystick_obj_t *self = mp_obj_malloc(joystick_obj_t, type);
    self->control_id = control_id;
    self->x_val = 0;
    self->y_val = 0;
    self->button_1 = false;
    self->button_2 = false;
    self->button_1_raw = false;
    self->button_2_raw = false;
    self->button_1_changed = mp_hal_ticks_ms();
    self->button_2_changed = self->button_1_changed;
    joystick_load_config(self);

    mp_obj_t machine = mp_import_name(MP_QSTR_machine, MP_OBJ_NULL,
        MP_OBJ_NEW_SMALL_INT(0));
    mp_obj_t adc_type = mp_load_attr(machine, MP_QSTR_ADC);
    mp_obj_t pin_type = mp_load_attr(machine, MP_QSTR_Pin);
    mp_obj_t adc_x_args[] = {mp_obj_new_int(values[ARG_analog_channel_x].u_int)};
    mp_obj_t adc_y_args[] = {mp_obj_new_int(values[ARG_analog_channel_y].u_int)};
    self->adc_x = mp_call_function_n_kw(adc_type, MP_ARRAY_SIZE(adc_x_args),
        0, adc_x_args);
    self->adc_y = mp_call_function_n_kw(adc_type, MP_ARRAY_SIZE(adc_y_args),
        0, adc_y_args);
    self->button_1_pin = joystick_new_pin(pin_type,
        values[ARG_button_1_pin].u_int);
    self->button_2_pin = joystick_new_pin(pin_type,
        values[ARG_button_2_pin].u_int);

    self->button_1_raw = joystick_pin_read(self->button_1_pin) == 0;
    self->button_2_raw = joystick_pin_read(self->button_2_pin) == 0;
    self->button_1 = self->button_1_raw;
    self->button_2 = self->button_2_raw;
    self->button_1_changed = mp_hal_ticks_ms();
    self->button_2_changed = self->button_1_changed;
    return MP_OBJ_FROM_PTR(self);
}

mp_obj_t altra_joystick_cycle(mp_obj_t self_in) {
    joystick_obj_t *self = joystick_from_obj(self_in);
    mp_int_t raw_x = mp_obj_get_int(
        joystick_call_method(self->adc_x, MP_QSTR_read_u16));
    mp_int_t raw_y = mp_obj_get_int(
        joystick_call_method(self->adc_y, MP_QSTR_read_u16));
    mp_int_t x = joystick_normalize(raw_x, self->axis_x_min, self->axis_x_max,
        self->axis_x_center, self->axis_deadzone, self->axis_x_flip);
    mp_int_t y = joystick_normalize(raw_y, self->axis_y_min, self->axis_y_max,
        self->axis_y_center, self->axis_deadzone, self->axis_y_flip);
    if (self->axis_swap) {
        self->x_val = y;
        self->y_val = x;
    } else {
        self->x_val = x;
        self->y_val = y;
    }
    mp_uint_t now = mp_hal_ticks_ms();
    joystick_update_button(self->button_1_pin, &self->button_1_raw,
        &self->button_1, &self->button_1_changed, now);
    joystick_update_button(self->button_2_pin, &self->button_2_raw,
        &self->button_2, &self->button_2_changed, now);
    return mp_const_none;
}

static void joystick_save_config(joystick_obj_t *self) {
#if MICROPY_VFS_WRITABLE
    const char *asset_dir = "ALTRAassets";
    const char *config_dir = "ALTRAassets/config";
    if (mp_vfs_import_stat(asset_dir) == MP_IMPORT_STAT_NO_EXIST) {
        mp_vfs_mkdir(mp_obj_new_str_from_cstr(asset_dir));
    }
    if (mp_vfs_import_stat(config_dir) == MP_IMPORT_STAT_NO_EXIST) {
        mp_vfs_mkdir(mp_obj_new_str_from_cstr(config_dir));
    }
#endif
    char path[40];
    int path_len = snprintf(path, sizeof(path),
        "ALTRAassets/config/joystick_%d.json", (int)self->control_id);
    if (path_len < 0 || static_cast<size_t>(path_len) >= sizeof(path)) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick config path is too long"));
    }

    char json[256];
    int json_len = snprintf(json, sizeof(json),
        "{\"axis_x_max\":%ld,\"axis_x_min\":%ld,"
        "\"axis_x_center\":%ld,"
        "\"axis_y_max\":%ld,\"axis_y_min\":%ld,"
        "\"axis_y_center\":%ld,"
        "\"axis_x_flip\":%s,\"axis_y_flip\":%s,"
        "\"axis_swap\":%s,\"axis_deadzone\":%ld}\n",
        (long)self->axis_x_max, (long)self->axis_x_min,
        (long)self->axis_x_center, (long)self->axis_y_max,
        (long)self->axis_y_min, (long)self->axis_y_center,
        self->axis_x_flip ? "true" : "false",
        self->axis_y_flip ? "true" : "false",
        self->axis_swap ? "true" : "false", (long)self->axis_deadzone);
    if (json_len < 0 || static_cast<size_t>(json_len) >= sizeof(json)) {
        mp_raise_ValueError(MP_ERROR_TEXT("joystick config is too large"));
    }

    mp_obj_t file = joystick_open_file(path, "wb");
    int errcode;
    mp_uint_t written = mp_stream_rw(file, json, json_len, &errcode,
        MP_STREAM_RW_WRITE);
    mp_stream_close(file);
    if (errcode != 0) {
        mp_raise_OSError(errcode);
    }
    if (written != static_cast<mp_uint_t>(json_len)) {
        mp_raise_OSError(MP_EIO);
    }
    self->config_exists = true;
}

static mp_int_t joystick_read_deadzone() {
    char digits[6];
    size_t length = 0;
    mp_printf(&mp_plat_print,
        "\nEnter dead zone (0..65535), then press Enter: ");
    for (;;) {
        if ((mp_hal_stdio_poll(MP_STREAM_POLL_RD) & MP_STREAM_POLL_RD) == 0) {
            mp_hal_delay_ms(5);
            continue;
        }
        int ch = mp_hal_stdin_rx_chr();
        if (ch == '\r' || ch == '\n') {
            if (length == 0) {
                continue;
            }
            break;
        }
        if (ch == '\b' || ch == 127) {
            if (length > 0) {
                --length;
                mp_printf(&mp_plat_print, "\b \b");
            }
            continue;
        }
        if (ch < '0' || ch > '9' || length == sizeof(digits) - 1) {
            continue;
        }
        digits[length++] = static_cast<char>(ch);
        mp_printf(&mp_plat_print, "%c", ch);
    }
    if (length == 0) {
        mp_raise_ValueError(MP_ERROR_TEXT("dead zone must be a number"));
    }
    digits[length] = '\0';
    char *end;
    long value = strtol(digits, &end, 10);
    if (*end != '\0' || value < 0 || value > ADC_MAX_VALUE) {
        mp_raise_ValueError(MP_ERROR_TEXT("dead zone must be in range 0..65535"));
    }
    mp_printf(&mp_plat_print, "\nDead zone set to %u.\n", (unsigned)value);
    return static_cast<mp_int_t>(value);
}

mp_obj_t altra_joystick_calibrate(mp_obj_t self_in) {
    joystick_obj_t *self = joystick_from_obj(self_in);
    mp_int_t x_min = self->config_exists ? self->axis_x_min : ADC_MAX_VALUE;
    mp_int_t x_max = self->config_exists ? self->axis_x_max : 0;
    mp_int_t y_min = self->config_exists ? self->axis_y_min : ADC_MAX_VALUE;
    mp_int_t y_max = self->config_exists ? self->axis_y_max : 0;
    mp_int_t deadzone = self->axis_deadzone;
    mp_uint_t last_report = mp_hal_ticks_ms();

    mp_printf(&mp_plat_print,
        "Move joystick to its limits and center it between moves.\n"
        "s: save, x: exit, 1: swap axes, 2: flip x, 3: flip y, "
        "4: reset measured ranges, c: capture center, d: set dead zone\n");
    for (;;) {
        mp_int_t raw_x = mp_obj_get_int(
            joystick_call_method(self->adc_x, MP_QSTR_read_u16));
        mp_int_t raw_y = mp_obj_get_int(
            joystick_call_method(self->adc_y, MP_QSTR_read_u16));
        if (raw_x < x_min) {
            x_min = raw_x;
        }
        if (raw_x > x_max) {
            x_max = raw_x;
        }
        if (raw_y < y_min) {
            y_min = raw_y;
        }
        if (raw_y > y_max) {
            y_max = raw_y;
        }

        mp_uint_t now = mp_hal_ticks_ms();
        if (now - last_report >= 250) {
            mp_int_t map_x_min = x_min < x_max ? x_min : self->axis_x_min;
            mp_int_t map_x_max = x_min < x_max ? x_max : self->axis_x_max;
            mp_int_t map_y_min = y_min < y_max ? y_min : self->axis_y_min;
            mp_int_t map_y_max = y_min < y_max ? y_max : self->axis_y_max;
            mp_int_t out_x = joystick_normalize(raw_x, map_x_min, map_x_max,
                self->axis_x_center, deadzone, self->axis_x_flip);
            mp_int_t out_y = joystick_normalize(raw_y, map_y_min, map_y_max,
                self->axis_y_center, deadzone, self->axis_y_flip);
            if (self->axis_swap) {
                mp_int_t tmp = out_x;
                out_x = out_y;
                out_y = tmp;
            }
            mp_printf(&mp_plat_print,
                "\rrawx:[%u..%u] rawy:[%u..%u] -> x:%d y:%d "
                "swap:%d flip:%d%d dz:%u",
                (unsigned)x_min, (unsigned)x_max, (unsigned)y_min,
                (unsigned)y_max, (int)out_x, (int)out_y,
                (int)self->axis_swap, (int)self->axis_x_flip,
                (int)self->axis_y_flip, (unsigned)deadzone);
            last_report = now;
        }
        if ((mp_hal_stdio_poll(MP_STREAM_POLL_RD) & MP_STREAM_POLL_RD) != 0) {
            int key = mp_hal_stdin_rx_chr();
            if (key == 'x') {
                mp_printf(&mp_plat_print, "\nCalibration cancelled.\n");
                return mp_const_none;
            }
            if (key == '1') {
                self->axis_swap = !self->axis_swap;
            } else if (key == '2') {
                self->axis_x_flip = !self->axis_x_flip;
            } else if (key == '3') {
                self->axis_y_flip = !self->axis_y_flip;
            } else if (key == '4') {
                x_min = ADC_MAX_VALUE;
                x_max = 0;
                y_min = ADC_MAX_VALUE;
                y_max = 0;
                mp_printf(&mp_plat_print, "\nMeasured axis ranges reset.\n");
                last_report = 0;
            } else if (key == 'c') {
                self->axis_x_center = raw_x;
                self->axis_y_center = raw_y;
                mp_printf(&mp_plat_print,
                    "\nCenter captured: x:%u y:%u\n",
                    (unsigned)self->axis_x_center,
                    (unsigned)self->axis_y_center);
            } else if (key == 'd') {
                deadzone = joystick_read_deadzone();
            } else if (key == 's') {
                if (x_min >= x_max || y_min >= y_max) {
                    mp_raise_ValueError(MP_ERROR_TEXT("move the joystick through both axis ranges before saving"));
                }
                if (self->axis_x_center < x_min || self->axis_x_center > x_max
                    || self->axis_y_center < y_min || self->axis_y_center > y_max) {
                    mp_raise_ValueError(MP_ERROR_TEXT("captured centers must be within the measured ranges"));
                }
                self->axis_x_min = x_min;
                self->axis_x_max = x_max;
                self->axis_y_min = y_min;
                self->axis_y_max = y_max;
                self->axis_deadzone = deadzone;
                joystick_save_config(self);
                mp_printf(&mp_plat_print, "\nCalibration saved.\n");
                return mp_const_none;
            }
        }
        mp_hal_delay_ms(5);
    }
}

void altra_joystick_attr(mp_obj_t self_in, qstr attr, mp_obj_t *dest) {
    joystick_obj_t *self = joystick_from_obj(self_in);
    if (dest[0] == MP_OBJ_NULL) {
        if (attr == MP_QSTR_axis_x_max) {
            dest[0] = mp_obj_new_int(self->axis_x_max);
        } else if (attr == MP_QSTR_axis_x_min) {
            dest[0] = mp_obj_new_int(self->axis_x_min);
        } else if (attr == MP_QSTR_axis_x_center) {
            dest[0] = mp_obj_new_int(self->axis_x_center);
        } else if (attr == MP_QSTR_axis_y_max) {
            dest[0] = mp_obj_new_int(self->axis_y_max);
        } else if (attr == MP_QSTR_axis_y_min) {
            dest[0] = mp_obj_new_int(self->axis_y_min);
        } else if (attr == MP_QSTR_axis_y_center) {
            dest[0] = mp_obj_new_int(self->axis_y_center);
        } else if (attr == MP_QSTR_axis_x_flip) {
            dest[0] = mp_obj_new_bool(self->axis_x_flip);
        } else if (attr == MP_QSTR_axis_y_flip) {
            dest[0] = mp_obj_new_bool(self->axis_y_flip);
        } else if (attr == MP_QSTR_axis_swap) {
            dest[0] = mp_obj_new_bool(self->axis_swap);
        } else if (attr == MP_QSTR_axis_deadzone || attr == MP_QSTR_dead_zone) {
            dest[0] = mp_obj_new_int(self->axis_deadzone);
        } else if (attr == MP_QSTR_x_val) {
            dest[0] = mp_obj_new_int(self->x_val);
        } else if (attr == MP_QSTR_y_val) {
            dest[0] = mp_obj_new_int(self->y_val);
        } else if (attr == MP_QSTR_button_1) {
            dest[0] = mp_obj_new_bool(self->button_1);
        } else if (attr == MP_QSTR_button_2) {
            dest[0] = mp_obj_new_bool(self->button_2);
        } else {
            dest[1] = MP_OBJ_SENTINEL;
        }
    } else if (dest[1] != MP_OBJ_NULL) {
        if (attr == MP_QSTR_axis_x_min) {
            mp_int_t value = joystick_validate_axis_limit(dest[1]);
            if (value >= self->axis_x_max) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis minimum must be less than maximum"));
            }
            if (value > self->axis_x_center) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis minimum cannot exceed axis center"));
            }
            self->axis_x_min = value;
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_x_max) {
            mp_int_t value = joystick_validate_axis_limit(dest[1]);
            if (value <= self->axis_x_min) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis maximum must be greater than minimum"));
            }
            if (value < self->axis_x_center) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis maximum cannot be less than axis center"));
            }
            self->axis_x_max = value;
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_x_center) {
            mp_int_t value = joystick_validate_axis_limit(dest[1]);
            if (value < self->axis_x_min || value > self->axis_x_max) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis center must be within axis limits"));
            }
            self->axis_x_center = value;
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_y_min) {
            mp_int_t value = joystick_validate_axis_limit(dest[1]);
            if (value >= self->axis_y_max) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis minimum must be less than maximum"));
            }
            if (value > self->axis_y_center) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis minimum cannot exceed axis center"));
            }
            self->axis_y_min = value;
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_y_max) {
            mp_int_t value = joystick_validate_axis_limit(dest[1]);
            if (value <= self->axis_y_min) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis maximum must be greater than minimum"));
            }
            if (value < self->axis_y_center) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis maximum cannot be less than axis center"));
            }
            self->axis_y_max = value;
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_y_center) {
            mp_int_t value = joystick_validate_axis_limit(dest[1]);
            if (value < self->axis_y_min || value > self->axis_y_max) {
                mp_raise_ValueError(MP_ERROR_TEXT("axis center must be within axis limits"));
            }
            self->axis_y_center = value;
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_x_flip) {
            self->axis_x_flip = mp_obj_is_true(dest[1]);
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_y_flip) {
            self->axis_y_flip = mp_obj_is_true(dest[1]);
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_swap) {
            self->axis_swap = mp_obj_is_true(dest[1]);
            dest[0] = MP_OBJ_NULL;
        } else if (attr == MP_QSTR_axis_deadzone || attr == MP_QSTR_dead_zone) {
            self->axis_deadzone = mp_obj_get_int(dest[1]);
            if (self->axis_deadzone < 0 || self->axis_deadzone > ADC_MAX_VALUE) {
                mp_raise_ValueError(MP_ERROR_TEXT("dead zone must be in range 0..65535"));
            }
            dest[0] = MP_OBJ_NULL;
        } else {
            dest[1] = MP_OBJ_SENTINEL;
        }
    }
}
