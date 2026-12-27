#include "win_display.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EVT_RING_CAP 128

#define VK_RECENTS_SYNTH 0xF001u

/* Rail button indices */
#define RAIL_BTN_COUNT 8
#define BTN_PWR   0
#define BTN_VOLUP 1
#define BTN_VOLDN 2
#define BTN_BACK  3
#define BTN_HOME  4
#define BTN_APP   5
#define BTN_SHOT  6
#define BTN_SET   7

/* Phone bezel layout metrics (client-area pixels) */
#define FRAME_PAD        14
#define PHONE_SIDE_BEZEL 10
#define PHONE_TOP_BEZEL  34
#define PHONE_BOT_BEZEL  28
#define RAIL_GAP         12
#define RAIL_WIDTH       52
#define RAIL_BTN_SIZE    44
#define RAIL_BTN_PAD     4
#define RAIL_BTN_STEP    48

/* Settings dialog control IDs */
#define IDC_CFG_CPUS     1001
#define IDC_CFG_RAM      1002
#define IDC_CFG_DISK     1003
#define IDC_CFG_RES      1004
#define IDC_CFG_SKIN     1005
#define IDC_CFG_GPU      1006
#define IDC_CFG_ADB      1007
#define IDC_CFG_MMAP     1008
#define IDC_CFG_PERSIST  1009
#define IDC_CFG_VERBOSE  1010
#define IDC_CFG_SAVE     1011
#define IDC_CFG_CANCEL   1012

typedef HRESULT (WINAPI *PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);

typedef struct WinDispState {
    HWND hwnd;           /* outer frame HWND (or screen HWND in frameless mode) */
    HWND screen_hwnd;    /* child WGL/GDI display HWND (same as hwnd in frameless mode) */
    HWND settings_hwnd;  /* modeless Win32 Settings window */
    uint32_t width;      /* logical Android framebuffer width */
    uint32_t height;     /* logical Android framebuffer height */
    int32_t disp_w;      /* physical display viewport width on host */
    int32_t disp_h;      /* physical display viewport height on host */
    int32_t screen_x;    /* child screen offset inside outer frame */
    int32_t screen_y;
    int32_t phone_x;     /* phone chassis rect inside outer frame */
    int32_t phone_y;
    int32_t phone_w;
    int32_t phone_h;
    int32_t rail_x;      /* side control rail rect */
    int32_t rail_y;
    int32_t rail_w;
    int32_t rail_h;
    uint32_t skin_mode;
    int open;
    int mouse_down;
    int hover_btn;
    int pressed_btn;
    int tracking_mouse;
    HFONT ui_font;
    HFONT rail_font;
    HFONT rail_icon_font;
    WinDispSettings settings;
    int has_settings;
    WinDispEvent ring[EVT_RING_CAP];
    uint32_t head;
    uint32_t tail;
} WinDispState;

static void push_evt(WinDispState* st, uint32_t kind, uint32_t key_code, int32_t x, int32_t y) {
    if (!st) return;
    uint32_t next = (st->head + 1u) % EVT_RING_CAP;
    if (next == st->tail) return;
    st->ring[st->head].kind = kind;
    st->ring[st->head].key_code = key_code;
    st->ring[st->head].x = x;
    st->ring[st->head].y = y;
    st->head = next;
}

static void enable_dark_titlebar(HWND hwnd) {
    HMODULE dwm = LoadLibraryA("dwmapi.dll");
    if (!dwm) return;
    PFN_DwmSetWindowAttribute fn =
        (PFN_DwmSetWindowAttribute)GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (fn) {
        BOOL dark = TRUE;
        fn(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
    }
    FreeLibrary(dwm);
}

static void map_coords(WinDispState* st, HWND target_hwnd, LPARAM lparam, int32_t* out_x, int32_t* out_y) {
    int32_t raw_x = (int32_t)(short)LOWORD(lparam);
    int32_t raw_y = (int32_t)(short)HIWORD(lparam);
    RECT rc;
    GetClientRect(target_hwnd, &rc);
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

static void rail_btn_rect(const WinDispState* st, int idx, RECT* out) {
    int32_t bx = st->rail_x + RAIL_BTN_PAD;
    int32_t by = st->rail_y + 8 + idx * RAIL_BTN_STEP;
    out->left = bx;
    out->top = by;
    out->right = bx + RAIL_BTN_SIZE;
    out->bottom = by + RAIL_BTN_SIZE;
}

static int hit_rail_btn(const WinDispState* st, int32_t mx, int32_t my) {
    if (!st || st->skin_mode != WIN_DISP_SKIN_PHONE) return -1;
    for (int i = 0; i < RAIL_BTN_COUNT; ++i) {
        RECT r;
        rail_btn_rect(st, i, &r);
        if (mx >= r.left && mx < r.right && my >= r.top && my < r.bottom) {
            return i;
        }
    }
    return -1;
}

static uint32_t rail_btn_vk(int idx) {
    switch (idx) {
    case BTN_PWR:   return VK_END;
    case BTN_VOLUP: return VK_VOLUME_UP;
    case BTN_VOLDN: return VK_VOLUME_DOWN;
    case BTN_BACK:  return VK_ESCAPE;
    case BTN_HOME:  return VK_HOME;
    case BTN_APP:   return VK_RECENTS_SYNTH;
    default:        return 0;
    }
}

static void ensure_fonts(WinDispState* st) {
    if (!st->ui_font) {
        st->ui_font = CreateFontA(
            -13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI"
        );
    }
    if (!st->rail_font) {
        st->rail_font = CreateFontA(
            -9, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI"
        );
    }
    if (!st->rail_icon_font) {
        st->rail_icon_font = CreateFontA(
            -14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI Symbol"
        );
    }
}

static void fill_round_rect(HDC hdc, int l, int t, int r, int b, int rx, int ry, COLORREF fill, COLORREF border, int border_w) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, border_w, border);
    HGDIOBJ old_br = SelectObject(hdc, br);
    HGDIOBJ old_pen = SelectObject(hdc, pen);
    RoundRect(hdc, l, t, r, b, rx, ry);
    SelectObject(hdc, old_br);
    SelectObject(hdc, old_pen);
    DeleteObject(br);
    DeleteObject(pen);
}

static void paint_phone_frame(WinDispState* st, HDC screen_dc) {
    RECT rc;
    GetClientRect(st->hwnd, &rc);
    int cw = rc.right - rc.left;
    int ch = rc.bottom - rc.top;
    if (cw <= 0 || ch <= 0) return;

    ensure_fonts(st);

    /* Offscreen double buffer for crisp, flicker-free rendering */
    HDC hdc = CreateCompatibleDC(screen_dc);
    HBITMAP bmp = CreateCompatibleBitmap(screen_dc, cw, ch);
    HGDIOBJ old_bmp = SelectObject(hdc, bmp);

    /* Outer window backdrop */
    HBRUSH bg_br = CreateSolidBrush(RGB(15, 18, 24));
    FillRect(hdc, &rc, bg_br);
    DeleteObject(bg_br);

    /* Side physical button nubs protruding from right edge of smartphone chassis */
    int nub_x = st->phone_x + st->phone_w - 2;
    fill_round_rect(hdc, nub_x, st->phone_y + 115, nub_x + 6, st->phone_y + 165, 4, 4, RGB(68, 76, 94), RGB(90, 99, 120), 1); /* Power */
    fill_round_rect(hdc, nub_x, st->phone_y + 185, nub_x + 6, st->phone_y + 265, 4, 4, RGB(68, 76, 94), RGB(90, 99, 120), 1); /* Volume */

    /* Soft drop shadow edge around phone chassis */
    fill_round_rect(hdc,
                    st->phone_x - 2, st->phone_y + 2,
                    st->phone_x + st->phone_w + 2, st->phone_y + st->phone_h + 4,
                    40, 40, RGB(7, 9, 13), RGB(7, 9, 13), 1);

    /* Metallic titanium/graphite phone chassis */
    fill_round_rect(hdc,
                    st->phone_x, st->phone_y,
                    st->phone_x + st->phone_w, st->phone_y + st->phone_h,
                    36, 36, RGB(30, 34, 43), RGB(66, 74, 92), 2);

    /* Inner dark glass face */
    fill_round_rect(hdc,
                    st->phone_x + 4, st->phone_y + 4,
                    st->phone_x + st->phone_w - 4, st->phone_y + st->phone_h - 4,
                    30, 30, RGB(11, 13, 17), RGB(22, 26, 34), 1);

    /* Top earpiece speaker slot */
    int mid_x = st->phone_x + st->phone_w / 2;
    fill_round_rect(hdc,
                    mid_x - 28, st->phone_y + 12,
                    mid_x + 28, st->phone_y + 16,
                    4, 4, RGB(42, 48, 60), RGB(54, 62, 76), 1);

    /* Front selfie camera punch-hole lens */
    {
        HBRUSH cam_br = CreateSolidBrush(RGB(18, 22, 32));
        HPEN cam_pen = CreatePen(PS_SOLID, 1, RGB(54, 66, 92));
        HGDIOBJ ob = SelectObject(hdc, cam_br);
        HGDIOBJ op = SelectObject(hdc, cam_pen);
        Ellipse(hdc, mid_x - 6, st->phone_y + 21, mid_x + 6, st->phone_y + 33);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(cam_br);
        DeleteObject(cam_pen);

        HBRUSH lens_br = CreateSolidBrush(RGB(36, 68, 128));
        HPEN lens_pen = CreatePen(PS_SOLID, 1, RGB(36, 68, 128));
        ob = SelectObject(hdc, lens_br);
        op = SelectObject(hdc, lens_pen);
        Ellipse(hdc, mid_x - 2, st->phone_y + 25, mid_x + 2, st->phone_y + 29);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(lens_br);
        DeleteObject(lens_pen);
    }

    /* Subtle rim directly around screen glass */
    {
        HBRUSH null_br = (HBRUSH)GetStockObject(NULL_BRUSH);
        HPEN rim_pen = CreatePen(PS_SOLID, 1, RGB(38, 44, 56));
        HGDIOBJ ob = SelectObject(hdc, null_br);
        HGDIOBJ op = SelectObject(hdc, rim_pen);
        Rectangle(hdc, st->screen_x - 1, st->screen_y - 1, st->screen_x + st->disp_w + 1, st->screen_y + st->disp_h + 1);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(rim_pen);
    }

    /* Bottom chin gesture bar pill */
    fill_round_rect(hdc,
                    mid_x - 42, st->phone_y + st->phone_h - 16,
                    mid_x + 42, st->phone_y + st->phone_h - 11,
                    5, 5, RGB(72, 80, 96), RGB(72, 80, 96), 1);

    /* Right-side slim control rail card */
    fill_round_rect(hdc,
                    st->rail_x, st->rail_y,
                    st->rail_x + st->rail_w, st->rail_y + st->rail_h,
                    16, 16, RGB(24, 28, 36), RGB(46, 54, 70), 1);

    static const char* k_labels[RAIL_BTN_COUNT] = {
        "PWR", "VOL+", "VOL-", "BACK", "HOME", "APP", "SHOT", "SET"
    };
    static const char* k_icons[RAIL_BTN_COUNT] = {
        "O", "+", "-", "<", "^", "=", "#", "*"
    };

    SetBkMode(hdc, TRANSPARENT);
    for (int i = 0; i < RAIL_BTN_COUNT; ++i) {
        RECT br;
        rail_btn_rect(st, i, &br);
        int is_hover = (st->hover_btn == i);
        int is_press = (st->pressed_btn == i);
        int is_settings = (i == BTN_SET);

        COLORREF fill = is_press ? RGB(53, 64, 85) :
                        is_hover ? RGB(39, 46, 61) :
                        is_settings ? RGB(28, 46, 40) : RGB(30, 35, 45);
        COLORREF border = is_settings ? (is_hover ? RGB(61, 220, 132) : RGB(46, 150, 96)) :
                          is_hover ? RGB(88, 102, 128) : RGB(44, 52, 66);
        COLORREF fg = is_settings ? RGB(61, 220, 132) :
                      is_hover ? RGB(238, 243, 250) : RGB(188, 198, 214);

        fill_round_rect(hdc, br.left, br.top, br.right, br.bottom, 10, 10, fill, border, 1);

        RECT ir = br;
        ir.top += 4;
        ir.bottom = br.top + 25;
        SetTextColor(hdc, fg);
        HGDIOBJ of = SelectObject(hdc, st->rail_icon_font ? st->rail_icon_font : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
        DrawTextA(hdc, k_icons[i], -1, &ir, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        RECT lr = br;
        lr.top = br.top + 24;
        lr.bottom = br.bottom - 3;
        SelectObject(hdc, st->rail_font ? st->rail_font : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
        SetTextColor(hdc, is_settings ? RGB(110, 232, 165) : RGB(148, 160, 180));
        DrawTextA(hdc, k_labels[i], -1, &lr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, of);
    }

    BitBlt(screen_dc, 0, 0, cw, ch, hdc, 0, 0, SRCCOPY);
    SelectObject(hdc, old_bmp);
    DeleteObject(bmp);
    DeleteDC(hdc);
}

/* ---- Child WGL / Touch Screen Window Proc ---- */
static LRESULT CALLBACK screen_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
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
            if (st && st->skin_mode == WIN_DISP_SKIN_FRAMELESS) st->open = 0;
            return 0;
        case WM_LBUTTONDOWN:
            if (st) {
                if (st->hwnd) SetFocus(st->hwnd);
                int32_t x = 0, y = 0;
                map_coords(st, hwnd, lparam, &x, &y);
                st->mouse_down = 1;
                SetCapture(hwnd);
                push_evt(st, WIN_DISP_EVT_TOUCH_DOWN, 0, x, y);
            }
            return 0;
        case WM_MOUSEMOVE:
            if (st && st->mouse_down) {
                int32_t x = 0, y = 0;
                map_coords(st, hwnd, lparam, &x, &y);
                push_evt(st, WIN_DISP_EVT_TOUCH_MOVE, 0, x, y);
            }
            return 0;
        case WM_LBUTTONUP:
            if (st) {
                int32_t x = 0, y = 0;
                map_coords(st, hwnd, lparam, &x, &y);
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
            if (st) {
                if (wparam == VK_F2) win_disp_open_settings((uint64_t)(uintptr_t)st);
                else push_evt(st, WIN_DISP_EVT_KEY_DOWN, (uint32_t)wparam, 0, 0);
            }
            return 0;
        case WM_KEYUP:
            if (st && wparam != VK_F2) push_evt(st, WIN_DISP_EVT_KEY_UP, (uint32_t)wparam, 0, 0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wparam, lparam);
    }
}

/* ---- Outer Mobile Phone Frame Window Proc ---- */
static LRESULT CALLBACK frame_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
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
                if (st->settings_hwnd) {
                    DestroyWindow(st->settings_hwnd);
                    st->settings_hwnd = NULL;
                }
            }
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (st) st->open = 0;
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (st) paint_phone_frame(st, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEMOVE:
            if (st) {
                if (!st->tracking_mouse) {
                    TRACKMOUSEEVENT tme;
                    memset(&tme, 0, sizeof(tme));
                    tme.cbSize = sizeof(tme);
                    tme.dwFlags = TME_LEAVE;
                    tme.hwndTrack = hwnd;
                    TrackMouseEvent(&tme);
                    st->tracking_mouse = 1;
                }
                int32_t mx = (int32_t)(short)LOWORD(lparam);
                int32_t my = (int32_t)(short)HIWORD(lparam);
                int hit = hit_rail_btn(st, mx, my);
                if (hit != st->hover_btn) {
                    st->hover_btn = hit;
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
            return 0;
        case WM_MOUSELEAVE:
            if (st) {
                st->tracking_mouse = 0;
                if (st->hover_btn != -1 || st->pressed_btn != -1) {
                    st->hover_btn = -1;
                    st->pressed_btn = -1;
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
            return 0;
        case WM_LBUTTONDOWN:
            if (st) {
                SetFocus(hwnd);
                int32_t mx = (int32_t)(short)LOWORD(lparam);
                int32_t my = (int32_t)(short)HIWORD(lparam);
                int hit = hit_rail_btn(st, mx, my);
                if (hit >= 0) {
                    st->pressed_btn = hit;
                    SetCapture(hwnd);
                    InvalidateRect(hwnd, NULL, FALSE);
                    uint32_t vk = rail_btn_vk(hit);
                    if (vk != 0) push_evt(st, WIN_DISP_EVT_KEY_DOWN, vk, 0, 0);
                }
            }
            return 0;
        case WM_LBUTTONUP:
            if (st) {
                int was = st->pressed_btn;
                if (was >= 0) {
                    ReleaseCapture();
                    st->pressed_btn = -1;
                    InvalidateRect(hwnd, NULL, FALSE);
                    uint32_t vk = rail_btn_vk(was);
                    if (vk != 0) {
                        push_evt(st, WIN_DISP_EVT_KEY_UP, vk, 0, 0);
                    } else if (was == BTN_SHOT) {
                        push_evt(st, WIN_DISP_EVT_SCREENSHOT, 0, 0, 0);
                    } else if (was == BTN_SET) {
                        win_disp_open_settings((uint64_t)(uintptr_t)st);
                    }
                }
            }
            return 0;
        case WM_KEYDOWN:
            if (st) {
                if (wparam == VK_F2) win_disp_open_settings((uint64_t)(uintptr_t)st);
                else push_evt(st, WIN_DISP_EVT_KEY_DOWN, (uint32_t)wparam, 0, 0);
            }
            return 0;
        case WM_KEYUP:
            if (st && wparam != VK_F2) push_evt(st, WIN_DISP_EVT_KEY_UP, (uint32_t)wparam, 0, 0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wparam, lparam);
    }
}

/* ---- Modeless Native Win32 Settings Window ---- */
static const uint32_t k_cpu_vals[]  = { 1, 2, 4, 6, 8 };
static const uint32_t k_ram_vals[]  = { 512, 1024, 1536, 2048, 3072 };
static const uint32_t k_disk_vals[] = { 2, 4, 8, 16 };
static const uint32_t k_res_w[]     = { 480, 720, 1080 };
static const uint32_t k_res_h[]     = { 856, 1280, 1920 };
static const uint32_t k_res_dpi[]   = { 240, 320, 420 };

static int pick_u32_idx(const uint32_t* arr, int count, uint32_t val, int fallback) {
    for (int i = 0; i < count; ++i) {
        if (arr[i] == val) return i;
    }
    return fallback;
}

static void add_combo_item(HWND cb, const char* text) {
    SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)text);
}

static void set_ctrl_font(HWND hwnd, HFONT f) {
    if (hwnd && f) SendMessageA(hwnd, WM_SETFONT, (WPARAM)f, TRUE);
}

static void save_settings_from_dlg(WinDispState* st, HWND dlg) {
    WinDispSettings s = st->settings;
    int cpu_i = (int)SendMessageA(GetDlgItem(dlg, IDC_CFG_CPUS), CB_GETCURSEL, 0, 0);
    int ram_i = (int)SendMessageA(GetDlgItem(dlg, IDC_CFG_RAM), CB_GETCURSEL, 0, 0);
    int dsk_i = (int)SendMessageA(GetDlgItem(dlg, IDC_CFG_DISK), CB_GETCURSEL, 0, 0);
    int res_i = (int)SendMessageA(GetDlgItem(dlg, IDC_CFG_RES), CB_GETCURSEL, 0, 0);
    int skn_i = (int)SendMessageA(GetDlgItem(dlg, IDC_CFG_SKIN), CB_GETCURSEL, 0, 0);
    int gpu_i = (int)SendMessageA(GetDlgItem(dlg, IDC_CFG_GPU), CB_GETCURSEL, 0, 0);

    if (cpu_i >= 0 && cpu_i < 5) s.cpus = k_cpu_vals[cpu_i];
    if (ram_i >= 0 && ram_i < 5) s.ram_mb = k_ram_vals[ram_i];
    if (dsk_i >= 0 && dsk_i < 4) s.disk_gb = k_disk_vals[dsk_i];
    if (res_i >= 0 && res_i < 3) {
        s.width = k_res_w[res_i];
        s.height = k_res_h[res_i];
        s.dpi = k_res_dpi[res_i];
    }
    s.skin_mode = (skn_i == 0) ? WIN_DISP_SKIN_PHONE : WIN_DISP_SKIN_FRAMELESS;
    s.gpu_mode = (gpu_i >= 0 && gpu_i <= 2) ? (uint32_t)gpu_i : 0u;

    char port_buf[32];
    memset(port_buf, 0, sizeof(port_buf));
    GetWindowTextA(GetDlgItem(dlg, IDC_CFG_ADB), port_buf, sizeof(port_buf) - 1);
    int port_v = atoi(port_buf);
    if (port_v < 0) port_v = 0;
    if (port_v > 65535) port_v = 65535;
    s.adb_port = (uint32_t)port_v;

    s.snapshot_mmap = (SendMessageA(GetDlgItem(dlg, IDC_CFG_MMAP), BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1u : 0u;
    s.persist_data  = (SendMessageA(GetDlgItem(dlg, IDC_CFG_PERSIST), BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1u : 0u;
    s.verbose       = (SendMessageA(GetDlgItem(dlg, IDC_CFG_VERBOSE), BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1u : 0u;

    st->settings = s;
    st->has_settings = 1;
    push_evt(st, WIN_DISP_EVT_SETTINGS_SAVED, 0, 0, 0);
}

static LRESULT CALLBACK settings_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    WinDispState* st = (WinDispState*)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_CREATE: {
            CREATESTRUCTA* cs = (CREATESTRUCTA*)lparam;
            st = (WinDispState*)cs->lpCreateParams;
            SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)st);
            HINSTANCE hi = cs->hInstance;
            ensure_fonts(st);
            HFONT f = st->ui_font;

            int lx = 20, cx = 155, cw = 230, y = 18, row = 34;

            HWND lbl, ctrl;
            lbl = CreateWindowExA(0, "STATIC", "CPU Cores:", WS_CHILD | WS_VISIBLE, lx, y + 3, 125, 20, hwnd, NULL, hi, NULL);
            set_ctrl_font(lbl, f);
            ctrl = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, cx, y, cw, 160, hwnd, (HMENU)IDC_CFG_CPUS, hi, NULL);
            set_ctrl_font(ctrl, f);
            add_combo_item(ctrl, "1 vCPU");
            add_combo_item(ctrl, "2 vCPUs");
            add_combo_item(ctrl, "4 vCPUs (Recommended)");
            add_combo_item(ctrl, "6 vCPUs");
            add_combo_item(ctrl, "8 vCPUs");
            SendMessageA(ctrl, CB_SETCURSEL, pick_u32_idx(k_cpu_vals, 5, st->settings.cpus, 2), 0);
            y += row;

            lbl = CreateWindowExA(0, "STATIC", "Memory (RAM):", WS_CHILD | WS_VISIBLE, lx, y + 3, 125, 20, hwnd, NULL, hi, NULL);
            set_ctrl_font(lbl, f);
            ctrl = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, cx, y, cw, 160, hwnd, (HMENU)IDC_CFG_RAM, hi, NULL);
            set_ctrl_font(ctrl, f);
            add_combo_item(ctrl, "512 MB");
            add_combo_item(ctrl, "1024 MB (1 GB)");
            add_combo_item(ctrl, "1536 MB (1.5 GB)");
            add_combo_item(ctrl, "2048 MB (2 GB, Recommended)");
            add_combo_item(ctrl, "3072 MB (3 GB Max)");
            SendMessageA(ctrl, CB_SETCURSEL, pick_u32_idx(k_ram_vals, 5, st->settings.ram_mb, 3), 0);
            y += row;

            lbl = CreateWindowExA(0, "STATIC", "Disk Space (/data):", WS_CHILD | WS_VISIBLE, lx, y + 3, 125, 20, hwnd, NULL, hi, NULL);
            set_ctrl_font(lbl, f);
            ctrl = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, cx, y, cw, 160, hwnd, (HMENU)IDC_CFG_DISK, hi, NULL);
            set_ctrl_font(ctrl, f);
            add_combo_item(ctrl, "2 GB (Default)");
            add_combo_item(ctrl, "4 GB");
            add_combo_item(ctrl, "8 GB");
            add_combo_item(ctrl, "16 GB");
            SendMessageA(ctrl, CB_SETCURSEL, pick_u32_idx(k_disk_vals, 4, st->settings.disk_gb, 0), 0);
            y += row;

            lbl = CreateWindowExA(0, "STATIC", "Display Preset:", WS_CHILD | WS_VISIBLE, lx, y + 3, 125, 20, hwnd, NULL, hi, NULL);
            set_ctrl_font(lbl, f);
            ctrl = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, cx, y, cw, 160, hwnd, (HMENU)IDC_CFG_RES, hi, NULL);
            set_ctrl_font(ctrl, f);
            add_combo_item(ctrl, "Compact 480x856 (240 dpi)");
            add_combo_item(ctrl, "HD 720x1280 (320 dpi)");
            add_combo_item(ctrl, "FHD 1080x1920 (420 dpi)");
            SendMessageA(ctrl, CB_SETCURSEL, pick_u32_idx(k_res_w, 3, st->settings.width, 0), 0);
            y += row;

            lbl = CreateWindowExA(0, "STATIC", "Device Frame:", WS_CHILD | WS_VISIBLE, lx, y + 3, 125, 20, hwnd, NULL, hi, NULL);
            set_ctrl_font(lbl, f);
            ctrl = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, cx, y, cw, 120, hwnd, (HMENU)IDC_CFG_SKIN, hi, NULL);
            set_ctrl_font(ctrl, f);
            add_combo_item(ctrl, "Mobile Phone Frame");
            add_combo_item(ctrl, "Frameless Box");
            SendMessageA(ctrl, CB_SETCURSEL, (st->settings.skin_mode == WIN_DISP_SKIN_PHONE) ? 0 : 1, 0);
            y += row;

            lbl = CreateWindowExA(0, "STATIC", "GPU Renderer:", WS_CHILD | WS_VISIBLE, lx, y + 3, 125, 20, hwnd, NULL, hi, NULL);
            set_ctrl_font(lbl, f);
            ctrl = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, cx, y, cw, 120, hwnd, (HMENU)IDC_CFG_GPU, hi, NULL);
            set_ctrl_font(ctrl, f);
            add_combo_item(ctrl, "Auto (Hardware + CPU fallback)");
            add_combo_item(ctrl, "Hardware OpenGL ES (WGL)");
            add_combo_item(ctrl, "Software CPU Fallback");
            SendMessageA(ctrl, CB_SETCURSEL, (st->settings.gpu_mode <= 2) ? (int)st->settings.gpu_mode : 0, 0);
            y += row;

            lbl = CreateWindowExA(0, "STATIC", "ADB TCP Port:", WS_CHILD | WS_VISIBLE, lx, y + 3, 125, 20, hwnd, NULL, hi, NULL);
            set_ctrl_font(lbl, f);
            char pbuf[16];
            snprintf(pbuf, sizeof(pbuf), "%u", st->settings.adb_port);
            ctrl = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", pbuf, WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER, cx, y, 100, 24, hwnd, (HMENU)IDC_CFG_ADB, hi, NULL);
            set_ctrl_font(ctrl, f);
            y += row + 4;

            ctrl = CreateWindowExA(0, "BUTTON", "Snapshot mmap CoW (fast instant resume)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, lx, y, 365, 22, hwnd, (HMENU)IDC_CFG_MMAP, hi, NULL);
            set_ctrl_font(ctrl, f);
            SendMessageA(ctrl, BM_SETCHECK, st->settings.snapshot_mmap ? BST_CHECKED : BST_UNCHECKED, 0);
            y += 26;

            ctrl = CreateWindowExA(0, "BUTTON", "Persist /data across boots", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, lx, y, 365, 22, hwnd, (HMENU)IDC_CFG_PERSIST, hi, NULL);
            set_ctrl_font(ctrl, f);
            SendMessageA(ctrl, BM_SETCHECK, st->settings.persist_data ? BST_CHECKED : BST_UNCHECKED, 0);
            y += 26;

            ctrl = CreateWindowExA(0, "BUTTON", "Verbose serial console (slower boot)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, lx, y, 365, 22, hwnd, (HMENU)IDC_CFG_VERBOSE, hi, NULL);
            set_ctrl_font(ctrl, f);
            SendMessageA(ctrl, BM_SETCHECK, st->settings.verbose ? BST_CHECKED : BST_UNCHECKED, 0);
            y += 32;

            lbl = CreateWindowExA(0, "STATIC", "Saved to target\\blood-emu.json (applies on restart).", WS_CHILD | WS_VISIBLE, lx, y, 370, 22, hwnd, NULL, hi, NULL);
            set_ctrl_font(lbl, f);
            y += 30;

            ctrl = CreateWindowExA(0, "BUTTON", "Save Settings", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 175, y, 110, 30, hwnd, (HMENU)IDC_CFG_SAVE, hi, NULL);
            set_ctrl_font(ctrl, f);
            ctrl = CreateWindowExA(0, "BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 295, y, 90, 30, hwnd, (HMENU)IDC_CFG_CANCEL, hi, NULL);
            set_ctrl_font(ctrl, f);
            return 0;
        }
        case WM_COMMAND:
            if (st) {
                WORD id = LOWORD(wparam);
                if (id == IDC_CFG_SAVE) {
                    save_settings_from_dlg(st, hwnd);
                    DestroyWindow(hwnd);
                    return 0;
                } else if (id == IDC_CFG_CANCEL) {
                    DestroyWindow(hwnd);
                    return 0;
                }
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (st) st->settings_hwnd = NULL;
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wparam, lparam);
    }
}

static int g_cls_screen = 0;
static int g_cls_frame = 0;
static int g_cls_settings = 0;

static void register_classes(HINSTANCE hinst) {
    if (!g_cls_screen) {
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = screen_wndproc;
        wc.hInstance = hinst;
        wc.lpszClassName = "BloodAndroidEmuScreen";
        wc.style = CS_OWNDC; /* stable DC for direct WGL swapchain */
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = NULL;
        RegisterClassA(&wc);
        g_cls_screen = 1;
    }
    if (!g_cls_frame) {
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = frame_wndproc;
        wc.hInstance = hinst;
        wc.lpszClassName = "BloodAndroidEmuFrame";
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = NULL;
        RegisterClassA(&wc);
        g_cls_frame = 1;
    }
    if (!g_cls_settings) {
        WNDCLASSA wc;
        memset(&wc, 0, sizeof(wc));
        wc.lpfnWndProc = settings_wndproc;
        wc.hInstance = hinst;
        wc.lpszClassName = "BloodAndroidEmuSettings";
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        RegisterClassA(&wc);
        g_cls_settings = 1;
    }
}

uint64_t win_disp_open_ex(const char* title, uint32_t width, uint32_t height, uint32_t skin_mode) {
    /* Ensure 1:1 physical pixels on high-DPI Windows displays (prevents cropping & offset clicks). */
    SetProcessDPIAware();
    HINSTANCE hinst = GetModuleHandleA(NULL);
    register_classes(hinst);

    WinDispState* st = (WinDispState*)calloc(1, sizeof(WinDispState));
    if (!st) return 0;
    st->width = width ? width : 480;
    st->height = height ? height : 856;
    st->skin_mode = (skin_mode == WIN_DISP_SKIN_PHONE) ? WIN_DISP_SKIN_PHONE : WIN_DISP_SKIN_FRAMELESS;
    st->open = 1;
    st->hover_btn = -1;
    st->pressed_btn = -1;

    /* Default settings snapshot until caller injects actual EmuConfig values */
    st->settings.cpus = 4;
    st->settings.ram_mb = 2048;
    st->settings.disk_gb = 2;
    st->settings.width = st->width;
    st->settings.height = st->height;
    st->settings.dpi = 240;
    st->settings.skin_mode = st->skin_mode;
    st->settings.gpu_mode = 0;
    st->settings.adb_port = 5555;
    st->settings.snapshot_mmap = 1;
    st->settings.persist_data = 1;
    st->settings.verbose = 0;

    const char* win_title = (title && title[0]) ? title : "Blood Android Emulator";

    if (st->skin_mode == WIN_DISP_SKIN_FRAMELESS) {
        st->disp_w = (int32_t)st->width;
        st->disp_h = (int32_t)st->height;
        RECT rc = { 0, 0, st->disp_w, st->disp_h };
        DWORD style = WS_OVERLAPPEDWINDOW & ~(WS_MAXIMIZEBOX);
        AdjustWindowRect(&rc, style, FALSE);
        st->hwnd = CreateWindowExA(
            0, "BloodAndroidEmuScreen", win_title, style,
            CW_USEDEFAULT, CW_USEDEFAULT,
            rc.right - rc.left, rc.bottom - rc.top,
            NULL, NULL, hinst, st
        );
        if (!st->hwnd) { free(st); return 0; }
        st->screen_hwnd = st->hwnd;
        enable_dark_titlebar(st->hwnd);
        ShowWindow(st->hwnd, SW_SHOW);
        UpdateWindow(st->hwnd);
        return (uint64_t)(uintptr_t)st;
    }

    /* Mobile Phone Frame mode: auto-fit display viewport to desktop work area */
    int32_t disp_w = (int32_t)st->width;
    int32_t disp_h = (int32_t)st->height;
    RECT work;
    if (SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0)) {
        int32_t max_h = (work.bottom - work.top) - (FRAME_PAD * 2 + PHONE_TOP_BEZEL + PHONE_BOT_BEZEL + 52);
        int32_t max_w = (work.right - work.left) - (FRAME_PAD * 2 + PHONE_SIDE_BEZEL * 2 + RAIL_GAP + RAIL_WIDTH + 32);
        if (max_h < 420) max_h = 420;
        if (max_w < 240) max_w = 240;
        if (disp_h > max_h) {
            disp_w = (int32_t)(((int64_t)disp_w * max_h) / disp_h);
            disp_h = max_h;
        }
        if (disp_w > max_w) {
            disp_h = (int32_t)(((int64_t)disp_h * max_w) / disp_w);
            disp_w = max_w;
        }
    }
    st->disp_w = disp_w;
    st->disp_h = disp_h;

    st->phone_x = FRAME_PAD;
    st->phone_y = FRAME_PAD;
    st->phone_w = disp_w + PHONE_SIDE_BEZEL * 2;
    st->phone_h = disp_h + PHONE_TOP_BEZEL + PHONE_BOT_BEZEL;
    st->screen_x = st->phone_x + PHONE_SIDE_BEZEL;
    st->screen_y = st->phone_y + PHONE_TOP_BEZEL;

    st->rail_x = st->phone_x + st->phone_w + RAIL_GAP;
    st->rail_w = RAIL_WIDTH;
    st->rail_h = 16 + RAIL_BTN_COUNT * RAIL_BTN_STEP - 4;
    st->rail_y = st->phone_y + (st->phone_h - st->rail_h) / 2;
    if (st->rail_y < FRAME_PAD) st->rail_y = FRAME_PAD;

    int32_t client_w = st->rail_x + st->rail_w + FRAME_PAD;
    int32_t client_h = st->phone_y + st->phone_h + FRAME_PAD;
    if (st->rail_y + st->rail_h + FRAME_PAD > client_h) {
        client_h = st->rail_y + st->rail_h + FRAME_PAD;
    }

    RECT rc = { 0, 0, client_w, client_h };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    AdjustWindowRect(&rc, style, FALSE);

    st->hwnd = CreateWindowExA(
        0, "BloodAndroidEmuFrame", win_title, style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left, rc.bottom - rc.top,
        NULL, NULL, hinst, st
    );
    if (!st->hwnd) { free(st); return 0; }

    st->screen_hwnd = CreateWindowExA(
        0, "BloodAndroidEmuScreen", "",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
        st->screen_x, st->screen_y, st->disp_w, st->disp_h,
        st->hwnd, NULL, hinst, st
    );
    if (!st->screen_hwnd) {
        DestroyWindow(st->hwnd);
        free(st);
        return 0;
    }

    enable_dark_titlebar(st->hwnd);
    ShowWindow(st->hwnd, SW_SHOW);
    UpdateWindow(st->hwnd);
    return (uint64_t)(uintptr_t)st;
}

uint64_t win_disp_open(const char* title, uint32_t width, uint32_t height) {
    return win_disp_open_ex(title, width, height, WIN_DISP_SKIN_FRAMELESS);
}

uint64_t win_disp_hwnd(uint64_t handle) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    return (st && st->screen_hwnd) ? (uint64_t)(uintptr_t)st->screen_hwnd : 0;
}

void win_disp_set_settings(uint64_t handle, const WinDispSettings* s) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st || !s) return;
    st->settings = *s;
    st->has_settings = 1;
}

int32_t win_disp_get_settings(uint64_t handle, WinDispSettings* out_s) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st || !out_s) return 0;
    *out_s = st->settings;
    return 1;
}

void win_disp_open_settings(uint64_t handle) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st || !st->open || !st->hwnd) return;
    if (st->settings_hwnd && IsWindow(st->settings_hwnd)) {
        SetForegroundWindow(st->settings_hwnd);
        return;
    }
    HINSTANCE hinst = GetModuleHandleA(NULL);
    register_classes(hinst);
    RECT rc = { 0, 0, 412, 424 };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    AdjustWindowRect(&rc, style, FALSE);

    int ox = CW_USEDEFAULT, oy = CW_USEDEFAULT;
    RECT pr;
    if (GetWindowRect(st->hwnd, &pr)) {
        ox = pr.right + 12;
        oy = pr.top;
    }
    st->settings_hwnd = CreateWindowExA(
        0, "BloodAndroidEmuSettings", "Blood Emulator Settings",
        style, ox, oy, rc.right - rc.left, rc.bottom - rc.top,
        st->hwnd, NULL, hinst, st
    );
    if (st->settings_hwnd) {
        enable_dark_titlebar(st->settings_hwnd);
        ShowWindow(st->settings_hwnd, SW_SHOW);
        UpdateWindow(st->settings_hwnd);
    }
}

void win_disp_present(uint64_t handle, const uint32_t* pixels, uint32_t width, uint32_t height) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st || !st->open || !st->screen_hwnd || !pixels || width == 0 || height == 0) return;

    HDC hdc = GetDC(st->screen_hwnd);
    if (!hdc) return;

    RECT rc;
    GetClientRect(st->screen_hwnd, &rc);
    int32_t dw = (int32_t)(rc.right - rc.left);
    int32_t dh = (int32_t)(rc.bottom - rc.top);

    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = (LONG)width;
    bmi.bmiHeader.biHeight = -((LONG)height);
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
    ReleaseDC(st->screen_hwnd, hdc);
}

static void pump_messages(WinDispState* st) {
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (st->settings_hwnd && IsWindow(st->settings_hwnd) &&
            IsDialogMessageA(st->settings_hwnd, &msg)) {
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

int32_t win_disp_poll_event(uint64_t handle, WinDispEvent* out_evt) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st || !out_evt) return 0;

    pump_messages(st);

    if (st->tail == st->head) return 0;
    *out_evt = st->ring[st->tail];
    st->tail = (st->tail + 1u) % EVT_RING_CAP;
    return 1;
}

int32_t win_disp_is_open(uint64_t handle) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st) return 0;
    pump_messages(st);
    return st->open ? 1 : 0;
}

void win_disp_sleep_ms(uint32_t ms) {
    Sleep(ms);
}

void win_disp_close(uint64_t handle) {
    WinDispState* st = (WinDispState*)(uintptr_t)handle;
    if (!st) return;
    if (st->settings_hwnd) {
        DestroyWindow(st->settings_hwnd);
        st->settings_hwnd = NULL;
    }
    if (st->hwnd) {
        DestroyWindow(st->hwnd);
        st->hwnd = NULL;
        st->screen_hwnd = NULL;
    }
    if (st->ui_font) { DeleteObject(st->ui_font); st->ui_font = NULL; }
    if (st->rail_font) { DeleteObject(st->rail_font); st->rail_font = NULL; }
    if (st->rail_icon_font) { DeleteObject(st->rail_icon_font); st->rail_icon_font = NULL; }
    st->open = 0;
    free(st);
}
