#ifndef WIN_DISPLAY_H
#define WIN_DISPLAY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WIN_DISP_EVT_NONE       0u
#define WIN_DISP_EVT_QUIT       1u
#define WIN_DISP_EVT_TOUCH_DOWN 2u
#define WIN_DISP_EVT_TOUCH_MOVE 3u
#define WIN_DISP_EVT_TOUCH_UP   4u
#define WIN_DISP_EVT_KEY_DOWN   5u
#define WIN_DISP_EVT_KEY_UP     6u

typedef struct WinDispEvent {
    uint32_t kind;
    uint32_t key_code;
    int32_t x;
    int32_t y;
} WinDispEvent;

uint64_t win_disp_open(const char* title, uint32_t width, uint32_t height);
uint64_t win_disp_hwnd(uint64_t handle);
void win_disp_present(uint64_t handle, const uint32_t* pixels, uint32_t width, uint32_t height);
int32_t win_disp_poll_event(uint64_t handle, WinDispEvent* out_evt);
int32_t win_disp_is_open(uint64_t handle);
void win_disp_sleep_ms(uint32_t ms);
void win_disp_close(uint64_t handle);

#ifdef __cplusplus
}
#endif

#endif
