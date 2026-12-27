#ifndef BLOOD_GL_SHIM_H
#define BLOOD_GL_SHIM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int32_t gl_shim_init(void);
void    gl_shim_set_mode(int32_t mode);
void    gl_shim_shutdown(void);
int32_t gl_shim_is_hw(void);

int32_t gl_shim_create_context(uint32_t ctx_id);
void    gl_shim_destroy_context(uint32_t ctx_id);
int32_t gl_shim_create_color_buffer(uint32_t cb_id, uint32_t width, uint32_t height, uint32_t internal_fmt);
void    gl_shim_destroy_color_buffer(uint32_t cb_id);
void    gl_shim_bind_window_cb(uint32_t surf_id, uint32_t cb_id);
void    gl_shim_flush_window_cb(uint32_t ctx_id, uint32_t surf_id);
int32_t gl_shim_make_current(uint32_t ctx_id, uint32_t draw_surf, uint32_t read_surf);
int32_t gl_shim_bind_cb_texture(uint32_t ctx_id, uint32_t cb_id);
int32_t gl_shim_bind_cb_renderbuffer(uint32_t ctx_id, uint32_t cb_id);
int32_t gl_shim_update_color_buffer(
    uint32_t cb_id, uint32_t x, uint32_t y, uint32_t w, uint32_t h,
    uint32_t fmt, uint32_t typ, const uint8_t* pixels, uint32_t len
);
int32_t gl_shim_read_color_buffer(uint32_t cb_id, uint8_t* dst_rgba, uint32_t dst_len);
int32_t gl_shim_compose(const uint8_t* buf, uint32_t len);

/* Direct presentation onto a Win32 window (HWND); see gl_shim.c. */
void    gl_shim_attach_window(uint64_t hwnd);
void    gl_shim_release_thread(void);
int32_t gl_shim_present_cb(uint32_t cb_id);

/* GL state command journal for VM snapshot save/restore. */
void    gl_shim_journal_enable(int32_t enable);
int32_t gl_shim_save_journal(const char* path);
int32_t gl_shim_load_journal(const char* path);

/* Execute a single Goldfish GLESv2/v3 emugen packet.
 * Returns reply byte length (>= 0), or -1 if opcode is unhandled. */
int32_t gl_shim_exec_packet(
    uint32_t ctx_id,
    uint32_t op,
    const uint8_t* args,
    uint32_t args_len,
    uint8_t* out_buf,
    uint32_t out_cap
);

#ifdef __cplusplus
}
#endif

#endif
