#include "win_display.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>

#define EVT_RING_CAP 128

typedef struct WinDispState {
    HWND hwnd;
    uint32_t width;
    uint32_t height;
    int open;
    int mouse_down;
    WinDispEvent ring[EVT_RING_CAP];
    uint32_t head;
    uint32_t tail;
} WinDispState;

static void push_evt(WinDispState* st, uint32_t kind, uint32_t key_code, int32_t x, int32_t y) {
    if (!st) return;
    uint32_t next = (st->head + 1u) % EVT_RING_CAP;
    if (next == st->tail) return; // drop when full
    st->ring[st->head].kind = kind;
    st->ring[st->head].key_code = key_code;
    st->ring[st->head].x = x;
    st->ring[st->head].y = y;
    st->head = next;
}

static void map_coords(WinDispState* st, LPARAM lparam, int32_t* out_x, int32_t* out_y) {
    int32_t raw_x = (int32_t)(short)LOWORD(lparam);
    int32_t raw_y = (int32_t)(short)HIWORD(lparam);
    RECT rc;
    GetClientRect(st->hwnd, &rc);
    int32_t cw = (int32_t)(rc.right - rc.left);
    int32_t ch = (int32_t)(rc.bottom - rc.top);
    if (cw > 0 && ch > 0) {
        *out_x = (raw_x * (int32_t)st->width) / cw;
        *out_y = (raw_y * (int32_t)st->height) / ch;
    } else {
        *out_x = raw_x;
        *out_y = raw_y;
    }
    if (*out_x < 0) *out_x = 0;
    if (*out_y < 0) *out_y = 0;
    if (*out_x >= (int32_t)st->width) *out_x = (int32_t)st->width - 1;
    if (*out_y >= (int32_t)st->height) *out_y = (int32_t)st->height - 1;
}

static LRESULT CALLBACK disp_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    WinDispState* st = (WinDispState*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCTA* cs = (CREATESTRUCTA*)lparam;
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
            return 0;
        }
        case WM_CLOSE:
            if (st) {
                st->open = 0;
                push_evt(st, WIN_DISP_EVT_QUIT, 0, 0, 0);
            }
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (st) st->open = 0;
            return 0;
        case WM_LBUTTONDOWN:
            if (st) {
                int32_t x = 0, y = 0;
                map_coords(st, lparam, &x, &y);
                st->mouse_down = 1;
                SetCapture(hwnd);
                push_evt(st, WIN_DISP_EVT_TOUCH_DOWN, 0, x, y);
            }
            return 0;
        case WM_MOUSEMOVE:
            if (st && st->mouse_down) {
                int32_t x = 0, y = 0;
                map_coords(st, lparam, &x, &y);
                push_evt(st, WIN_DISP_EVT_TOUCH_MOVE, 0, x, y);
            }
            return 0;
        case WM_LBUTTONUP:
            if (st) {
                int32_t x = 0, y = 0;
                map_coords(st, lparam, &x, &y);
                st->mouse_down = 0;
                ReleaseCapture();
                push_evt(st, WIN_DISP_EVT_TOUCH_UP, 0, x, y);
            }
            return 0;
        case WM_PAINT:
            ValidateRect(hwnd, NULL);
            return 0;
        case WM_RBUTTONDOWN:
            if (st) push_evt(st, WIN_DISP_EVT_KEY_DOWN, VK_ESCAPE, 0, 0);
            return 0;
        case WM_RBUTTONUP:
            if (st) push_evt(st, WIN_DISP_EVT_KEY_UP, VK_ESCAPE, 0, 0);
            return 0;
        case WM_KEYDOWN:
            if (st) push_evt(st, WIN_DISP_EVT_KEY_DOWN, (uint32_t)wparam, 0, 0);
            return 0;
        case WM_KEYUP:
            if (st) push_evt(st, WIN_DISP_EVT_KEY_UP, (uint32_t)wparam, 0, 0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wparam, lparam);
    }
}

static int g_cls_registered = 0;

uint64_t win_disp_open(const char* title, uint32_t width, uint32_t height) {
    /* Ensure 1:1 physical pixels on high-DPI Windows displays (prevents cropping & offset clicks). */
    SetProcessDPIAware();
    HINSTANCE hinst = GetModuleHandleA(NULL);
    const char* cls_name = "BloodAndroidEmuDisplay";
    if (!g_cls_registered) {
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = disp_wndproc;
        wc.hInstance = hinst;
        wc.lpszClassName = cls_name;
        wc.style = CS_OWNDC; /* stable DC for the direct WGL swapchain */
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = NULL; /* no GDI erase flicker under GL */
        RegisterClassA(&wc);
        g_cls_registered = 1;
    }

    WinDispState* st = (WinDispState*)calloc(1, sizeof(WinDispState));
    if (!st) return 0;
    st->width = width;
    st->height = height;
    st->open = 1;

    RECT rc = { 0, 0, (LONG)width, (LONG)height };
    DWORD style = WS_OVERLAPPEDWINDOW & ~(WS_MAXIMIZEBOX);
    AdjustWindowRect(&rc, style, FALSE);

    const char* win_title = (title && title[0]) ? title : "Blood Android Emulator";
    st->hwnd = CreateWindowExA(
        0,
        cls_name,
        win_title,
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        NULL,
        NULL,
        hinst,
        st
    );
    if (!st->hwnd) {
        free(st);
        return 0;
    }
    ShowWindow(st->hwnd, SW_SHOW);
    UpdateWindow(st->hwnd);
    return (uint64_t)(uintptr_t)st;
}

uint64_t win_disp_hwnd(uint64_t handle) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    return (st && st->hwnd) ? (uint64_t)(uintptr_t)st->hwnd : 0;
}

void win_disp_present(uint64_t handle, const uint32_t* pixels, uint32_t width, uint32_t height) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st || !st->open || !st->hwnd || !pixels || width == 0 || height == 0) return;

    HDC hdc = GetDC(st->hwnd);
    if (!hdc) return;

    RECT rc;
    GetClientRect(st->hwnd, &rc);
    int32_t dw = (int32_t)(rc.right - rc.left);
    int32_t dh = (int32_t)(rc.bottom - rc.top);

    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = (LONG)width;
    bmi.bmiHeader.biHeight = -((LONG)height); // top-down DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    SetStretchBltMode(hdc, COLORONCOLOR);
    StretchDIBits(
        hdc,
        0, 0, dw, dh,
        0, 0, (int)width, (int)height,
        pixels,
        &bmi,
        DIB_RGB_COLORS,
        SRCCOPY
    );
    ReleaseDC(st->hwnd, hdc);
}

int32_t win_disp_poll_event(uint64_t handle, WinDispEvent* out_evt) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st || !out_evt) return 0;

    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    if (st->tail == st->head) {
        return 0;
    }
    *out_evt = st->ring[st->tail];
    st->tail = (st->tail + 1u) % EVT_RING_CAP;
    return 1;
}

int32_t win_disp_is_open(uint64_t handle) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st) return 0;
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return st->open ? 1 : 0;
}

void win_disp_sleep_ms(uint32_t ms) {
    Sleep(ms);
}

void win_disp_close(uint64_t handle) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st) return;
    if (st->hwnd) {
        DestroyWindow(st->hwnd);
        st->hwnd = NULL;
    }
    st->open = 0;
    free(st);
}
