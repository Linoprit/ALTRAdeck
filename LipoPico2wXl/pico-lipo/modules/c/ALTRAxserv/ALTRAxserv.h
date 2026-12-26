#ifndef ALTRAXSERV_H
#define ALTRAXSERV_H

#include "py/obj.h"

#if defined(__cplusplus)
extern "C" {
#endif

extern const mp_obj_type_t mp_type_xserv;

mp_obj_t altra_xserv_make_new(const mp_obj_type_t *type, size_t n_args,
    size_t n_kw, const mp_obj_t *args);
mp_obj_t altra_xserv_get_renderbuf(mp_obj_t self_in);
mp_obj_t altra_xserv_await_transfer(mp_obj_t self_in, mp_obj_t timeout_in);
mp_obj_t altra_xserv_is_new_frame(mp_obj_t self_in);
mp_obj_t altra_xserv_startx(size_t n_args, const mp_obj_t *pos_args,
    mp_map_t *kw_args);
mp_obj_t altra_xserv_backlight(mp_obj_t self_in, mp_obj_t on_off_in);
mp_obj_t altra_xserv_backlight_on(mp_obj_t self_in);
mp_obj_t altra_xserv_backlight_off(mp_obj_t self_in);
mp_obj_t altra_xserv_reset(mp_obj_t self_in);
mp_obj_t altra_xserv_set_rotation(mp_obj_t self_in, mp_obj_t rotation_in);
mp_obj_t altra_xserv_write_data(mp_obj_t self_in, mp_obj_t data_in);
mp_obj_t altra_xserv_write_command(size_t n_args, const mp_obj_t *args);
mp_obj_t altra_xserv_begin_transaction(mp_obj_t self_in);
mp_obj_t altra_xserv_end_transaction(mp_obj_t self_in);
mp_obj_t altra_xserv_dump_to_file(mp_obj_t self_in, mp_obj_t filename_in);
mp_obj_t altra_xserv_get_display_type(mp_obj_t self_in);
mp_obj_t altra_xserv_get_width(mp_obj_t self_in);
mp_obj_t altra_xserv_get_height(mp_obj_t self_in);
mp_obj_t altra_xserv_get_rotation(mp_obj_t self_in);
mp_obj_t altra_xserv_get_xmode(mp_obj_t self_in);
mp_obj_t altra_xserv_set_xmode(mp_obj_t self_in, mp_obj_t value_in);
mp_obj_t altra_xserv_switch_mode(mp_obj_t self_in, mp_obj_t value_in);
void altra_xserv_attr(mp_obj_t self_in, qstr attr, mp_obj_t *dest);

#if defined(__cplusplus)
}
#endif

#endif