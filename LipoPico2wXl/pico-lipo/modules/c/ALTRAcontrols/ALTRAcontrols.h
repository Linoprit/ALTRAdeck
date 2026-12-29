#ifndef ALTRACONTROLS_H
#define ALTRACONTROLS_H

#include "py/obj.h"

#if defined(__cplusplus)
extern "C" {
#endif

extern const mp_obj_type_t mp_type_joystick;

mp_obj_t altra_joystick_make_new(const mp_obj_type_t *type, size_t n_args,
    size_t n_kw, const mp_obj_t *args);
mp_obj_t altra_joystick_cycle(mp_obj_t self_in);
mp_obj_t altra_joystick_calibrate(mp_obj_t self_in);
void altra_joystick_attr(mp_obj_t self_in, qstr attr, mp_obj_t *dest);

#if defined(__cplusplus)
}
#endif

#endif