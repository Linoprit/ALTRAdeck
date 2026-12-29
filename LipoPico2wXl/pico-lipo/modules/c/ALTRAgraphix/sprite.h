#ifndef ALTRAGRAPHIX_SPRITE_H
#define ALTRAGRAPHIX_SPRITE_H

#include "py/obj.h"

#define ALTRA_SPRITE_NAME_SIZE (16)

typedef struct _altra_sprite_obj_t {
    mp_obj_base_t base;
    mp_int_t id;
    mp_obj_t name;
    size_t name_len;
    mp_obj_t pos;
    mp_int_t z_coord;
    mp_float_t rotation;
    mp_float_t scale;
    mp_int_t collis_group;
    mp_int_t object_group;
    bool anim_active;
    bool is_static;
    bool visible;
    bool has_changed;
    size_t fx_idx;
    mp_obj_t fxset;
} altra_sprite_obj_t;

#if defined(__cplusplus)
extern "C" {
#endif

extern const mp_obj_type_t mp_type_sprite;

mp_obj_t altra_sprite_make_new(const mp_obj_type_t *type, size_t n_args,
    size_t n_kw, const mp_obj_t *args);

#define ALTRA_SPRITE_METHOD(name) mp_obj_t altra_sprite_##name(mp_obj_t self_in)
#define ALTRA_SPRITE_SETTER(name) mp_obj_t altra_sprite_set_##name(mp_obj_t self_in, mp_obj_t value_in)

ALTRA_SPRITE_METHOD(get_id);
ALTRA_SPRITE_SETTER(id);
ALTRA_SPRITE_METHOD(get_name);
ALTRA_SPRITE_SETTER(name);
ALTRA_SPRITE_METHOD(get_pos);
ALTRA_SPRITE_SETTER(pos);
mp_obj_t altra_sprite_move(mp_obj_t self_in, mp_obj_t x_in, mp_obj_t y_in);
ALTRA_SPRITE_METHOD(get_z_coord);
ALTRA_SPRITE_SETTER(z_coord);
ALTRA_SPRITE_METHOD(get_rotation);
ALTRA_SPRITE_SETTER(rotation);
ALTRA_SPRITE_METHOD(get_scale);
ALTRA_SPRITE_SETTER(scale);
ALTRA_SPRITE_METHOD(get_collis_box);
ALTRA_SPRITE_SETTER(collis_box);
ALTRA_SPRITE_METHOD(get_collis_group);
ALTRA_SPRITE_SETTER(collis_group);
ALTRA_SPRITE_METHOD(get_object_group);
ALTRA_SPRITE_SETTER(object_group);
ALTRA_SPRITE_METHOD(get_anim_active);
ALTRA_SPRITE_SETTER(anim_active);
ALTRA_SPRITE_METHOD(get_static);
ALTRA_SPRITE_SETTER(static);
ALTRA_SPRITE_METHOD(get_visible);
ALTRA_SPRITE_SETTER(visible);
ALTRA_SPRITE_METHOD(get_has_changed);
ALTRA_SPRITE_SETTER(has_changed);
ALTRA_SPRITE_METHOD(get_fx_idx);
ALTRA_SPRITE_SETTER(fx_idx);
ALTRA_SPRITE_METHOD(get_fxset);
ALTRA_SPRITE_SETTER(fxset);
ALTRA_SPRITE_METHOD(inc_fx_idx);
ALTRA_SPRITE_METHOD(dec_fx_idx);

#undef ALTRA_SPRITE_METHOD
#undef ALTRA_SPRITE_SETTER

#if defined(__cplusplus)
}
#endif

#endif
