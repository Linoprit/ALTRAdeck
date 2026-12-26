extern "C" {
#include "extmod/modmachine.h"
#include "py/mphal.h"
#include "py/mpthread.h"
#include "py/runtime.h"

#include "ALTRAxserv.h"
#include "fxbuf.h"
}

#include <algorithm>
#include <stdint.h>
#include <stdio.h>

MP_REGISTER_ROOT_POINTER(mp_obj_t altra_xserv_thread_root);

namespace {

enum {
    XMODE_NONE = 0,
    XMODE_TEXT = 1,
    XMODE_GFXT = 2,
    XMODE_GFXP = 3,
};

struct xserv_obj_t {
    mp_obj_base_t base;
    mp_obj_t spi;
    mp_obj_t cs;
    mp_obj_t dc;
    mp_obj_t rst;
    mp_obj_t bkl;
    bool bkl_on;
    mp_obj_t display_type;
    mp_obj_t driver;
    mp_obj_t render_buf;
    mp_obj_t display_buf;
    mp_obj_base_t *spi_base;
    void (*spi_transfer)(mp_obj_base_t *, size_t, const uint8_t *, uint8_t *);
    mp_hal_pin_obj_t cs_pin;
    mp_hal_pin_obj_t dc_pin;
    mp_hal_pin_obj_t rst_pin;
    mp_hal_pin_obj_t bkl_pin;
    const uint8_t *render_data;
    const uint8_t *display_data;
    size_t frame_length;
    mp_int_t width;
    mp_int_t height;
    mp_int_t rotation;
    mp_int_t xmode;
    bool running;
    bool worker_running;
    bool transfer_pending;
    bool transfer_in_progress;
    bool transfer_complete;
    bool transaction_active;
#if MICROPY_PY_THREAD
    mp_thread_mutex_t state_mutex;
    mp_thread_mutex_t spi_mutex;
#endif
};

static xserv_obj_t *xserv_from_obj(mp_obj_t self_in) {
    return static_cast<xserv_obj_t *>(MP_OBJ_TO_PTR(self_in));
}

static void xserv_state_lock(xserv_obj_t *self) {
#if MICROPY_PY_THREAD
    mp_thread_mutex_lock(&self->state_mutex, 1);
#else
    (void)self;
#endif
}

static void xserv_state_unlock(xserv_obj_t *self) {
#if MICROPY_PY_THREAD
    mp_thread_mutex_unlock(&self->state_mutex);
#else
    (void)self;
#endif
}

static void xserv_spi_lock(xserv_obj_t *self) {
#if MICROPY_PY_THREAD
    mp_thread_mutex_lock(&self->spi_mutex, 1);
#else
    (void)self;
#endif
}

static void xserv_spi_unlock(xserv_obj_t *self) {
#if MICROPY_PY_THREAD
    mp_thread_mutex_unlock(&self->spi_mutex);
#else
    (void)self;
#endif
}

static inline void xserv_pin_write(mp_hal_pin_obj_t pin, mp_int_t value) {
    mp_hal_pin_write(pin, value != 0);
}

static void xserv_pin_init(mp_obj_t pin, mp_int_t value) {
    mp_obj_t init_args[5];
    mp_load_method(pin, MP_QSTR_init, init_args);
    init_args[2] = mp_load_attr(pin, MP_QSTR_OUT);
    init_args[3] = MP_OBJ_NEW_QSTR(MP_QSTR_value);
    init_args[4] = mp_obj_new_int(value);
    mp_call_method_n_kw(1, 1, init_args);
}

static mp_obj_t xserv_call_method(mp_obj_t obj, qstr method, size_t n_args,
                                  mp_obj_t *args) {
    mp_obj_t method_args[5];
    if (n_args > 3) {
        mp_raise_ValueError(MP_ERROR_TEXT("too many driver method arguments"));
    }
    mp_load_method(obj, method, method_args);
    for (size_t i = 0; i < n_args; ++i) {
        method_args[i + 2] = args[i];
    }
    return mp_call_method_n_kw(n_args, 0, method_args);
}

static mp_obj_t xserv_new_fxbuf(mp_int_t width, mp_int_t height) {
    mp_obj_t args[] = {mp_obj_new_int(width), mp_obj_new_int(height)};
    return mp_call_function_n_kw(MP_OBJ_FROM_PTR(&mp_type_fxbuf),
        MP_ARRAY_SIZE(args), 0, args);
}

static void xserv_set_buffers(xserv_obj_t *self, mp_int_t width,
                              mp_int_t height, mp_int_t mode) {
    mp_obj_t render_buf = xserv_new_fxbuf(width, height);
    mp_obj_t display_buf = render_buf;
    mp_buffer_info_t render_raw;
    mp_buffer_info_t display_raw;
    if (altra_fxbuf_get_buffer(render_buf, &render_raw,
            MP_BUFFER_READ | MP_BUFFER_WRITE) != 0) {
        mp_raise_TypeError(MP_ERROR_TEXT("xserv framebuffer is not writable"));
    }
    display_raw = render_raw;
    if (mode != XMODE_TEXT) {
        display_buf = xserv_new_fxbuf(width, height);
        if (altra_fxbuf_get_buffer(display_buf, &display_raw,
                MP_BUFFER_READ | MP_BUFFER_WRITE) != 0) {
            mp_raise_TypeError(MP_ERROR_TEXT("xserv framebuffer is not writable"));
        }
    }
    xserv_state_lock(self);
    self->render_buf = render_buf;
    self->display_buf = display_buf;
    self->render_data = static_cast<const uint8_t *>(render_raw.buf);
    self->display_data = static_cast<const uint8_t *>(display_raw.buf);
    self->frame_length = render_raw.len;
    self->width = width;
    self->height = height;
    self->transfer_pending = false;
    self->transfer_in_progress = false;
    self->transfer_complete = false;
    xserv_state_unlock(self);
}

static void xserv_send_frame(xserv_obj_t *self, const uint8_t *data,
                             size_t length) {
    xserv_spi_lock(self);
    xserv_pin_write(self->cs_pin, 0);
    xserv_pin_write(self->dc_pin, 0);
    const uint8_t memory_write = 0x2c;
    self->spi_transfer(self->spi_base, sizeof(memory_write), &memory_write, nullptr);
    xserv_pin_write(self->dc_pin, 1);
    self->spi_transfer(self->spi_base, length, data, nullptr);
    xserv_pin_write(self->cs_pin, 1);
    xserv_spi_unlock(self);
}

static void xserv_complete_frame(xserv_obj_t *self) {
    xserv_state_lock(self);
    if (self->xmode != XMODE_TEXT) {
        std::swap(self->render_buf, self->display_buf);
        std::swap(self->render_data, self->display_data);
    }
    self->transfer_in_progress = false;
    self->transfer_complete = true;
    xserv_state_unlock(self);
}

#if MICROPY_PY_THREAD
static void *xserv_worker(void *arg) {
    xserv_obj_t *self = static_cast<xserv_obj_t *>(arg);
    for (;;) {
        xserv_state_lock(self);
        bool running = self->running;
        bool pending = self->transfer_pending;
        const uint8_t *frame = self->render_data;
        size_t length = self->frame_length;
        if (running && pending) {
            self->transfer_pending = false;
            self->transfer_in_progress = true;
        }
        xserv_state_unlock(self);

        if (!running) {
            break;
        }
        if (!pending) {
            mp_hal_delay_us(100);
            continue;
        }
        xserv_send_frame(self, frame, length);
        xserv_complete_frame(self);
    }
    xserv_state_lock(self);
    self->worker_running = false;
    xserv_state_unlock(self);
    MP_STATE_VM(altra_xserv_thread_root) = MP_OBJ_NULL;
    return nullptr;
}
#endif

static void xserv_start_worker(xserv_obj_t *self) {
#if MICROPY_PY_THREAD
    xserv_state_lock(self);
    if (self->worker_running) {
        xserv_state_unlock(self);
        return;
    }
    if (MP_STATE_VM(altra_xserv_thread_root) != MP_OBJ_NULL) {
        xserv_state_unlock(self);
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("the xserv worker already owns CPU1"));
    }
    self->running = true;
    self->worker_running = true;
    xserv_state_unlock(self);
    nlr_buf_t nlr;
    if (nlr_push(&nlr) == 0) {
        size_t stack_size = 4096;
        mp_thread_create(xserv_worker, self, &stack_size);
        MP_STATE_VM(altra_xserv_thread_root) = MP_OBJ_FROM_PTR(self);
        nlr_pop();
    } else {
        xserv_state_lock(self);
        self->running = false;
        self->worker_running = false;
        xserv_state_unlock(self);
        nlr_jump(nlr.ret_val);
    }
#else
    self->running = true;
#endif
}

static void xserv_wait_worker(xserv_obj_t *self) {
#if MICROPY_PY_THREAD
    bool waited = false;
    for (;;) {
        xserv_state_lock(self);
        bool worker_running = self->worker_running;
        xserv_state_unlock(self);
        if (!worker_running) {
            break;
        }
        waited = true;
        mp_hal_delay_us(100);
    }
    if (waited) {
        mp_hal_delay_ms(1);
    }
#else
    (void)self;
#endif
}

static void xserv_require_started(xserv_obj_t *self) {
    if (self->width <= 0 || self->height <= 0 || self->render_buf == MP_OBJ_NULL) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("startx must be called first"));
    }
}

static mp_int_t xserv_validate_rotation(mp_obj_t rotation_in) {
    mp_int_t rotation = mp_obj_get_int(rotation_in);
    if (rotation != 0 && rotation != 90 && rotation != 180 && rotation != 270) {
        mp_raise_ValueError(MP_ERROR_TEXT("rotation must be 0, 90, 180 or 270"));
    }
    return rotation;
}

static mp_int_t xserv_validate_mode(mp_obj_t mode_in) {
    mp_int_t mode = mp_obj_get_int(mode_in);
    if (mode < XMODE_NONE || mode > XMODE_GFXP) {
        mp_raise_ValueError(MP_ERROR_TEXT("invalid xserv mode"));
    }
    return mode;
}

static void xserv_transfer_sync(xserv_obj_t *self) {
    xserv_state_lock(self);
    if (self->transfer_pending || self->transfer_in_progress
        || self->transfer_complete) {
        xserv_state_unlock(self);
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("previous frame is not complete"));
    }
    self->transfer_in_progress = true;
    const uint8_t *frame = self->render_data;
    size_t length = self->frame_length;
    xserv_state_unlock(self);
    xserv_send_frame(self, frame, length);
    xserv_complete_frame(self);
}

} // namespace

mp_obj_t altra_xserv_make_new(const mp_obj_type_t *type, size_t n_args,
    size_t n_kw, const mp_obj_t *args) {
    enum {
        ARG_spi, ARG_cs, ARG_dc, ARG_rst, ARG_bkl, ARG_bkl_on,
        ARG_display_type,
    };
    static const mp_arg_t allowed_args[] = {
        {MP_QSTR_spi, MP_ARG_REQUIRED | MP_ARG_OBJ,
            {.u_obj = MP_OBJ_NULL}},
        {MP_QSTR_cs, MP_ARG_REQUIRED | MP_ARG_OBJ,
            {.u_obj = MP_OBJ_NULL}},
        {MP_QSTR_dc, MP_ARG_REQUIRED | MP_ARG_OBJ,
            {.u_obj = MP_OBJ_NULL}},
        {MP_QSTR_rst, MP_ARG_REQUIRED | MP_ARG_OBJ,
            {.u_obj = MP_OBJ_NULL}},
        {MP_QSTR_bkl, MP_ARG_REQUIRED | MP_ARG_OBJ,
            {.u_obj = MP_OBJ_NULL}},
        {MP_QSTR_bkl_on, MP_ARG_REQUIRED | MP_ARG_BOOL,
            {.u_bool = false}},
        {MP_QSTR_display_type, MP_ARG_REQUIRED | MP_ARG_OBJ,
            {.u_obj = MP_OBJ_NULL}},
    };
    mp_arg_val_t values[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all_kw_array(n_args, n_kw, args,
        MP_ARRAY_SIZE(allowed_args), allowed_args, values);
    if (!mp_obj_is_str(values[ARG_display_type].u_obj)) {
        mp_raise_TypeError(MP_ERROR_TEXT("display_type must be a string"));
    }

    xserv_obj_t *self = mp_obj_malloc(xserv_obj_t, type);
    self->spi = values[ARG_spi].u_obj;
    self->cs = values[ARG_cs].u_obj;
    self->dc = values[ARG_dc].u_obj;
    self->rst = values[ARG_rst].u_obj;
    self->bkl = values[ARG_bkl].u_obj;
    self->bkl_on = values[ARG_bkl_on].u_bool;
    self->display_type = values[ARG_display_type].u_obj;
    self->driver = mp_const_none;
    self->render_buf = MP_OBJ_NULL;
    self->display_buf = MP_OBJ_NULL;
    self->spi_base = static_cast<mp_obj_base_t *>(MP_OBJ_TO_PTR(self->spi));
    self->cs_pin = mp_hal_get_pin_obj(self->cs);
    self->dc_pin = mp_hal_get_pin_obj(self->dc);
    self->rst_pin = mp_hal_get_pin_obj(self->rst);
    self->bkl_pin = mp_hal_get_pin_obj(self->bkl);
    self->width = 0;
    self->height = 0;
    self->rotation = 0;
    self->xmode = XMODE_NONE;
    self->render_data = nullptr;
    self->display_data = nullptr;
    self->frame_length = 0;
    self->running = false;
    self->worker_running = false;
    self->transfer_pending = false;
    self->transfer_in_progress = false;
    self->transfer_complete = false;
    self->transaction_active = false;
#if MICROPY_PY_THREAD
    mp_thread_mutex_init(&self->state_mutex);
    mp_thread_mutex_init(&self->spi_mutex);
#endif

    bool is_spi = mp_obj_is_type(self->spi, &machine_spi_type);
#if MICROPY_PY_MACHINE_SOFTSPI
    is_spi = is_spi || mp_obj_is_type(self->spi, &mp_machine_soft_spi_type);
#endif
    if (!is_spi) {
        mp_raise_TypeError(MP_ERROR_TEXT("expected an SPI object"));
    }
    const mp_machine_spi_p_t *spi_protocol =
        static_cast<const mp_machine_spi_p_t *>(
            MP_OBJ_TYPE_GET_SLOT(self->spi_base->type, protocol));
    if (spi_protocol == nullptr || spi_protocol->transfer == nullptr) {
        mp_raise_TypeError(MP_ERROR_TEXT("SPI object does not support transfers"));
    }
    self->spi_transfer = spi_protocol->transfer;

    xserv_pin_init(self->cs, 1);
    xserv_pin_init(self->dc, 0);
    xserv_pin_init(self->rst, 1);
    xserv_pin_init(self->bkl, self->bkl_on ? 0 : 1);
    xserv_pin_write(self->rst_pin, 0);
    mp_hal_delay_ms(50);
    xserv_pin_write(self->rst_pin, 1);
    mp_hal_delay_ms(50);
    return MP_OBJ_FROM_PTR(self);
}

mp_obj_t altra_xserv_startx(size_t n_args, const mp_obj_t *pos_args,
    mp_map_t *kw_args) {
    static const mp_arg_t allowed_args[] = {
        {MP_QSTR_rotation, MP_ARG_INT, {.u_int = 0}},
        {MP_QSTR_xmode, MP_ARG_INT, {.u_int = XMODE_TEXT}},
    };
    mp_arg_val_t values[MP_ARRAY_SIZE(allowed_args)];
    mp_arg_parse_all(n_args - 1, pos_args + 1, kw_args,
        MP_ARRAY_SIZE(allowed_args), allowed_args, values);
    xserv_obj_t *self = xserv_from_obj(pos_args[0]);
    xserv_state_lock(self);
    bool worker_running = self->worker_running;
    bool running = self->running;
    xserv_state_unlock(self);
    if (running) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("xserv is already running"));
    }
    if (worker_running) {
        xserv_wait_worker(self);
    }

    mp_int_t rotation = xserv_validate_rotation(
        mp_obj_new_int(values[0].u_int));
    mp_int_t mode = xserv_validate_mode(mp_obj_new_int(values[1].u_int));
    const char *display_type = mp_obj_str_get_str(self->display_type);
    char module_name[128];
    int module_name_len = snprintf(module_name, sizeof(module_name),
        "ALTRAassets.drivers.%s", display_type);
    if (module_name_len < 0
        || static_cast<size_t>(module_name_len) >= sizeof(module_name)) {
        mp_raise_ValueError(MP_ERROR_TEXT("display type name is too long"));
    }
    mp_obj_t module = mp_import_name(qstr_from_str(module_name), MP_OBJ_NULL,
        MP_OBJ_NEW_SMALL_INT(0));
    mp_obj_t driver_type = mp_load_attr(module, qstr_from_str(display_type));
    self->driver = mp_call_function_1(driver_type, MP_OBJ_FROM_PTR(self));
    self->rotation = rotation;
    mp_obj_t init_args[] = {mp_obj_new_int(rotation)};
    xserv_call_method(self->driver, MP_QSTR_init_display, 1, init_args);
    mp_int_t width = mp_obj_get_int(mp_load_attr(self->driver, MP_QSTR_width));
    mp_int_t height = mp_obj_get_int(mp_load_attr(self->driver, MP_QSTR_height));
    if (width <= 0 || height <= 0 || width > UINT16_MAX || height > UINT16_MAX) {
        mp_raise_ValueError(MP_ERROR_TEXT("display dimensions must be in range 1..65535"));
    }
    xserv_set_buffers(self, width, height, mode);
    self->xmode = mode;
    if (mode == XMODE_TEXT) {
        self->running = true;
    } else if (mode != XMODE_NONE) {
        xserv_start_worker(self);
    }
    return mp_const_none;
}

mp_obj_t altra_xserv_get_renderbuf(mp_obj_t self_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    xserv_require_started(self);
    xserv_state_lock(self);
    if (self->transfer_pending || self->transfer_in_progress) {
        xserv_state_unlock(self);
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("wait for the previous frame transfer"));
    }
    mp_obj_t render_buf = self->render_buf;
    xserv_state_unlock(self);
    return render_buf;
}

mp_obj_t altra_xserv_await_transfer(mp_obj_t self_in, mp_obj_t timeout_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    mp_int_t timeout = mp_obj_get_int(timeout_in);
    if (timeout < 0) {
        mp_raise_ValueError(MP_ERROR_TEXT("timeout must be non-negative"));
    }
    xserv_require_started(self);
    mp_uint_t start = mp_hal_ticks_ms();
    for (;;) {
        xserv_state_lock(self);
        if (self->transfer_complete) {
            self->transfer_complete = false;
            mp_obj_t render_buf = self->render_buf;
            xserv_state_unlock(self);
            return render_buf;
        }
        bool running = self->running;
        xserv_state_unlock(self);
        if (!running || timeout == 0
            || mp_hal_ticks_ms() - start >= static_cast<mp_uint_t>(timeout)) {
            return mp_const_none;
        }
        mp_hal_delay_us(100);
    }
}

mp_obj_t altra_xserv_is_new_frame(mp_obj_t self_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    xserv_require_started(self);
    if (self->xmode == XMODE_NONE) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("xserv is not running"));
    }
    if (self->xmode == XMODE_TEXT) {
        xserv_transfer_sync(self);
    } else {
#if MICROPY_PY_THREAD
        xserv_state_lock(self);
        if (self->transfer_pending || self->transfer_in_progress
            || self->transfer_complete) {
            xserv_state_unlock(self);
            mp_raise_msg(&mp_type_RuntimeError,
                MP_ERROR_TEXT("previous frame is not complete"));
        }
        self->transfer_pending = true;
        xserv_state_unlock(self);
#else
        xserv_transfer_sync(self);
#endif
    }
    return mp_const_none;
}

mp_obj_t altra_xserv_write_data(mp_obj_t self_in, mp_obj_t data_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    mp_buffer_info_t data;
    mp_get_buffer_raise(data_in, &data, MP_BUFFER_READ);
    bool own_transaction = !self->transaction_active;
    if (own_transaction) {
        xserv_spi_lock(self);
        xserv_pin_write(self->cs_pin, 0);
    }
    xserv_pin_write(self->dc_pin, 1);
    if (data.len != 0) {
        self->spi_transfer(self->spi_base, data.len,
            static_cast<const uint8_t *>(data.buf), nullptr);
    }
    if (own_transaction) {
        xserv_pin_write(self->cs_pin, 1);
        xserv_spi_unlock(self);
    }
    return mp_const_none;
}

mp_obj_t altra_xserv_write_command(size_t n_args, const mp_obj_t *args) {
    xserv_obj_t *self = xserv_from_obj(args[0]);
    uint8_t bytes[30];
    mp_int_t command = mp_obj_get_int(args[1]);
    if (command < 0 || command > UINT8_MAX) {
        mp_raise_ValueError(MP_ERROR_TEXT("command must be a byte"));
    }
    for (size_t i = 2; i < n_args; ++i) {
        mp_int_t value = mp_obj_get_int(args[i]);
        if (value < 0 || value > UINT8_MAX) {
            mp_raise_ValueError(MP_ERROR_TEXT("command arguments must be bytes"));
        }
        bytes[i - 2] = static_cast<uint8_t>(value);
    }
    bool own_transaction = !self->transaction_active;
    if (own_transaction) {
        xserv_spi_lock(self);
        xserv_pin_write(self->cs_pin, 0);
    }
    xserv_pin_write(self->dc_pin, 0);
    const uint8_t command_byte = static_cast<uint8_t>(command);
    self->spi_transfer(self->spi_base, sizeof(command_byte), &command_byte, nullptr);
    if (n_args > 2) {
        xserv_pin_write(self->dc_pin, 1);
        self->spi_transfer(self->spi_base, n_args - 2, bytes, nullptr);
    }
    if (own_transaction) {
        xserv_pin_write(self->cs_pin, 1);
        xserv_spi_unlock(self);
    }
    return mp_const_none;
}

mp_obj_t altra_xserv_begin_transaction(mp_obj_t self_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    if (self->transaction_active) {
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("SPI transaction is already active"));
    }
    xserv_spi_lock(self);
    self->transaction_active = true;
    xserv_pin_write(self->cs_pin, 0);
    return mp_const_none;
}

mp_obj_t altra_xserv_end_transaction(mp_obj_t self_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    if (!self->transaction_active) {
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("SPI transaction is not active"));
    }
    xserv_pin_write(self->cs_pin, 1);
    self->transaction_active = false;
    xserv_spi_unlock(self);
    return mp_const_none;
}

mp_obj_t altra_xserv_backlight(mp_obj_t self_in, mp_obj_t on_off_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    if (self->driver == mp_const_none) {
        mp_raise_msg(&mp_type_RuntimeError, MP_ERROR_TEXT("startx must be called first"));
    }
    mp_obj_t args[] = {mp_obj_new_bool(mp_obj_is_true(on_off_in))};
    return xserv_call_method(self->driver, MP_QSTR_backlight, 1, args);
}

mp_obj_t altra_xserv_backlight_on(mp_obj_t self_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    xserv_pin_write(self->bkl_pin, self->bkl_on);
    return mp_const_none;
}

mp_obj_t altra_xserv_backlight_off(mp_obj_t self_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    xserv_pin_write(self->bkl_pin, !self->bkl_on);
    return mp_const_none;
}

mp_obj_t altra_xserv_reset(mp_obj_t self_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
#if MICROPY_PY_THREAD
    xserv_state_lock(self);
    self->running = false;
    xserv_state_unlock(self);
    xserv_wait_worker(self);
#else
    self->running = false;
#endif
    if (self->transaction_active) {
        xserv_pin_write(self->cs_pin, 1);
        self->transaction_active = false;
        xserv_spi_unlock(self);
    }
    self->xmode = XMODE_NONE;
    self->width = 0;
    self->height = 0;
    self->driver = mp_const_none;
    self->render_buf = MP_OBJ_NULL;
    self->display_buf = MP_OBJ_NULL;
    self->render_data = nullptr;
    self->display_data = nullptr;
    self->frame_length = 0;
    self->transfer_pending = false;
    self->transfer_in_progress = false;
    self->transfer_complete = false;
    xserv_pin_write(self->rst_pin, 0);
    mp_hal_delay_ms(50);
    xserv_pin_write(self->rst_pin, 1);
    mp_hal_delay_ms(50);
    return mp_const_none;
}

mp_obj_t altra_xserv_set_rotation(mp_obj_t self_in, mp_obj_t rotation_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    xserv_require_started(self);
    mp_int_t rotation = xserv_validate_rotation(rotation_in);
    xserv_state_lock(self);
    bool busy = self->transfer_pending || self->transfer_in_progress;
    xserv_state_unlock(self);
    if (busy) {
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("wait for the frame transfer before rotating"));
    }
    mp_obj_t args[] = {mp_obj_new_int(rotation)};
    xserv_call_method(self->driver, MP_QSTR_set_rotation, 1, args);
    mp_int_t width = mp_obj_get_int(mp_load_attr(self->driver, MP_QSTR_width));
    mp_int_t height = mp_obj_get_int(mp_load_attr(self->driver, MP_QSTR_height));
    if (width <= 0 || height <= 0 || width > UINT16_MAX || height > UINT16_MAX) {
        mp_raise_ValueError(MP_ERROR_TEXT("display dimensions must be in range 1..65535"));
    }
    self->rotation = rotation;
    xserv_set_buffers(self, width, height, self->xmode);
    return mp_const_none;
}

mp_obj_t altra_xserv_dump_to_file(mp_obj_t self_in, mp_obj_t filename_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    xserv_require_started(self);
    mp_obj_t args[] = {filename_in};
    xserv_state_lock(self);
    mp_obj_t display_buf = self->display_buf;
    xserv_state_unlock(self);
    return xserv_call_method(display_buf, MP_QSTR_save, 1, args);
}

mp_obj_t altra_xserv_get_display_type(mp_obj_t self_in) {
    return xserv_from_obj(self_in)->display_type;
}

mp_obj_t altra_xserv_get_width(mp_obj_t self_in) {
    return mp_obj_new_int(xserv_from_obj(self_in)->width);
}

mp_obj_t altra_xserv_get_height(mp_obj_t self_in) {
    return mp_obj_new_int(xserv_from_obj(self_in)->height);
}

mp_obj_t altra_xserv_get_rotation(mp_obj_t self_in) {
    return mp_obj_new_int(xserv_from_obj(self_in)->rotation);
}

mp_obj_t altra_xserv_get_xmode(mp_obj_t self_in) {
    return mp_obj_new_int(xserv_from_obj(self_in)->xmode);
}

mp_obj_t altra_xserv_set_xmode(mp_obj_t self_in, mp_obj_t value_in) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    mp_int_t mode = xserv_validate_mode(value_in);
    if (mode == self->xmode) {
        return mp_const_none;
    }

    if (mode != XMODE_NONE) {
        xserv_require_started(self);
    }
    xserv_state_lock(self);
    bool busy = self->transfer_pending || self->transfer_in_progress
        || self->transfer_complete;
    bool worker_running = self->worker_running;
    if (!busy) {
        self->running = false;
    }
    xserv_state_unlock(self);
    if (busy) {
        mp_raise_msg(&mp_type_RuntimeError,
            MP_ERROR_TEXT("wait for the frame transfer before changing modes"));
    }
    if (worker_running) {
        xserv_wait_worker(self);
    }

    if (mode != XMODE_NONE) {
        bool single_buffer = self->render_buf == self->display_buf;
        if ((mode == XMODE_TEXT) != single_buffer) {
            xserv_set_buffers(self, self->width, self->height, mode);
        }
    }
    self->xmode = mode;
    if (mode == XMODE_TEXT) {
        self->running = true;
    } else if (mode != XMODE_NONE) {
        xserv_start_worker(self);
    }
    return mp_const_none;
}

mp_obj_t altra_xserv_switch_mode(mp_obj_t self_in, mp_obj_t mode_in) {
    return altra_xserv_set_xmode(self_in, mode_in);
}

void altra_xserv_attr(mp_obj_t self_in, qstr attr, mp_obj_t *dest) {
    xserv_obj_t *self = xserv_from_obj(self_in);
    if (dest[0] == MP_OBJ_NULL) {
        if (attr == MP_QSTR_display_type) {
            dest[0] = self->display_type;
        } else if (attr == MP_QSTR_width) {
            dest[0] = mp_obj_new_int(self->width);
        } else if (attr == MP_QSTR_height) {
            dest[0] = mp_obj_new_int(self->height);
        } else if (attr == MP_QSTR_rotation) {
            dest[0] = mp_obj_new_int(self->rotation);
        } else if (attr == MP_QSTR_xmode) {
            dest[0] = mp_obj_new_int(self->xmode);
        } else {
            dest[1] = MP_OBJ_SENTINEL;
        }
    } else if (dest[1] != MP_OBJ_NULL) {
        if (attr == MP_QSTR_xmode) {
            altra_xserv_set_xmode(self_in, dest[1]);
            dest[0] = MP_OBJ_NULL;
        } else {
            dest[1] = MP_OBJ_SENTINEL;
        }
    }
}
