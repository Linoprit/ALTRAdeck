extern "C" {
#include "py/objlist.h"
#include "py/mphal.h"
#include "py/runtime.h"

#include <stdint.h>

#include "canvas.h"
#include "fxbuf.h"
#include "fxbufset.h"
#include "sprite.h"
#include "ALTRAxserv.h"

extern const mp_obj_type_t mp_type_point;
extern const mp_obj_type_t mp_type_poly;
extern const mp_obj_type_t mp_type_sprite;

static altra_canvas_obj_t *altra_canvas_from_obj(mp_obj_t self_in) {
    return static_cast<altra_canvas_obj_t *>(MP_OBJ_TO_PTR(self_in));
}

static void altra_canvas_sync(altra_canvas_obj_t *self) {
    mp_obj_list_get(self->content_obj, &self->count, &self->content);
}

static void altra_canvas_require_render_ready(altra_canvas_obj_t *self) {
    if (self->frame_pending) {
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("wait for frame transfer before rendering"));
    }
}

static void altra_canvas_fill(mp_obj_t fxbuf, mp_int_t color) {
    altra_fxbuf_fill(fxbuf, color);
}

static mp_obj_t altra_canvas_call_xserv(mp_obj_t xserv, qstr method,
                                        size_t n_args, mp_obj_t *args) {
    mp_obj_t method_args[4];
    if (n_args > 2) {
        mp_raise_ValueError(MP_ERROR_TEXT("too many xserv method arguments"));
    }
    mp_load_method(xserv, method, method_args);
    for (size_t i = 0; i < n_args; ++i) {
        method_args[i + 2] = args[i];
    }
    return mp_call_method_n_kw(n_args, 0, method_args);
}

static mp_int_t altra_canvas_get_timeout(mp_obj_t timeout_in) {
    mp_int_t timeout = mp_obj_get_int(timeout_in);
    if (timeout < 0) {
        mp_raise_ValueError(MP_ERROR_TEXT("timeout must be non-negative"));
    }
    return timeout;
}

typedef struct {
    mp_int_t x;
    mp_int_t y;
    size_t width;
    size_t height;
} altra_sprite_bounds_t;

typedef struct {
    const mp_obj_t *points;
    size_t count;
    double x;
    double y;
} altra_collision_polygon_t;

static void altra_canvas_get_sprite_bounds(const altra_sprite_obj_t *sprite,
    altra_sprite_bounds_t *bounds) {
    const auto *fxset = static_cast<const altra_fxbufset_obj_t *>(
        MP_OBJ_TO_PTR(sprite->fxset));
    if (sprite->fx_idx >= fxset->count) {
        mp_raise_msg(&mp_type_IndexError, MP_ERROR_TEXT("sprite fx_idx out of range"));
    }

    mp_obj_t fxbuf = fxset->fbufs[sprite->fx_idx];
    if (!altra_fxbuf_get_info(fxbuf, &bounds->width, &bounds->height)) {
        mp_raise_TypeError(MP_ERROR_TEXT("sprite fxset contains a non-fxbuf object"));
    }
    bounds->x = mp_obj_get_int(mp_load_attr(sprite->pos, MP_QSTR_x));
    bounds->y = mp_obj_get_int(mp_load_attr(sprite->pos, MP_QSTR_y));
}

static int64_t altra_canvas_add_size(int64_t value, size_t size) {
    if (value > INT64_MAX - (int64_t)size) {
        return INT64_MAX;
    }
    return value + (int64_t)size;
}

static bool altra_canvas_bounds_overlap(const altra_sprite_bounds_t *a,
    const altra_sprite_bounds_t *b) {
    int64_t a_right = altra_canvas_add_size(a->x, a->width);
    int64_t b_right = altra_canvas_add_size(b->x, b->width);
    int64_t a_bottom = altra_canvas_add_size(a->y, a->height);
    int64_t b_bottom = altra_canvas_add_size(b->y, b->height);
    return a->x <= b_right && b->x <= a_right
        && a->y <= b_bottom && b->y <= a_bottom;
}

static void altra_canvas_get_collision_polygon(const altra_sprite_obj_t *sprite,
    altra_collision_polygon_t *polygon) {
    altra_sprite_bounds_t bounds;
    altra_canvas_get_sprite_bounds(sprite, &bounds);
    polygon->x = (double)bounds.x;
    polygon->y = (double)bounds.y;

    mp_obj_t collis_box = altra_fxbuf_get_collis_box(
        static_cast<const altra_fxbufset_obj_t *>(MP_OBJ_TO_PTR(sprite->fxset))
            ->fbufs[sprite->fx_idx]);
    if (!mp_obj_is_type(collis_box, &mp_type_poly)) {
        mp_raise_TypeError(MP_ERROR_TEXT("sprite collis_box must be a poly"));
    }

    mp_obj_t points_obj = mp_load_attr(collis_box, MP_QSTR_points);
    size_t count;
    mp_obj_t *points;
    mp_obj_get_array(points_obj, &count, &points);
    if (count == 0) {
        polygon->points = NULL;
        polygon->count = 0;
        return;
    }
    if (count < 3) {
        mp_raise_ValueError(MP_ERROR_TEXT("collis_box must have at least three points"));
    }

    polygon->points = points;
    polygon->count = count;
}

static void altra_canvas_polygon_point(const altra_collision_polygon_t *polygon,
    size_t index, double *x, double *y) {
    mp_obj_t point = polygon->points[index];
    *x = mp_obj_get_int(mp_load_attr(point, MP_QSTR_x));
    *y = mp_obj_get_int(mp_load_attr(point, MP_QSTR_y));
    *x += polygon->x;
    *y += polygon->y;
}

static double altra_canvas_polygon_area2(const altra_collision_polygon_t *polygon) {
    double area = 0;
    for (size_t i = 0; i < polygon->count; ++i) {
        double x1, y1, x2, y2;
        altra_canvas_polygon_point(polygon, i, &x1, &y1);
        altra_canvas_polygon_point(polygon, (i + 1) % polygon->count, &x2, &y2);
        area += x1 * y2 - x2 * y1;
    }
    if (area == 0) {
        mp_raise_ValueError(MP_ERROR_TEXT("collis_box must have non-zero area"));
    }
    return area;
}

static void altra_canvas_add_pair(mp_obj_t result, mp_obj_t first, mp_obj_t second) {
    mp_obj_t pair[] = { first, second };
    mp_obj_list_append(result, mp_obj_new_tuple(MP_ARRAY_SIZE(pair), pair));
}

mp_obj_t altra_canvas_do_aabb_detection(size_t n_args, const mp_obj_t *args) {
    mp_obj_t self_in = args[0];
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    altra_canvas_sync(self);
    mp_obj_t result = mp_obj_new_list(0, NULL);

    if (n_args == 1) {
        for (size_t i = 0; i < self->count; ++i) {
            if (!mp_obj_is_type(self->content[i], &mp_type_sprite)) {
                mp_raise_TypeError(MP_ERROR_TEXT("canvas content must contain sprites"));
            }
            const auto *first = static_cast<const altra_sprite_obj_t *>(
                MP_OBJ_TO_PTR(self->content[i]));
            if (!first->visible) {
                continue;
            }
            altra_sprite_bounds_t first_bounds;
            altra_canvas_get_sprite_bounds(first, &first_bounds);

            for (size_t j = i + 1; j < self->count; ++j) {
                if (!mp_obj_is_type(self->content[j], &mp_type_sprite)) {
                    mp_raise_TypeError(MP_ERROR_TEXT("canvas content must contain sprites"));
                }
                const auto *second = static_cast<const altra_sprite_obj_t *>(
                    MP_OBJ_TO_PTR(self->content[j]));
                if (self->content[i] == self->content[j]
                    || !second->visible
                    || (first->is_static && second->is_static)
                    || first->collis_group != second->collis_group) {
                    continue;
                }
                altra_sprite_bounds_t second_bounds;
                altra_canvas_get_sprite_bounds(second, &second_bounds);
                if (altra_canvas_bounds_overlap(&first_bounds, &second_bounds)) {
                    altra_canvas_add_pair(result, self->content[i], self->content[j]);
                }
            }
        }
    } else if (n_args == 3
        && mp_obj_is_type(args[1], &mp_type_sprite)
        && mp_obj_is_type(args[2], &mp_type_sprite)) {
        const auto *first = static_cast<const altra_sprite_obj_t *>(
            MP_OBJ_TO_PTR(args[1]));
        const auto *second = static_cast<const altra_sprite_obj_t *>(
            MP_OBJ_TO_PTR(args[2]));
        if (args[1] != args[2]
            && first->visible
            && second->visible
            && !(first->is_static && second->is_static)
            && first->collis_group == second->collis_group) {
            altra_sprite_bounds_t first_bounds;
            altra_sprite_bounds_t second_bounds;
            altra_canvas_get_sprite_bounds(first, &first_bounds);
            altra_canvas_get_sprite_bounds(second, &second_bounds);
            if (altra_canvas_bounds_overlap(&first_bounds, &second_bounds)) {
                altra_canvas_add_pair(result, args[1], args[2]);
            }
        }
    } else if (n_args == 3) {
        mp_int_t group_1 = mp_obj_get_int(args[1]);
        mp_int_t group_2 = mp_obj_get_int(args[2]);
        for (size_t i = 0; i < self->count; ++i) {
            if (!mp_obj_is_type(self->content[i], &mp_type_sprite)) {
                mp_raise_TypeError(MP_ERROR_TEXT("canvas content must contain sprites"));
            }
            const auto *first = static_cast<const altra_sprite_obj_t *>(
                MP_OBJ_TO_PTR(self->content[i]));
            if (!first->visible || first->object_group != group_1) {
                continue;
            }
            altra_sprite_bounds_t first_bounds;
            altra_canvas_get_sprite_bounds(first, &first_bounds);

            for (size_t j = 0; j < self->count; ++j) {
                if (!mp_obj_is_type(self->content[j], &mp_type_sprite)) {
                    mp_raise_TypeError(MP_ERROR_TEXT("canvas content must contain sprites"));
                }
                const auto *second = static_cast<const altra_sprite_obj_t *>(
                    MP_OBJ_TO_PTR(self->content[j]));
                if (self->content[i] == self->content[j]
                    || !second->visible
                    || second->object_group != group_2
                    || first->object_group == second->object_group
                    || (first->is_static && second->is_static)
                    || first->collis_group != second->collis_group) {
                    continue;
                }
                altra_sprite_bounds_t second_bounds;
                altra_canvas_get_sprite_bounds(second, &second_bounds);
                if (altra_canvas_bounds_overlap(&first_bounds, &second_bounds)) {
                    altra_canvas_add_pair(result, self->content[i], self->content[j]);
                }
            }
        }
    } else {
        mp_raise_TypeError(MP_ERROR_TEXT(
            "do_aabb_detection expects no arguments, two groups, or two sprites"));
    }
    self->aabb_collision = result;
    return result;
}

typedef bool (*altra_collision_test_t)(const altra_sprite_obj_t *,
    const altra_sprite_obj_t *);

static void altra_canvas_get_pair(mp_obj_t pair_obj, mp_obj_t *first_obj,
    mp_obj_t *second_obj) {
    size_t count;
    mp_obj_t *items;
    mp_obj_get_array(pair_obj, &count, &items);
    if (count != 2) {
        mp_raise_ValueError(MP_ERROR_TEXT("each collision pair must contain two sprites"));
    }
    if (!mp_obj_is_type(items[0], &mp_type_sprite)
        || !mp_obj_is_type(items[1], &mp_type_sprite)) {
        mp_raise_TypeError(MP_ERROR_TEXT("collision pairs must contain sprites"));
    }
    *first_obj = items[0];
    *second_obj = items[1];
}

mp_obj_t altra_canvas_have_collided(size_t n_args, const mp_obj_t *args) {
    (void)n_args;
    mp_obj_t first_sprite = args[1];
    mp_obj_t second_sprite = args[2];
    if (!mp_obj_is_type(first_sprite, &mp_type_sprite)
        || !mp_obj_is_type(second_sprite, &mp_type_sprite)) {
        mp_raise_TypeError(MP_ERROR_TEXT("have_collided expects two sprites"));
    }

    size_t pair_count;
    mp_obj_t *pairs;
    mp_obj_get_array(args[3], &pair_count, &pairs);
    for (size_t i = 0; i < pair_count; ++i) {
        mp_obj_t pair_first, pair_second;
        altra_canvas_get_pair(pairs[i], &pair_first, &pair_second);
        if ((pair_first == first_sprite && pair_second == second_sprite)
            || (pair_first == second_sprite && pair_second == first_sprite)) {
            return mp_const_true;
        }
    }
    return mp_const_false;
}

static mp_obj_t altra_canvas_filter_pairs(mp_obj_t pairs_in,
    altra_collision_test_t collision_test) {
    size_t count;
    mp_obj_t *pairs;
    mp_obj_get_array(pairs_in, &count, &pairs);
    mp_obj_t result = mp_obj_new_list(0, NULL);
    for (size_t i = 0; i < count; ++i) {
        mp_obj_t first_obj, second_obj;
        altra_canvas_get_pair(pairs[i], &first_obj, &second_obj);
        const auto *first = static_cast<const altra_sprite_obj_t *>(
            MP_OBJ_TO_PTR(first_obj));
        const auto *second = static_cast<const altra_sprite_obj_t *>(
            MP_OBJ_TO_PTR(second_obj));
        if (first_obj != second_obj
            && first->visible
            && second->visible
            && first->collis_group == second->collis_group
            && collision_test(first, second)) {
            altra_canvas_add_pair(result, first_obj, second_obj);
        }
    }
    return result;
}

static void altra_canvas_project_polygon(const altra_collision_polygon_t *polygon,
    double axis_x, double axis_y, double *minimum, double *maximum) {
    double x, y;
    altra_canvas_polygon_point(polygon, 0, &x, &y);
    *minimum = *maximum = x * axis_x + y * axis_y;
    for (size_t i = 1; i < polygon->count; ++i) {
        altra_canvas_polygon_point(polygon, i, &x, &y);
        double projection = x * axis_x + y * axis_y;
        if (projection < *minimum) {
            *minimum = projection;
        }
        if (projection > *maximum) {
            *maximum = projection;
        }
    }
}

static bool altra_canvas_sta_axes_overlap(
    const altra_collision_polygon_t *source,
    const altra_collision_polygon_t *other) {
    for (size_t i = 0; i < source->count; ++i) {
        double x1, y1, x2, y2;
        altra_canvas_polygon_point(source, i, &x1, &y1);
        altra_canvas_polygon_point(source, (i + 1) % source->count, &x2, &y2);
        double axis_x = y1 - y2;
        double axis_y = x2 - x1;
        if (axis_x == 0 && axis_y == 0) {
            continue;
        }
        double source_min, source_max, other_min, other_max;
        altra_canvas_project_polygon(source, axis_x, axis_y,
            &source_min, &source_max);
        altra_canvas_project_polygon(other, axis_x, axis_y,
            &other_min, &other_max);
        if (source_max < other_min || other_max < source_min) {
            return false;
        }
    }
    return true;
}

static bool altra_canvas_sta_collision(const altra_sprite_obj_t *first,
    const altra_sprite_obj_t *second) {
    altra_collision_polygon_t first_polygon, second_polygon;
    altra_canvas_get_collision_polygon(first, &first_polygon);
    altra_canvas_get_collision_polygon(second, &second_polygon);
    if (first_polygon.count == 0 || second_polygon.count == 0) {
        return false;
    }
    (void)altra_canvas_polygon_area2(&first_polygon);
    (void)altra_canvas_polygon_area2(&second_polygon);
    return altra_canvas_sta_axes_overlap(&first_polygon, &second_polygon)
        && altra_canvas_sta_axes_overlap(&second_polygon, &first_polygon);
}

static bool altra_canvas_ent_separated(const altra_collision_polygon_t *source,
    const altra_collision_polygon_t *other, double orientation) {
    for (size_t i = 0; i < source->count; ++i) {
        double x1, y1, x2, y2;
        altra_canvas_polygon_point(source, i, &x1, &y1);
        altra_canvas_polygon_point(source, (i + 1) % source->count, &x2, &y2);
        bool all_outside = true;
        for (size_t j = 0; j < other->count; ++j) {
            double x, y;
            altra_canvas_polygon_point(other, j, &x, &y);
            double side = ((x2 - x1) * (y - y1) - (y2 - y1) * (x - x1))
                * orientation;
            if (side >= 0) {
                all_outside = false;
                break;
            }
        }
        if (all_outside) {
            return true;
        }
    }
    return false;
}

static bool altra_canvas_ent_collision(const altra_sprite_obj_t *first,
    const altra_sprite_obj_t *second) {
    altra_collision_polygon_t first_polygon, second_polygon;
    altra_canvas_get_collision_polygon(first, &first_polygon);
    altra_canvas_get_collision_polygon(second, &second_polygon);
    if (first_polygon.count == 0 || second_polygon.count == 0) {
        return false;
    }
    double first_area = altra_canvas_polygon_area2(&first_polygon);
    double second_area = altra_canvas_polygon_area2(&second_polygon);
    return !altra_canvas_ent_separated(&first_polygon, &second_polygon,
            first_area > 0 ? 1 : -1)
        && !altra_canvas_ent_separated(&second_polygon, &first_polygon,
            second_area > 0 ? 1 : -1);
}

static uint16_t altra_canvas_transparency_key(int32_t color) {
    return (uint16_t)(((color >> 8) & 0xf800)
        | ((color >> 5) & 0x07e0)
        | ((color >> 3) & 0x001f));
}

static bool altra_canvas_pixelwise_collision(const altra_sprite_obj_t *first,
    const altra_sprite_obj_t *second) {
    altra_sprite_bounds_t first_bounds, second_bounds;
    altra_canvas_get_sprite_bounds(first, &first_bounds);
    altra_canvas_get_sprite_bounds(second, &second_bounds);

    int64_t left = first_bounds.x > second_bounds.x
        ? first_bounds.x : second_bounds.x;
    int64_t top = first_bounds.y > second_bounds.y
        ? first_bounds.y : second_bounds.y;
    int64_t right1 = altra_canvas_add_size(first_bounds.x, first_bounds.width);
    int64_t right2 = altra_canvas_add_size(second_bounds.x, second_bounds.width);
    int64_t bottom1 = altra_canvas_add_size(first_bounds.y, first_bounds.height);
    int64_t bottom2 = altra_canvas_add_size(second_bounds.y, second_bounds.height);
    int64_t right = right1 < right2 ? right1 : right2;
    int64_t bottom = bottom1 < bottom2 ? bottom1 : bottom2;
    if (right <= left || bottom <= top) {
        return false;
    }

    const auto *first_set = static_cast<const altra_fxbufset_obj_t *>(
        MP_OBJ_TO_PTR(first->fxset));
    const auto *second_set = static_cast<const altra_fxbufset_obj_t *>(
        MP_OBJ_TO_PTR(second->fxset));
    mp_obj_t first_fxbuf = first_set->fbufs[first->fx_idx];
    mp_obj_t second_fxbuf = second_set->fbufs[second->fx_idx];
    const auto *first_buffer = static_cast<const altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(first_fxbuf));
    const auto *second_buffer = static_cast<const altra_fxbuf_obj_t *>(
        MP_OBJ_TO_PTR(second_fxbuf));
    mp_buffer_info_t first_raw, second_raw;
    mp_get_buffer_raise(altra_fxbuf_get_raw(first_fxbuf), &first_raw, MP_BUFFER_READ);
    mp_get_buffer_raise(altra_fxbuf_get_raw(second_fxbuf), &second_raw, MP_BUFFER_READ);
    const uint16_t *first_pixels = static_cast<const uint16_t *>(first_raw.buf);
    const uint16_t *second_pixels = static_cast<const uint16_t *>(second_raw.buf);
    uint16_t first_key = altra_canvas_transparency_key(first_buffer->trans_col);
    uint16_t second_key = altra_canvas_transparency_key(second_buffer->trans_col);

    for (int64_t y = top; y < bottom; ++y) {
        size_t first_y = (size_t)(y - first_bounds.y);
        size_t second_y = (size_t)(y - second_bounds.y);
        for (int64_t x = left; x < right; ++x) {
            size_t first_x = (size_t)(x - first_bounds.x);
            size_t second_x = (size_t)(x - second_bounds.x);
            uint16_t first_pixel = first_pixels[first_y * first_bounds.width + first_x];
            uint16_t second_pixel = second_pixels[second_y * second_bounds.width + second_x];
            if (first_pixel != first_key && second_pixel != second_key) {
                return true;
            }
        }
    }
    return false;
}

mp_obj_t altra_canvas_do_sta_detection(mp_obj_t self_in, mp_obj_t pairs_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    self->sta_collision = altra_canvas_filter_pairs(pairs_in,
        altra_canvas_sta_collision);
    return self->sta_collision;
}

mp_obj_t altra_canvas_do_ent_detection(mp_obj_t self_in, mp_obj_t pairs_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    self->ent_collision = altra_canvas_filter_pairs(pairs_in,
        altra_canvas_ent_collision);
    return self->ent_collision;
}

mp_obj_t altra_canvas_do_pixelwise_detection(mp_obj_t self_in, mp_obj_t pairs_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    self->pixelwise_collision = altra_canvas_filter_pairs(pairs_in,
        altra_canvas_pixelwise_collision);
    return self->pixelwise_collision;
}

void altra_canvas_attr(mp_obj_t self_in, qstr attr, mp_obj_t *dest) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    bool *flag = NULL;
    if (attr == MP_QSTR_enable_aabb) {
        flag = &self->enable_aabb;
    } else if (attr == MP_QSTR_enable_sta) {
        flag = &self->enable_sta;
    } else if (attr == MP_QSTR_enable_ent) {
        flag = &self->enable_ent;
    } else if (attr == MP_QSTR_enable_pixelwise) {
        flag = &self->enable_pixelwise;
    }

    if (flag == NULL) {
        if (dest[0] == MP_OBJ_NULL) {
            dest[1] = MP_OBJ_SENTINEL;
        }
        return;
    }
    if (dest[0] == MP_OBJ_NULL) {
        dest[0] = mp_obj_new_bool(*flag);
    } else if (dest[1] != MP_OBJ_NULL) {
        *flag = mp_obj_is_true(dest[1]);
        dest[0] = MP_OBJ_NULL;
    }
}

mp_obj_t altra_canvas_make_new(const mp_obj_type_t *type, size_t n_args,
    size_t n_kw, const mp_obj_t *args) {
    static const mp_arg_t allowed_args[] = {
        {MP_QSTR_xserv, MP_ARG_REQUIRED | MP_ARG_OBJ,
            {.u_obj = MP_OBJ_NULL}},
        {MP_QSTR_bkg_col, MP_ARG_INT, {.u_int = 0}},
    };
    mp_arg_val_t values[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all_kw_array(n_args, n_kw, args,
        MP_ARRAY_SIZE(allowed_args), allowed_args, values);
    if (!mp_obj_is_type(values[0].u_obj, &mp_type_xserv)) {
        mp_raise_TypeError(MP_ERROR_TEXT("canvas expects an xserv instance"));
    }

    mp_int_t width = mp_obj_get_int(
        mp_load_attr(values[0].u_obj, MP_QSTR_width));
    mp_int_t height = mp_obj_get_int(
        mp_load_attr(values[0].u_obj, MP_QSTR_height));
    if (width <= 0 || height <= 0) {
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("start xserv before creating a canvas"));
    }
    altra_canvas_obj_t *self = mp_obj_malloc(altra_canvas_obj_t, type);
    self->bkg_col = values[1].u_int;
    self->xserv = values[0].u_obj;
    self->render_buf = altra_canvas_call_xserv(self->xserv,
        MP_QSTR_get_renderbuf, 0, NULL);
    self->content = NULL;
    self->count = 0;
    self->aabb_collision = mp_obj_new_list(0, NULL);
    self->sta_collision = mp_obj_new_list(0, NULL);
    self->ent_collision = mp_obj_new_list(0, NULL);
    self->pixelwise_collision = mp_obj_new_list(0, NULL);
    self->enable_aabb = false;
    self->enable_sta = false;
    self->enable_ent = false;
    self->enable_pixelwise = false;
    self->frame_pending = false;
    self->content_obj = mp_obj_new_list(0, NULL);
    self->content = NULL;
    self->count = 0;
    return MP_OBJ_FROM_PTR(self);
}

mp_obj_t altra_canvas_get_width(mp_obj_t self_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    return mp_load_attr(self->xserv, MP_QSTR_width);
}

mp_obj_t altra_canvas_get_height(mp_obj_t self_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    return mp_load_attr(self->xserv, MP_QSTR_height);
}

mp_obj_t altra_canvas_get_bkg_col(mp_obj_t self_in) {
    return mp_obj_new_int(altra_canvas_from_obj(self_in)->bkg_col);
}

mp_obj_t altra_canvas_get_content(mp_obj_t self_in) {
    return altra_canvas_from_obj(self_in)->content_obj;
}

mp_obj_t altra_canvas_get_count(mp_obj_t self_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    altra_canvas_sync(self);
    return mp_obj_new_int_from_uint(self->count);
}

mp_obj_t altra_canvas_get_fxbuf(mp_obj_t self_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    altra_canvas_require_render_ready(self);
    return self->render_buf;
}

mp_obj_t altra_canvas_get_aabb_collisions(mp_obj_t self_in) {
    return altra_canvas_from_obj(self_in)->aabb_collision;
}

mp_obj_t altra_canvas_get_sta_collisions(mp_obj_t self_in) {
    return altra_canvas_from_obj(self_in)->sta_collision;
}

mp_obj_t altra_canvas_get_ent_collisions(mp_obj_t self_in) {
    return altra_canvas_from_obj(self_in)->ent_collision;
}

mp_obj_t altra_canvas_get_pixelwise_collisions(mp_obj_t self_in) {
    return altra_canvas_from_obj(self_in)->pixelwise_collision;
}

mp_obj_t altra_canvas_add_sprite(mp_obj_t self_in, mp_obj_t sprite_in) {
    if (!mp_obj_is_type(sprite_in, &mp_type_sprite)) {
        mp_raise_TypeError(MP_ERROR_TEXT("add_sprite expects a sprite"));
    }

    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    const auto *sprite = static_cast<const altra_sprite_obj_t *>(MP_OBJ_TO_PTR(sprite_in));
    mp_obj_t insert_method[4];
    mp_load_method(self->content_obj, MP_QSTR_insert, insert_method);

    size_t index = 0;
    while (index < self->count) {
        const auto *existing = static_cast<const altra_sprite_obj_t *>(
            MP_OBJ_TO_PTR(self->content[index]));
        if (existing->z_coord >= sprite->z_coord) {
            break;
        }
        ++index;
    }
    insert_method[2] = mp_obj_new_int_from_uint(index);
    insert_method[3] = sprite_in;
    mp_call_method_n_kw(2, 0, insert_method);
    altra_canvas_sync(self);
    return mp_const_none;
}

mp_obj_t altra_canvas_reorder_objects(mp_obj_t self_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    altra_canvas_sync(self);

    for (size_t i = 0; i < self->count; ++i) {
        if (!mp_obj_is_type(self->content[i], &mp_type_sprite)) {
            mp_raise_TypeError(MP_ERROR_TEXT("canvas content must contain sprites"));
        }
    }

    for (size_t i = 1; i < self->count; ++i) {
        mp_obj_t current = self->content[i];
        const auto *current_sprite = static_cast<const altra_sprite_obj_t *>(
            MP_OBJ_TO_PTR(current));
        size_t index = i;
        while (index > 0) {
            const auto *previous_sprite = static_cast<const altra_sprite_obj_t *>(
                MP_OBJ_TO_PTR(self->content[index - 1]));
            if (previous_sprite->z_coord <= current_sprite->z_coord) {
                break;
            }
            self->content[index] = self->content[index - 1];
            --index;
        }
        self->content[index] = current;
    }
    return mp_const_none;
}

mp_obj_t altra_canvas_render(mp_obj_t self_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    altra_canvas_require_render_ready(self);
    altra_canvas_sync(self);

    altra_canvas_fill(self->render_buf, self->bkg_col);

    for (size_t i = 0; i < self->count; ++i) {
        const auto *sprite = static_cast<const altra_sprite_obj_t *>(
            MP_OBJ_TO_PTR(self->content[i]));
        if (!sprite->visible) {
            continue;
        }
        const auto *fxset = static_cast<const altra_fxbufset_obj_t *>(
            MP_OBJ_TO_PTR(sprite->fxset));
        if (sprite->fx_idx >= fxset->count) {
            mp_raise_msg(&mp_type_IndexError, MP_ERROR_TEXT("sprite fx_idx out of range"));
        }

        mp_obj_t source_fxbuf = fxset->fbufs[sprite->fx_idx];
        mp_int_t x = mp_obj_get_int(mp_load_attr(sprite->pos, MP_QSTR_x));
        mp_int_t y = mp_obj_get_int(mp_load_attr(sprite->pos, MP_QSTR_y));
        altra_fxbuf_blit(self->render_buf, source_fxbuf, x, y);
    }

    return mp_const_none;
}

mp_obj_t altra_canvas_do_collision_detection(mp_obj_t self_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);

    self->aabb_collision = mp_obj_new_list(0, NULL);
    self->sta_collision = mp_obj_new_list(0, NULL);
    self->ent_collision = mp_obj_new_list(0, NULL);
    self->pixelwise_collision = mp_obj_new_list(0, NULL);
    if (self->enable_aabb) {
        mp_obj_t pair_args[] = { self_in };
        mp_obj_t pairs = altra_canvas_do_aabb_detection(1, pair_args);
        if (self->enable_sta) {
            altra_canvas_do_sta_detection(self_in, pairs);
        }
        if (self->enable_ent) {
            altra_canvas_do_ent_detection(self_in, pairs);
        }
        if (self->enable_pixelwise) {
            altra_canvas_do_pixelwise_detection(self_in, pairs);
        }
    }

    return mp_const_none;
}

mp_obj_t altra_canvas_await_transfer(mp_obj_t self_in, mp_obj_t timeout_in) {
    altra_canvas_obj_t *self = altra_canvas_from_obj(self_in);
    mp_int_t timeout = altra_canvas_get_timeout(timeout_in);
    if (!self->frame_pending) {
        altra_canvas_call_xserv(self->xserv, MP_QSTR_is_new_frame, 0, NULL);
        self->frame_pending = true;
    }
    mp_obj_t args[] = {mp_obj_new_int(timeout)};
    mp_obj_t render_buf = altra_canvas_call_xserv(self->xserv,
        MP_QSTR_await_transfer, 1, args);
    bool completed = mp_obj_is_type(render_buf, &mp_type_fxbuf);
    if (!completed) {
        return mp_const_false;
    }
    self->render_buf = render_buf;
    self->frame_pending = false;
    return mp_const_true;
}

mp_obj_t altra_canvas_cycle(mp_obj_t self_in, mp_obj_t timeout_in) {
    altra_canvas_get_timeout(timeout_in);
    altra_canvas_render(self_in);
    altra_canvas_do_collision_detection(self_in);
    return altra_canvas_await_transfer(self_in, timeout_in);
}
}
