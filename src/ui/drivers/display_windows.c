#ifdef PLATFORM_WINDOWS

#include <windows.h>
#include <string.h>
#include "ui/ui_display.h"
#include "ui/ui_input.h"
#include "core/log.h"

#define TAG "UI_DISP"

static HWND s_hwnd = NULL;
static bool s_display_running = true;

static uint16_t s_framebuf[LCD_WIDTH * LCD_HEIGHT];

static int16_t s_mouse_x = 0;
static int16_t s_mouse_y = 0;
static bool s_mouse_pressed = false;

static int s_win_w = LCD_WIDTH;
static int s_win_h = LCD_HEIGHT;

static uint8_t s_bmi_buf[sizeof(BITMAPINFOHEADER) + 3 * sizeof(DWORD)];

static void setup_bmi(void)
{
    BITMAPINFO *bmi = (BITMAPINFO *)s_bmi_buf;
    memset(&bmi->bmiHeader, 0, sizeof(BITMAPINFOHEADER));
    bmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi->bmiHeader.biWidth = LCD_WIDTH;
    bmi->bmiHeader.biHeight = -LCD_HEIGHT;
    bmi->bmiHeader.biPlanes = 1;
    bmi->bmiHeader.biBitCount = 16;
    bmi->bmiHeader.biCompression = BI_BITFIELDS;
    bmi->bmiHeader.biSizeImage = LCD_WIDTH * LCD_HEIGHT * 2;

    DWORD *masks = (DWORD *)(s_bmi_buf + sizeof(BITMAPINFOHEADER));
    masks[0] = 0xF800;
    masks[1] = 0x07E0;
    masks[2] = 0x001F;
}

static void render_stretched(HDC hdc)
{
    SetStretchBltMode(hdc, HALFTONE);
    StretchDIBits(hdc,
                  0, 0, s_win_w, s_win_h,
                  0, 0, LCD_WIDTH, LCD_HEIGHT,
                  s_framebuf,
                  (BITMAPINFO *)s_bmi_buf,
                  DIB_RGB_COLORS, SRCCOPY);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_SIZE:
        s_win_w = LOWORD(lParam);
        s_win_h = HIWORD(lParam);
        if (s_win_w < 1) s_win_w = 1;
        if (s_win_h < 1) s_win_h = 1;
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        render_stretched(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int cw = LCD_WIDTH;
        int ch = LCD_HEIGHT;
        s_mouse_x = (int16_t)((int)LOWORD(lParam) * cw / s_win_w);
        s_mouse_y = (int16_t)((int)HIWORD(lParam) * ch / s_win_h);
        if (s_mouse_x < 0) s_mouse_x = 0;
        if (s_mouse_x >= LCD_WIDTH) s_mouse_x = LCD_WIDTH - 1;
        if (s_mouse_y < 0) s_mouse_y = 0;
        if (s_mouse_y >= LCD_HEIGHT) s_mouse_y = LCD_HEIGHT - 1;
        s_mouse_pressed = true;
        return 0;
    }
    case WM_LBUTTONUP:
        s_mouse_pressed = false;
        return 0;
    case WM_MOUSEMOVE: {
        int cw = LCD_WIDTH;
        int ch = LCD_HEIGHT;
        s_mouse_x = (int16_t)((int)LOWORD(lParam) * cw / s_win_w);
        s_mouse_y = (int16_t)((int)HIWORD(lParam) * ch / s_win_h);
        if (s_mouse_x < 0) s_mouse_x = 0;
        if (s_mouse_x >= LCD_WIDTH) s_mouse_x = LCD_WIDTH - 1;
        if (s_mouse_y < 0) s_mouse_y = 0;
        if (s_mouse_y >= LCD_HEIGHT) s_mouse_y = LCD_HEIGHT - 1;
        return 0;
    }
    case WM_CLOSE:
        s_display_running = false;
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void ui_windows_process_messages(void)
{
    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void ui_windows_get_mouse(int16_t *x, int16_t *y, bool *pressed)
{
    if (x) *x = s_mouse_x;
    if (y) *y = s_mouse_y;
    if (pressed) *pressed = s_mouse_pressed;
}

result_t ui_display_init(void)
{
    memset(s_framebuf, 0, sizeof(s_framebuf));
    setup_bmi();

    HINSTANCE hInstance = GetModuleHandle(NULL);

    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "LVGLWindow";
    RegisterClassEx(&wc);

    RECT rect = {0, 0, LCD_WIDTH * 2, LCD_HEIGHT * 2};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    s_hwnd = CreateWindowEx(
        0, "LVGLWindow", "Embedded Platform UI",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        NULL, NULL, hInstance, NULL);

    if (!s_hwnd) {
        LOG_ERROR(TAG, "Failed to create window");
        return RESULT_ERROR;
    }

    ShowWindow(s_hwnd, SW_SHOW);
    UpdateWindow(s_hwnd);

    LOG_INFO(TAG, "Display initialized: %dx%d (Windows, resizable)", LCD_WIDTH, LCD_HEIGHT);
    return RESULT_OK;
}

result_t ui_display_flush(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                           const uint8_t *color_p)
{
    uint16_t w = x2 - x1 + 1;
    const uint16_t *src = (const uint16_t *)color_p;

    for (uint16_t y = y1; y <= y2; y++) {
        uint16_t *dst = s_framebuf + y * LCD_WIDTH + x1;
        memcpy(dst, src, w * sizeof(uint16_t));
        src += w;
    }

    if (s_hwnd) {
        InvalidateRect(s_hwnd, NULL, FALSE);
    }

    return RESULT_OK;
}

void ui_display_deinit(void)
{
    if (s_hwnd) {
        DestroyWindow(s_hwnd);
        s_hwnd = NULL;
    }
    LOG_INFO(TAG, "Display deinitialized");
}

#endif
