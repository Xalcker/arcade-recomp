/*
 * Implementación Win32 de la capa de plataforma:
 * GDI (StretchDIBits) para video, waveOut para audio, GetAsyncKeyState para
 * el teclado y XInput (cargado dinámicamente) para los mandos.
 */
#include "win32_util.h"
#include "platform.h"
#include <mmsystem.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Utilidades                                                           */
/* ------------------------------------------------------------------ */

wchar_t *w32_wide(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    wchar_t *w = (wchar_t *)malloc(sizeof(wchar_t) * (size_t)(n > 0 ? n : 1));
    if (!w)
        return NULL;
    if (n <= 0)
        w[0] = 0;
    else
        MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}

void w32_utf8(const wchar_t *w, char *out, int outlen)
{
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, outlen, NULL, NULL) && outlen > 0)
        out[0] = 0;
}

static const struct { int pk, vk; } s_keymap[] = {
    { PK_ESCAPE, VK_ESCAPE }, { PK_ENTER, VK_RETURN }, { PK_SPACE, VK_SPACE }, { PK_TAB, VK_TAB },
    { PK_BACKSPACE, VK_BACK }, { PK_LEFT, VK_LEFT }, { PK_RIGHT, VK_RIGHT }, { PK_UP, VK_UP },
    { PK_DOWN, VK_DOWN }, { PK_LSHIFT, VK_LSHIFT }, { PK_RSHIFT, VK_RSHIFT },
    { PK_LCTRL, VK_LCONTROL }, { PK_RCTRL, VK_RCONTROL }, { PK_LALT, VK_LMENU },
    { PK_RALT, VK_RMENU }, { PK_INSERT, VK_INSERT }, { PK_DELETE, VK_DELETE }, { PK_HOME, VK_HOME },
    { PK_END, VK_END }, { PK_PAGEUP, VK_PRIOR }, { PK_PAGEDOWN, VK_NEXT },
    { PK_F1, VK_F1 }, { PK_F2, VK_F2 }, { PK_F3, VK_F3 }, { PK_F4, VK_F4 }, { PK_F5, VK_F5 },
    { PK_F6, VK_F6 }, { PK_F7, VK_F7 }, { PK_F8, VK_F8 }, { PK_F9, VK_F9 }, { PK_F10, VK_F10 },
    { PK_F11, VK_F11 }, { PK_F12, VK_F12 },
    { PK_KP0, VK_NUMPAD0 }, { PK_KP1, VK_NUMPAD1 }, { PK_KP2, VK_NUMPAD2 }, { PK_KP3, VK_NUMPAD3 },
    { PK_KP4, VK_NUMPAD4 }, { PK_KP5, VK_NUMPAD5 }, { PK_KP6, VK_NUMPAD6 }, { PK_KP7, VK_NUMPAD7 },
    { PK_KP8, VK_NUMPAD8 }, { PK_KP9, VK_NUMPAD9 }, { PK_KP_PLUS, VK_ADD },
    { PK_KP_MINUS, VK_SUBTRACT }, { PK_KP_MUL, VK_MULTIPLY }, { PK_KP_DIV, VK_DIVIDE },
    { PK_KP_DOT, VK_DECIMAL },
};

int w32_pk_to_vk(int pk)
{
    if ((pk >= 'A' && pk <= 'Z') || (pk >= '0' && pk <= '9'))
        return pk;
    if (pk == PK_KP_ENTER)
        return VK_RETURN; /* GetAsyncKeyState no distingue el Enter numérico */
    for (size_t i = 0; i < sizeof s_keymap / sizeof s_keymap[0]; i++)
        if (s_keymap[i].pk == pk)
            return s_keymap[i].vk;
    return 0;
}

int w32_vk_to_pk(int vk, LPARAM lp)
{
    int ext = (int)((lp >> 24) & 1);
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
        return vk;
    if (vk == VK_RETURN)
        return ext ? PK_KP_ENTER : PK_ENTER;
    if (vk == VK_SHIFT)
        return (((lp >> 16) & 0xFF) == 0x36) ? PK_RSHIFT : PK_LSHIFT;
    if (vk == VK_CONTROL)
        return ext ? PK_RCTRL : PK_LCTRL;
    if (vk == VK_MENU)
        return ext ? PK_RALT : PK_LALT;
    for (size_t i = 0; i < sizeof s_keymap / sizeof s_keymap[0]; i++)
        if (s_keymap[i].vk == vk)
            return s_keymap[i].pk;
    return PK_NONE;
}

/* ------------------------------------------------------------------ */
/* Tiempo                                                               */
/* ------------------------------------------------------------------ */

static LARGE_INTEGER s_qpf, s_qp0;
static int s_timer_period;

double plat_time(void)
{
    LARGE_INTEGER t;
    if (!s_qpf.QuadPart) {
        QueryPerformanceFrequency(&s_qpf);
        QueryPerformanceCounter(&s_qp0);
    }
    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - s_qp0.QuadPart) / (double)s_qpf.QuadPart;
}

void plat_sleep(double seconds)
{
    double end = plat_time() + seconds;
    if (seconds > 0.002)
        Sleep((DWORD)((seconds - 0.0015) * 1000.0));
    while (plat_time() < end)
        YieldProcessor();
}

/* ------------------------------------------------------------------ */
/* Ventana y video                                                      */
/* ------------------------------------------------------------------ */

static HWND s_hwnd;
static int s_closed;
static int s_fullscreen, s_smooth;
static WINDOWPLACEMENT s_wp = { sizeof(WINDOWPLACEMENT) };
static int s_src_w, s_src_h;
static int s_asp_num = 4, s_asp_den = 3; /* relación de aspecto mostrada */

void plat_video_set_aspect(int num, int den)
{
    if (num > 0 && den > 0) {
        s_asp_num = num;
        s_asp_den = den;
    }
    if (s_hwnd)
        InvalidateRect(s_hwnd, NULL, TRUE);
}

static void enter_fullscreen(int on)
{
    if (!s_hwnd || on == s_fullscreen)
        return;
    DWORD style = (DWORD)GetWindowLongW(s_hwnd, GWL_STYLE);
    if (on) {
        MONITORINFO mi = { sizeof mi };
        GetWindowPlacement(s_hwnd, &s_wp);
        GetMonitorInfoW(MonitorFromWindow(s_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
        SetWindowLongW(s_hwnd, GWL_STYLE, (LONG)((style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP));
        SetWindowPos(s_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        ShowCursor(FALSE);
    } else {
        SetWindowLongW(s_hwnd, GWL_STYLE, (LONG)((style & ~WS_POPUP) | WS_OVERLAPPEDWINDOW));
        SetWindowPlacement(s_hwnd, &s_wp);
        SetWindowPos(s_hwnd, NULL, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        ShowCursor(TRUE);
    }
    s_fullscreen = on;
    InvalidateRect(s_hwnd, NULL, TRUE);
}

static LRESULT CALLBACK game_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CLOSE:
        s_closed = 1;
        return 0;
    case WM_SYSKEYDOWN:
        if (wp == VK_RETURN && (lp & (1 << 29))) {
            enter_fullscreen(!s_fullscreen);
            return 0;
        }
        if (wp == VK_F10)
            return 0; /* que F10 no active el menú del sistema */
        break;
    case WM_SYSCHAR:
        return 0; /* sin pitido con Alt+tecla */
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        FillRect(dc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
        EndPaint(h, &ps);
        return 0;
    }
    default:
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

int plat_video_open(const char *title, int w, int h, int scale, int fullscreen, int smooth)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    WNDCLASSEXW wc = { sizeof wc };
    wc.lpfnWndProc = game_wndproc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"SimpsonsGame";
    RegisterClassExW(&wc); /* falla sin daño si ya existe */

    s_src_w = w;
    s_src_h = h;
    s_smooth = smooth;
    s_closed = 0;
    s_fullscreen = 0;
    if (scale < 1)
        scale = 1;
    /* La altura de la ventana sale de la relación de aspecto (3/4 del ancho con 4:3). */
    RECT r = { 0, 0, w * scale, (w * scale * s_asp_den) / s_asp_num };
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&r, style, FALSE);
    wchar_t *wt = w32_wide(title);
    s_hwnd = CreateWindowExW(0, L"SimpsonsGame", wt ? wt : L"", style, CW_USEDEFAULT, CW_USEDEFAULT,
                             r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
    free(wt);
    if (!s_hwnd)
        return -1;
    ShowWindow(s_hwnd, SW_SHOW);
    SetForegroundWindow(s_hwnd);
    if (fullscreen)
        enter_fullscreen(1);
    if (!s_timer_period && timeBeginPeriod(1) == TIMERR_NOERROR)
        s_timer_period = 1;
    return 0;
}

void plat_video_close(void)
{
    if (s_fullscreen) {
        ShowCursor(TRUE);
        s_fullscreen = 0;
    }
    if (s_hwnd)
        DestroyWindow(s_hwnd);
    s_hwnd = NULL;
    if (s_timer_period) {
        timeEndPeriod(1);
        s_timer_period = 0;
    }
}

void plat_video_present(const uint32_t *px, int w, int h)
{
    if (!s_hwnd)
        return;
    RECT rc;
    GetClientRect(s_hwnd, &rc);
    int cw = rc.right, ch = rc.bottom;
    if (cw <= 0 || ch <= 0)
        return;
    /* Rectángulo centrado con la relación de aspecto elegida */
    int dw = cw, dh = (cw * s_asp_den) / s_asp_num;
    if (dh > ch) {
        dh = ch;
        dw = (ch * s_asp_num) / s_asp_den;
    }
    int dx = (cw - dw) / 2, dy = (ch - dh) / 2;

    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h; /* de arriba hacia abajo */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    HDC dc = GetDC(s_hwnd);
    if (dx > 0) {
        PatBlt(dc, 0, 0, dx, ch, BLACKNESS);
        PatBlt(dc, dx + dw, 0, cw - dx - dw, ch, BLACKNESS);
    }
    if (dy > 0) {
        PatBlt(dc, 0, 0, cw, dy, BLACKNESS);
        PatBlt(dc, 0, dy + dh, cw, ch - dy - dh, BLACKNESS);
    }
    SetStretchBltMode(dc, s_smooth ? HALFTONE : COLORONCOLOR);
    if (s_smooth)
        SetBrushOrgEx(dc, 0, 0, NULL);
    StretchDIBits(dc, dx, dy, dw, dh, 0, 0, w, h, px, &bi, DIB_RGB_COLORS, SRCCOPY);
    ReleaseDC(s_hwnd, dc);
}

void plat_video_set_fullscreen(int on) { enter_fullscreen(on); }
int plat_video_fullscreen(void) { return s_fullscreen; }

void plat_video_set_title(const char *title)
{
    if (!s_hwnd)
        return;
    wchar_t *wt = w32_wide(title);
    if (wt) {
        SetWindowTextW(s_hwnd, wt);
        free(wt);
    }
}

/* ------------------------------------------------------------------ */
/* Audio (waveOut con búferes en anillo)                                */
/* ------------------------------------------------------------------ */

#define AUD_BUFS 16
#define AUD_FRAMES 512

static HWAVEOUT s_wo;
static WAVEHDR s_hdr[AUD_BUFS];
static int16_t s_abuf[AUD_BUFS][AUD_FRAMES * 2];
static int s_acur, s_afill;

int plat_audio_open(int rate)
{
    WAVEFORMATEX fmt;
    memset(&fmt, 0, sizeof fmt);
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 2;
    fmt.nSamplesPerSec = (DWORD)rate;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = 4;
    fmt.nAvgBytesPerSec = (DWORD)rate * 4;
    if (waveOutOpen(&s_wo, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        s_wo = NULL;
        return -1;
    }
    memset(s_hdr, 0, sizeof s_hdr);
    for (int i = 0; i < AUD_BUFS; i++) {
        s_hdr[i].lpData = (LPSTR)s_abuf[i];
        s_hdr[i].dwBufferLength = AUD_FRAMES * 4;
        waveOutPrepareHeader(s_wo, &s_hdr[i], sizeof(WAVEHDR));
        s_hdr[i].dwFlags |= WHDR_DONE; /* libre */
    }
    s_acur = 0;
    s_afill = 0;
    return 0;
}

void plat_audio_close(void)
{
    if (!s_wo)
        return;
    waveOutReset(s_wo);
    for (int i = 0; i < AUD_BUFS; i++)
        waveOutUnprepareHeader(s_wo, &s_hdr[i], sizeof(WAVEHDR));
    waveOutClose(s_wo);
    s_wo = NULL;
}

void plat_audio_write(const int16_t *stereo, int frames)
{
    if (!s_wo)
        return;
    while (frames > 0) {
        WAVEHDR *hd = &s_hdr[s_acur];
        if (!(hd->dwFlags & WHDR_DONE))
            return; /* cola llena: se descarta el resto */
        int n = AUD_FRAMES - s_afill;
        if (n > frames)
            n = frames;
        memcpy(&s_abuf[s_acur][s_afill * 2], stereo, (size_t)n * 4);
        s_afill += n;
        stereo += n * 2;
        frames -= n;
        if (s_afill == AUD_FRAMES) {
            hd->dwFlags &= ~(DWORD)WHDR_DONE;
            waveOutWrite(s_wo, hd, sizeof(WAVEHDR));
            s_acur = (s_acur + 1) % AUD_BUFS;
            s_afill = 0;
        }
    }
}

int plat_audio_queued(void)
{
    if (!s_wo)
        return 0;
    int q = s_afill;
    for (int i = 0; i < AUD_BUFS; i++)
        if (i != s_acur && !(s_hdr[i].dwFlags & WHDR_DONE))
            q += AUD_FRAMES;
    return q;
}

/* ------------------------------------------------------------------ */
/* Entrada                                                              */
/* ------------------------------------------------------------------ */

static uint8_t s_kcur[PK_COUNT], s_kprev[PK_COUNT];

typedef struct {
    WORD wButtons;
    BYTE bLeftTrigger, bRightTrigger;
    SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY;
} XPad;
typedef struct {
    DWORD dwPacketNumber;
    XPad Gamepad;
} XState;
typedef DWORD(WINAPI *XInputGetStateFn)(DWORD, XState *);

static XInputGetStateFn s_xget;
static int s_xinit;
static uint32_t s_pad[PLAT_MAX_PADS];
static double s_pad_retry[PLAT_MAX_PADS];

static void xinput_load(void)
{
    static const char *const dlls[] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };
    s_xinit = 1;
    for (int i = 0; i < 3 && !s_xget; i++) {
        HMODULE m = LoadLibraryA(dlls[i]);
        if (m)
            s_xget = (XInputGetStateFn)(void (*)(void))GetProcAddress(m, "XInputGetState");
    }
}

static void poll_pads(void)
{
    if (!s_xinit)
        xinput_load();
    if (!s_xget)
        return;
    double now = plat_time();
    for (int i = 0; i < PLAT_MAX_PADS; i++) {
        if (now < s_pad_retry[i])
            continue;
        XState st;
        if (s_xget((DWORD)i, &st) != ERROR_SUCCESS) {
            s_pad[i] = 0;
            s_pad_retry[i] = now + 2.0; /* consultar un mando ausente es lento */
            continue;
        }
        WORD b = st.Gamepad.wButtons;
        uint32_t v = 0;
        if (b & 0x0001) v |= PAD_UP;
        if (b & 0x0002) v |= PAD_DOWN;
        if (b & 0x0004) v |= PAD_LEFT;
        if (b & 0x0008) v |= PAD_RIGHT;
        if (b & 0x0010) v |= PAD_START;
        if (b & 0x0020) v |= PAD_BACK;
        if (b & 0x0100) v |= PAD_LB;
        if (b & 0x0200) v |= PAD_RB;
        if (b & 0x1000) v |= PAD_A;
        if (b & 0x2000) v |= PAD_B;
        if (b & 0x4000) v |= PAD_X;
        if (b & 0x8000) v |= PAD_Y;
        const int dz = 12000;
        if (st.Gamepad.sThumbLX < -dz) v |= PAD_LEFT;
        if (st.Gamepad.sThumbLX > dz) v |= PAD_RIGHT;
        if (st.Gamepad.sThumbLY > dz) v |= PAD_UP;
        if (st.Gamepad.sThumbLY < -dz) v |= PAD_DOWN;
        s_pad[i] = v;
    }
}

int plat_pump_events(void)
{
    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT)
            s_closed = 1;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    memcpy(s_kprev, s_kcur, sizeof s_kcur);
    int active = s_hwnd && GetForegroundWindow() == s_hwnd;
    for (int pk = 1; pk < PK_COUNT; pk++) {
        int vk = w32_pk_to_vk(pk);
        s_kcur[pk] = (uint8_t)(active && vk && (GetAsyncKeyState(vk) & 0x8000));
    }
    if (active)
        poll_pads();
    else
        memset(s_pad, 0, sizeof s_pad);
    return !s_closed;
}

int plat_key_down(int key)
{
    return key > 0 && key < PK_COUNT && s_kcur[key];
}

int plat_key_pressed(int key)
{
    return key > 0 && key < PK_COUNT && s_kcur[key] && !s_kprev[key];
}

uint32_t plat_pad_buttons(int index)
{
    return (index >= 0 && index < PLAT_MAX_PADS) ? s_pad[index] : 0;
}

/* ------------------------------------------------------------------ */
/* Varios                                                               */
/* ------------------------------------------------------------------ */

void plat_message(const char *title, const char *text, int is_error)
{
    wchar_t *wt = w32_wide(title), *wx = w32_wide(text);
    MessageBoxW(s_hwnd, wx ? wx : L"", wt ? wt : L"", MB_OK | (is_error ? MB_ICONERROR : MB_ICONINFORMATION));
    free(wt);
    free(wx);
}

int plat_exe_dir(char *buf, int len)
{
    wchar_t w[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, w, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return -1;
    while (n > 0 && w[n - 1] != L'\\' && w[n - 1] != L'/')
        n--;
    if (n > 0)
        n--;
    w[n] = 0;
    w32_utf8(w, buf, len);
    return 0;
}

int plat_make_dir(const char *path)
{
    wchar_t *w = w32_wide(path);
    BOOL ok = w && (CreateDirectoryW(w, NULL) || GetLastError() == ERROR_ALREADY_EXISTS);
    free(w);
    return ok ? 0 : -1;
}

const char *plat_path_sep(void) { return "\\"; }

/* ------------------------------------------------------------------ */
/* Punto de entrada                                                     */
/* ------------------------------------------------------------------ */

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    (void)inst, (void)prev, (void)cmd, (void)show;
    int argc = 0;
    LPWSTR *wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
    char **argv = (char **)calloc((size_t)argc + 1, sizeof(char *));
    for (int i = 0; i < argc && argv; i++) {
        argv[i] = (char *)malloc(1024);
        if (argv[i])
            w32_utf8(wargv[i], argv[i], 1024);
    }
    LocalFree(wargv);
    int r = app_main(argc, argv);
    for (int i = 0; i < argc && argv; i++)
        free(argv[i]);
    free(argv);
    return r;
}
