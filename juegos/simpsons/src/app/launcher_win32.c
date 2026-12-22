/*
 * Launcher Win32: carpeta de ROMs, video, sonido, modo de CPU y controles.
 * Ventana creada a mano (sin plantillas de diálogo) con controles comunes.
 */
#include "../platform/win32_util.h"
#include "launcher.h"
#include "../platform/platform.h"
#include "../cpu/kruntime.h"
#include "soundtest.h"
#include "../machine/settings.h"
#include "../machine/simpsons.h"
#include "../machine/romsets.h"
#include "../mods/mods_flags.h"
#include <commctrl.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VER_ROW 34 /* alto extra del grupo de ROMs por la fila «Versión del juego» */

enum {
    ID_ROMDIR = 100, ID_BROWSE, ID_ROMSTATUS, ID_SCALE, ID_FULL, ID_SMOOTH, ID_AUDIO, ID_VOLUME,
    ID_VOLLABEL, ID_MODE, ID_MODEINFO, ID_PLAYER, ID_KEYLIST, ID_KEYSET, ID_KEYDEF, ID_KEYHINT,
    ID_PLAY, ID_QUIT, ID_SOUNDTEST, ID_NEWGAME, ID_SETTINGS, ID_MODS, ID_WIDE, ID_VERSION
};

static Config *s_cfg;
static Config s_work;
static HWND s_win;
static HFONT s_font, s_font_title;
static int s_result, s_done;
static int s_capture = -1; /* acción que espera una tecla */
static int s_has_interp;
static int s_can_resume; /* hay una partida suspendida */
static char s_session_set[32]; /* versión de la partida suspendida (la de cfg al abrir el launcher) */
static int s_no_versions;      /* no hay ninguna versión jugable en la carpeta de ROMs */
static double s_ui; /* escala por DPI */

static const wchar_t *const s_mode_names[4] = {
    L"Recompilado (solo código nativo)",
    L"Descubrimiento (recompilado + intérprete)",
    L"Intérprete (referencia, lento)",
    L"Validación (compara ambos, lento)",
};
static const wchar_t *const s_mode_info[4] = {
    L"Ejecuta únicamente el código C generado. Si el juego llega a código que no se "
    L"recompiló, se detiene y te avisa.",
    L"Usa el código recompilado y, si falta algo, lo interpreta y lo anota en el archivo de "
    L"cobertura. Vuelve a compilar para incorporarlo.",
    L"Ejecuta todo con el intérprete generado a partir de la misma tabla de opcodes.",
    L"Ejecuta cada bloque recompilado y lo repite en el intérprete; se detiene ante "
    L"cualquier diferencia.",
};

static int px(int v) { return (int)(v * s_ui + 0.5); }

static HWND ctl(const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, px(x), px(y), px(w), px(h),
                             s_win, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)s_font, TRUE);
    return c;
}

static HWND item(int id) { return GetDlgItem(s_win, id); }

static void set_text_utf8(int id, const char *s)
{
    wchar_t *w = w32_wide(s);
    if (w) {
        SetWindowTextW(item(id), w);
        free(w);
    }
}

/* Id de la versión elegida en el combo ("" si no hay ninguna). */
static const char *selected_set_id(void)
{
    int sel = (int)SendMessageW(item(ID_VERSION), CB_GETCURSEL, 0, 0);
    if (sel < 0)
        return "";
    LRESULT d = SendMessageW(item(ID_VERSION), CB_GETITEMDATA, (WPARAM)sel, 0);
    const RomSet *rs = d == CB_ERR ? NULL : romset_get((int)d);
    return rs ? rs->id : "";
}

/* ¿El botón principal retoma la partida suspendida? Solo si es de la versión que está elegida. */
static int resume_active(void)
{
    return s_can_resume && !strcmp(s_session_set, selected_set_id());
}

static void update_play_buttons(void)
{
    int resume = resume_active();
    SetWindowTextW(item(ID_PLAY), resume ? L"Continuar" : L"Jugar");
    if (item(ID_NEWGAME))
        ShowWindow(item(ID_NEWGAME), resume ? SW_SHOW : SW_HIDE);
    EnableWindow(item(ID_PLAY), !s_no_versions);
#ifndef SIMPSONS_NO_MODS
    /* los ganchos de los mods son del set principal: las demás versiones juegan sin mods */
    BOOL mods_ok = !strcmp(selected_set_id(), romset_get(ROMSET_PARENT)->id);
    EnableWindow(item(ID_MODS), mods_ok);
    SetWindowTextW(item(ID_MODS), mods_ok ? L"Mods…" : L"Mods (no disponibles)");
#endif
}

/* Llena el combo con las versiones jugables de la carpeta de ROMs: las que tienen todos sus archivos y
 * están recompiladas en este programa. Conserva la elección si sigue disponible. */
static void fill_versions(void)
{
    wchar_t wdir[512];
    char dir[1024];
    int idx[32];
    GetWindowTextW(item(ID_ROMDIR), wdir, 512);
    w32_utf8(wdir, dir, sizeof dir);
    HWND cb = item(ID_VERSION);
    const char *keep = (int)SendMessageW(cb, CB_GETCOUNT, 0, 0) > 0 ? selected_set_id() : s_work.game_set;
    char keep_id[32];
    snprintf(keep_id, sizeof keep_id, "%s", keep);
    SendMessageW(cb, CB_RESETCONTENT, 0, 0);
    int n = machine_available_sets(dir, idx, 32);
    int sel = 0;
    for (int i = 0; i < n; i++) {
        wchar_t *w = w32_wide(romset_get(idx[i])->title);
        int pos = (int)SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)(w ? w : L""));
        SendMessageW(cb, CB_SETITEMDATA, (WPARAM)pos, (LPARAM)idx[i]);
        free(w);
    }
    /* la elegida si sigue disponible; si no, la principal; si tampoco, la primera */
    for (int i = 0; i < n; i++)
        if (!strcmp(romset_get(idx[i])->id, keep_id))
            sel = i;
    if (n > 0 && strcmp(romset_get(idx[sel])->id, keep_id))
        for (int i = 0; i < n; i++)
            if (idx[i] == ROMSET_PARENT)
                sel = i;
    s_no_versions = n == 0;
    if (n == 0)
        SendMessageW(cb, CB_SETITEMDATA, (WPARAM)SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)L"(ninguna versión completa en esta carpeta)"), (LPARAM)-1);
    SendMessageW(cb, CB_SETCURSEL, (WPARAM)sel, 0);
    EnableWindow(cb, n > 0);

    /* cuántas más tienen ROMs pero no están recompiladas en este programa */
    int not_built = 0;
    for (int i = 0; i < romset_count(); i++) {
        char why[160];
        if (!kruntime_has_set(romset_get(i)->id) && romset_check(dir, i, why, sizeof why) == 0)
            not_built++;
    }
    wchar_t t[200];
    if (n == 0)
        _snwprintf(t, 200, L"No se encuentran las ROMs de ninguna versión del juego en esa carpeta.");
    else if (n == 1)
        _snwprintf(t, 200, L"Se encontró 1 versión jugable.%ls", not_built ? L" Hay otras con ROMs que no están recompiladas." : L"");
    else
        _snwprintf(t, 200, L"Se encontraron %d versiones jugables.%ls", n, not_built ? L" Hay otras con ROMs que no están recompiladas." : L"");
    t[199] = 0;
    SetWindowTextW(item(ID_ROMSTATUS), t);
    update_play_buttons();
}

static void update_rom_status(void)
{
    if (item(ID_VERSION))
        fill_versions();
}

static void fill_keys(void)
{
    int p = (int)SendMessageW(item(ID_PLAYER), CB_GETCURSEL, 0, 0);
    if (p < 0)
        p = 0;
    int sel = (int)SendMessageW(item(ID_KEYLIST), LB_GETCURSEL, 0, 0);
    SendMessageW(item(ID_KEYLIST), LB_RESETCONTENT, 0, 0);
    for (int a = 0; a < ACT_COUNT; a++) {
        char line[96];
        snprintf(line, sizeof line, "%s\t%s", g_action_names[a], key_name(s_work.keys[p][a]));
        wchar_t *w = w32_wide(line);
        SendMessageW(item(ID_KEYLIST), LB_ADDSTRING, 0, (LPARAM)w);
        free(w);
    }
    SendMessageW(item(ID_KEYLIST), LB_SETCURSEL, sel < 0 ? 0 : sel, 0);
}

static void update_mode_info(void)
{
    int m = (int)SendMessageW(item(ID_MODE), CB_GETCURSEL, 0, 0);
    SetWindowTextW(item(ID_MODEINFO), s_mode_info[m < 0 ? 0 : m]);
}

static void update_volume_label(void)
{
    wchar_t t[32];
    int v = (int)SendMessageW(item(ID_VOLUME), TBM_GETPOS, 0, 0);
    _snwprintf(t, 32, L"Volumen: %d %%", v);
    t[31] = 0;
    SetWindowTextW(item(ID_VOLLABEL), t);
}

static void browse(void)
{
    BROWSEINFOW bi;
    memset(&bi, 0, sizeof bi);
    bi.hwndOwner = s_win;
    bi.lpszTitle = L"Elige la carpeta que contiene las ROMs del set simpsons";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (pidl) {
        wchar_t dir[MAX_PATH];
        if (SHGetPathFromIDListW(pidl, dir))
            SetWindowTextW(item(ID_ROMDIR), dir);
        CoTaskMemFree((void *)pidl);
        update_rom_status();
    }
}

static void start_capture(void)
{
    int a = (int)SendMessageW(item(ID_KEYLIST), LB_GETCURSEL, 0, 0);
    if (a < 0)
        return;
    s_capture = a;
    char t[160];
    snprintf(t, sizeof t, "Presiona la tecla para «%s» (Esc cancela).", g_action_names[a]);
    set_text_utf8(ID_KEYHINT, t);
    SetFocus(item(ID_KEYLIST));
}

static void end_capture(int pk)
{
    if (s_capture >= 0 && pk != PK_NONE) {
        int p = (int)SendMessageW(item(ID_PLAYER), CB_GETCURSEL, 0, 0);
        s_work.keys[p < 0 ? 0 : p][s_capture] = pk;
        fill_keys();
    }
    s_capture = -1;
    SetWindowTextW(item(ID_KEYHINT), L"Doble clic o «Cambiar tecla» para asignar. Los mandos XInput "
                                     L"se asignan solos: mando 1 = jugador 1, etc.");
}

static void collect(void)
{
    wchar_t wdir[512];
    GetWindowTextW(item(ID_ROMDIR), wdir, 512);
    w32_utf8(wdir, s_work.rom_dir, sizeof s_work.rom_dir);
    s_work.scale = (int)SendMessageW(item(ID_SCALE), CB_GETCURSEL, 0, 0) + 1;
    s_work.fullscreen = SendMessageW(item(ID_FULL), BM_GETCHECK, 0, 0) == BST_CHECKED;
    s_work.smooth = SendMessageW(item(ID_SMOOTH), BM_GETCHECK, 0, 0) == BST_CHECKED;
    s_work.wide = SendMessageW(item(ID_WIDE), BM_GETCHECK, 0, 0) == BST_CHECKED;
    s_work.audio = SendMessageW(item(ID_AUDIO), BM_GETCHECK, 0, 0) == BST_CHECKED;
    s_work.volume = (int)SendMessageW(item(ID_VOLUME), TBM_GETPOS, 0, 0);
    int m = (int)SendMessageW(item(ID_MODE), CB_GETCURSEL, 0, 0);
    s_work.mode = m < 0 ? KMODE_RECOMP : m;
    if (selected_set_id()[0])
        snprintf(s_work.game_set, sizeof s_work.game_set, "%s", selected_set_id());
}

/* ------------------------------------------------------------------ */
/* Prueba de sonido                                                     */
/* ------------------------------------------------------------------ */

enum { ST_LIST = 300, ST_PLAY, ST_STOP, ST_PREV, ST_NEXT, ST_CLOSE, ST_STATUS, ST_TIMER = 1 };

static HWND s_st;          /* ventana de la prueba de sonido */
static int s_st_done;
static int s_st_volume;
static int s_st_playing = -1; /* índice de lo último que se mandó */
static int s_st_was_loud;

static HWND st_ctl(const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, px(x), px(y), px(w), px(h),
                             s_st, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)s_font, TRUE);
    return c;
}

static void st_status(const char *s)
{
    wchar_t *w = w32_wide(s);
    if (w) {
        SetWindowTextW(GetDlgItem(s_st, ST_STATUS), w);
        free(w);
    }
}

static void st_update_status(int loud)
{
    char t[200], name[80];
    const char *err = soundtest_error();
    if (err) {
        snprintf(t, sizeof t, "Error: %s", err);
        st_status(t);
        return;
    }
    if (s_st_playing < 0) {
        st_status("Elige una pieza y presiona «Reproducir» (o doble clic).");
        return;
    }
    soundtest_entry_name(soundtest_entry(s_st_playing), name, sizeof name);
    snprintf(t, sizeof t, "%s: %s", loud ? "Sonando" : "Terminó", name);
    st_status(t);
}

static void st_play(int idx)
{
    if (idx < 0 || idx >= soundtest_count())
        return;
    SendMessageW(GetDlgItem(s_st, ST_LIST), LB_SETCURSEL, (WPARAM)idx, 0);
    soundtest_play(idx);
    s_st_playing = idx;
    s_st_was_loud = 1;
    st_update_status(1);
}

static LRESULT CALLBACK soundtest_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        int sel = (int)SendMessageW(GetDlgItem(h, ST_LIST), LB_GETCURSEL, 0, 0);
        switch (id) {
        case ST_LIST: if (code == LBN_DBLCLK) st_play(sel); return 0;
        case ST_PLAY: case IDOK: st_play(sel < 0 ? 0 : sel); return 0;
        case ST_PREV: st_play(sel > 0 ? sel - 1 : 0); return 0;
        case ST_NEXT: st_play(sel + 1 < soundtest_count() ? sel + 1 : sel); return 0;
        case ST_STOP:
            soundtest_stop();
            s_st_playing = -1;
            st_update_status(0);
            return 0;
        case ST_CLOSE: case IDCANCEL: s_st_done = 1; return 0;
        default: break;
        }
        break;
    }
    case WM_TIMER: {
        int loud = soundtest_pump(s_st_volume);
        if (loud != s_st_was_loud || soundtest_error()) {
            s_st_was_loud = loud;
            st_update_status(loud);
        }
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_CLOSE:
        s_st_done = 1;
        return 0;
    default:
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static void run_soundtest(void)
{
    char err[512] = "";
    collect();
    SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_WAIT));
    if (soundtest_open(s_work.rom_dir, s_work.game_set, s_work.mode, err, sizeof err)) {
        wchar_t *w = w32_wide(err);
        MessageBoxW(s_win, w ? w : L"", L"Prueba de sonido", MB_OK | MB_ICONERROR);
        free(w);
        return;
    }
    s_st_volume = s_work.volume;

    HINSTANCE inst = GetModuleHandleW(NULL);
    static int registered;
    if (!registered) {
        WNDCLASSEXW wc = { sizeof wc };
        wc.lpfnWndProc = soundtest_wndproc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
        wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
        wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
        wc.lpszClassName = L"SimpsonsSoundTest";
        RegisterClassExW(&wc);
        registered = 1;
    }
    const int W = 420, H = 470;
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    RECT r = { 0, 0, px(W), px(H) };
    AdjustWindowRect(&r, style, FALSE);
    RECT pr;
    GetWindowRect(s_win, &pr);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    s_st = CreateWindowExW(WS_EX_CONTROLPARENT | WS_EX_DLGMODALFRAME, L"SimpsonsSoundTest",
                           L"Prueba de sonido y música", style,
                           pr.left + ((pr.right - pr.left) - ww) / 2, pr.top + px(60), ww, wh, s_win, NULL, inst, NULL);
    if (!s_st) {
        soundtest_close();
        return;
    }
    st_ctl(L"STATIC", L"Reproduce la música y los efectos del juego con el Z80 y los chips de sonido "
                      L"(YM2151 y K053260), sin el resto de la máquina.",
           SS_LEFT, 14, 10, W - 28, 36, 0);
    HWND lb = st_ctl(L"LISTBOX", L"", WS_TABSTOP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY, 14, 52, W - 28, 300, ST_LIST);
    for (int i = 0; i < soundtest_count(); i++) {
        char name[80];
        soundtest_entry_name(soundtest_entry(i), name, sizeof name);
        wchar_t *w = w32_wide(name);
        SendMessageW(lb, LB_ADDSTRING, 0, (LPARAM)w);
        free(w);
    }
    SendMessageW(lb, LB_SETCURSEL, 0, 0);
    int y = 360;
    st_ctl(L"BUTTON", L"◀", WS_TABSTOP | BS_PUSHBUTTON, 14, y, 40, 30, ST_PREV);
    st_ctl(L"BUTTON", L"Reproducir", WS_TABSTOP | BS_DEFPUSHBUTTON, 60, y, 110, 30, ST_PLAY);
    st_ctl(L"BUTTON", L"▶", WS_TABSTOP | BS_PUSHBUTTON, 176, y, 40, 30, ST_NEXT);
    st_ctl(L"BUTTON", L"Detener", WS_TABSTOP | BS_PUSHBUTTON, 222, y, 90, 30, ST_STOP);
    st_ctl(L"BUTTON", L"Cerrar", WS_TABSTOP | BS_PUSHBUTTON, W - 14 - 90, y, 90, 30, ST_CLOSE);
    st_ctl(L"STATIC", L"", SS_LEFT, 14, y + 42, W - 28, 20, ST_STATUS);
    {
        char t[160];
        snprintf(t, sizeof t, "Volumen: %d %% (se ajusta en el launcher)%s%s", s_st_volume, err[0] ? " · " : "",
                 err);
        HWND c = st_ctl(L"STATIC", L"", SS_LEFT, 14, y + 66, W - 28, 36, 0);
        wchar_t *w = w32_wide(t);
        SetWindowTextW(c, w);
        free(w);
    }
    s_st_playing = -1;
    s_st_was_loud = 0;
    st_update_status(0);

    EnableWindow(s_win, FALSE);
    ShowWindow(s_st, SW_SHOW);
    SetFocus(lb);
    SetTimer(s_st, ST_TIMER, 10, NULL);
    s_st_done = 0;
    MSG msg;
    while (!s_st_done && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(s_st, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    KillTimer(s_st, ST_TIMER);
    soundtest_close();
    EnableWindow(s_win, TRUE);
    DestroyWindow(s_st);
    s_st = NULL;
    SetForegroundWindow(s_win);
}

/* ------------------------------------------------------------------ */
/* Ajustes del juego (EEPROM)                                           */
/* ------------------------------------------------------------------ */

enum { GS_COMBO0 = 400, GS_RESET = 420, GS_OK, GS_CANCEL };

static HWND s_gs;                  /* ventana de ajustes del juego */
static int s_gs_done, s_gs_ok;
static uint8_t s_gs_nv[SETTINGS_EEPROM_SIZE];
static uint8_t s_gs_factory[SETTINGS_EEPROM_SIZE]; /* EEPROM de fábrica de la versión elegida */

static void gs_nvram_path(char *dir, int dlen, char *path, int plen)
{
    char exe[512];
    if (plat_exe_dir(exe, sizeof exe))
        snprintf(exe, sizeof exe, ".");
    snprintf(dir, (size_t)dlen, "%s%snvram", exe, plat_path_sep());
    snprintf(path, (size_t)plen, "%s%s%s.nv", dir, plat_path_sep(), s_work.game_set); /* una EEPROM por versión */
}

static void gs_fill(void)
{
    for (int i = 0; i < settings_count(); i++)
        SendMessageW(GetDlgItem(s_gs, GS_COMBO0 + i), CB_SETCURSEL, (WPARAM)settings_get(s_gs_nv, i), 0);
}

static void gs_collect(void)
{
    for (int i = 0; i < settings_count(); i++) {
        int v = (int)SendMessageW(GetDlgItem(s_gs, GS_COMBO0 + i), CB_GETCURSEL, 0, 0);
        if (v >= 0)
            settings_set(s_gs_nv, i, v);
    }
    settings_fix_checksum(s_gs_nv);
}

static LRESULT CALLBACK gamesettings_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case GS_RESET:
            gs_collect();
            settings_reset_values_from(s_gs_nv, s_gs_factory);
            gs_fill();
            return 0;
        case GS_OK: case IDOK:
            gs_collect();
            s_gs_ok = 1;
            s_gs_done = 1;
            return 0;
        case GS_CANCEL: case IDCANCEL:
            s_gs_done = 1;
            return 0;
        default:
            break;
        }
        break;
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_CLOSE:
        s_gs_done = 1;
        return 0;
    default:
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static HWND gs_ctl(const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, px(x), px(y), px(w), px(h),
                             s_gs, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)s_font, TRUE);
    return c;
}

/* ------------------------------------------------------------------ */
/* Mods                                                                */
/* ------------------------------------------------------------------ */

enum { MD_LIVES = 450, MD_INVINCIBLE, MD_STAGE, MD_OK, MD_CANCEL };

static LRESULT CALLBACK mods_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case MD_OK: case IDOK:
            s_gs_ok = 1;
            s_gs_done = 1;
            return 0;
        case MD_CANCEL: case IDCANCEL:
            s_gs_done = 1;
            return 0;
        default:
            break;
        }
        break;
    case WM_CTLCOLORSTATIC:
        SetBkMode((HDC)wp, TRANSPARENT);
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_CLOSE:
        s_gs_done = 1;
        return 0;
    default:
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

/* Edita s_work.mods / s_work.mod_stage; se guardan en simpsons.ini con lo demás. */
static void run_mods(void)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    static int registered;
    if (!registered) {
        WNDCLASSEXW wc = { sizeof wc };
        wc.lpfnWndProc = mods_wndproc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
        wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
        wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
        wc.lpszClassName = L"SimpsonsMods";
        RegisterClassExW(&wc);
        registered = 1;
    }
    const int W = 400, H = 236;
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    RECT r = { 0, 0, px(W), px(H) };
    AdjustWindowRect(&r, style, FALSE);
    RECT pr;
    GetWindowRect(s_win, &pr);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    s_gs = CreateWindowExW(WS_EX_CONTROLPARENT | WS_EX_DLGMODALFRAME, L"SimpsonsMods", L"Mods", style,
                           pr.left + ((pr.right - pr.left) - ww) / 2, pr.top + px(120), ww, wh, s_win, NULL, inst, NULL);
    if (!s_gs)
        return;
    gs_ctl(L"STATIC", L"Cambian el juego original. Apagados, el juego se comporta exactamente como el arcade.",
           SS_LEFT, 14, 10, W - 28, 36, 0);
    HWND first = gs_ctl(L"BUTTON", L"Vidas infinitas", WS_TABSTOP | BS_AUTOCHECKBOX, 14, 52, 200, 22, MD_LIVES);
    gs_ctl(L"BUTTON", L"Invencibilidad", WS_TABSTOP | BS_AUTOCHECKBOX, 14, 80, 200, 22, MD_INVINCIBLE);
    gs_ctl(L"STATIC", L"Empezar en el nivel:", SS_LEFT, 14, 114, 140, 18, 0);
    HWND cb = gs_ctl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 160, 110, 120, 220, MD_STAGE);
    for (int i = 1; i <= 8; i++) {
        wchar_t t[24];
        _snwprintf(t, 24, L"%d%ls", i, i == 1 ? L" (normal)" : L"");
        t[23] = 0;
        SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)t);
    }
    int stage = (s_work.mods & MOD_STAGE) ? s_work.mod_stage : 1;
    if (stage < 1 || stage > 8)
        stage = 1;
    SendMessageW(cb, CB_SETCURSEL, (WPARAM)(stage - 1), 0);
    SendMessageW(GetDlgItem(s_gs, MD_LIVES), BM_SETCHECK, (s_work.mods & MOD_LIVES) ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(GetDlgItem(s_gs, MD_INVINCIBLE), BM_SETCHECK,
                 (s_work.mods & MOD_INVINCIBLE) ? BST_CHECKED : BST_UNCHECKED, 0);
    gs_ctl(L"STATIC", L"También se cambian en el juego: Esc > «Mods». No se guardan en los estados, y el modo "
                      L"de validación los ignora.",
           SS_LEFT, 14, 144, W - 28, 36, 0);
    int by = H - 14 - 30;
    gs_ctl(L"BUTTON", L"Aceptar", WS_TABSTOP | BS_DEFPUSHBUTTON, W - 14 - 90 - 8 - 90, by, 90, 30, MD_OK);
    gs_ctl(L"BUTTON", L"Cancelar", WS_TABSTOP | BS_PUSHBUTTON, W - 14 - 90, by, 90, 30, MD_CANCEL);

    EnableWindow(s_win, FALSE);
    ShowWindow(s_gs, SW_SHOW);
    SetFocus(first);
    s_gs_done = 0;
    s_gs_ok = 0;
    MSG msg;
    while (!s_gs_done && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(s_gs, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (s_gs_ok) {
        unsigned m = 0;
        if (SendMessageW(GetDlgItem(s_gs, MD_LIVES), BM_GETCHECK, 0, 0) == BST_CHECKED)
            m |= MOD_LIVES;
        if (SendMessageW(GetDlgItem(s_gs, MD_INVINCIBLE), BM_GETCHECK, 0, 0) == BST_CHECKED)
            m |= MOD_INVINCIBLE;
        int st = (int)SendMessageW(cb, CB_GETCURSEL, 0, 0) + 1;
        if (st > 1)
            m |= MOD_STAGE;
        s_work.mods = m;
        s_work.mod_stage = st > 1 ? st : 1;
    }
    EnableWindow(s_win, TRUE);
    DestroyWindow(s_gs);
    s_gs = NULL;
    SetForegroundWindow(s_win);
}

/* Edita nvram/<set>.nv de la versión elegida (se crea con los valores de fábrica si no existe). */
static void run_game_settings(void)
{
    char dir[600], path[700];
    uint8_t orig[SETTINGS_EEPROM_SIZE];
    collect(); /* para saber la versión elegida y la carpeta de ROMs */
    int set = romset_find(s_work.game_set);
    if (set < 0 || machine_factory_nvram(s_work.rom_dir, set, s_gs_factory))
        settings_factory(s_gs_factory); /* sin el archivo de fábrica de la versión: valores del set principal */
    gs_nvram_path(dir, sizeof dir, path, sizeof path);
    int exists = settings_read_file(path, s_gs_nv) == 0;
    if (!exists)
        memcpy(s_gs_nv, s_gs_factory, sizeof s_gs_nv);
    memcpy(orig, s_gs_nv, sizeof orig);
    wchar_t wtitle[160], wnote[420];
    {
        const RomSet *rs = romset_get(set);
        const char *t = rs ? strchr(rs->title, 0x28) : NULL; /* «(» */
        char tt[128];
        snprintf(tt, sizeof tt, "Ajustes del juego — %s", t ? t + 1 : "");
        size_t n = strlen(tt);
        if (t && n && tt[n - 1] == 0x29)
            tt[n - 1] = 0;
        wchar_t *w = w32_wide(tt);
        _snwprintf(wtitle, 160, L"%ls", w ? w : L"Ajustes del juego");
        wtitle[159] = 0;
        free(w);
        wchar_t *wid = w32_wide(s_work.game_set);
        _snwprintf(wnote, 420,
                   resume_active()
                   ? L"Hay una partida suspendida: si cambias algún ajuste se descartará y «Jugar» empezará una partida "
                     L"nueva con los ajustes nuevos."
                   : L"Los cambios se guardan en nvram\\%ls.nv y se usan en la próxima partida nueva. En el juego, "
                     L"Esc > «Ajustes del juego» los cambia y reinicia al instante.",
                   wid ? wid : L"");
        wnote[419] = 0;
        free(wid);
    }

    HINSTANCE inst = GetModuleHandleW(NULL);
    static int registered;
    if (!registered) {
        WNDCLASSEXW wc = { sizeof wc };
        wc.lpfnWndProc = gamesettings_wndproc;
        wc.hInstance = inst;
        wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
        wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
        wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
        wc.lpszClassName = L"SimpsonsGameSettings";
        RegisterClassExW(&wc);
        registered = 1;
    }
    const int W = 440, H = 424;
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
    RECT r = { 0, 0, px(W), px(H) };
    AdjustWindowRect(&r, style, FALSE);
    RECT pr;
    GetWindowRect(s_win, &pr);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    s_gs = CreateWindowExW(WS_EX_CONTROLPARENT | WS_EX_DLGMODALFRAME, L"SimpsonsGameSettings",
                           wtitle, style,
                           pr.left + ((pr.right - pr.left) - ww) / 2, pr.top + px(60), ww, wh, s_win, NULL, inst, NULL);
    if (!s_gs)
        return;
    gs_ctl(L"STATIC", L"Son los ajustes que el arcade guarda en su EEPROM (en el modo de prueba, opciones 7 y 8). "
                      L"El juego los lee al arrancar.", SS_LEFT, 14, 10, W - 28, 36, 0);
    HWND first = NULL;
    for (int i = 0; i < settings_count(); i++) {
        const SettingDef *d = settings_def(i);
        int y = 54 + i * 32;
        wchar_t *wl = w32_wide(d->label);
        gs_ctl(L"STATIC", wl ? wl : L"", SS_LEFT, 14, y + 4, 170, 18, 0);
        free(wl);
        HWND cb = gs_ctl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 190, y, W - 190 - 14, 220,
                         GS_COMBO0 + i);
        for (int k = 0; k < d->count; k++) {
            wchar_t *wn = w32_wide(d->names[k]);
            SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)(wn ? wn : L""));
            free(wn);
        }
        if (!first)
            first = cb;
    }
    gs_fill();
    gs_ctl(L"STATIC", wnote, SS_LEFT, 14, 54 + 8 * 32 + 6, W - 28, 52, 0);
    int by = H - 14 - 30;
    gs_ctl(L"BUTTON", L"Restablecer valores de fábrica", WS_TABSTOP | BS_PUSHBUTTON, 14, by, 210, 30, GS_RESET);
    gs_ctl(L"BUTTON", L"Aceptar", WS_TABSTOP | BS_DEFPUSHBUTTON, W - 14 - 90 - 8 - 90, by, 90, 30, GS_OK);
    gs_ctl(L"BUTTON", L"Cancelar", WS_TABSTOP | BS_PUSHBUTTON, W - 14 - 90, by, 90, 30, GS_CANCEL);

    EnableWindow(s_win, FALSE);
    ShowWindow(s_gs, SW_SHOW);
    SetFocus(first);
    s_gs_done = 0;
    s_gs_ok = 0;
    MSG msg;
    while (!s_gs_done && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(s_gs, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(s_win, TRUE);
    DestroyWindow(s_gs);
    s_gs = NULL;
    SetForegroundWindow(s_win);

    if (!s_gs_ok)
        return;
    int changed = memcmp(orig, s_gs_nv, sizeof orig) != 0;
    if (!changed && exists)
        return;
    plat_make_dir(dir);
    if (settings_write_file(path, s_gs_nv)) {
        MessageBoxW(s_win, L"No se pudo guardar el archivo de ajustes de la carpeta nvram.", L"Ajustes del juego", MB_OK | MB_ICONERROR);
        return;
    }
    if (changed && resume_active()) {
        /* la partida suspendida queda descartada (main.c lo comprueba al comparar la EEPROM) */
        s_can_resume = 0;
        update_play_buttons();
    }
}

static LRESULT CALLBACK launcher_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        switch (id) {
        case ID_BROWSE: browse(); return 0;
        case ID_ROMDIR: if (code == EN_CHANGE) update_rom_status(); return 0;
        case ID_MODE: if (code == CBN_SELCHANGE) update_mode_info(); return 0;
        case ID_VERSION: if (code == CBN_SELCHANGE) update_play_buttons(); return 0;
        case ID_PLAYER: if (code == CBN_SELCHANGE) fill_keys(); return 0;
        case ID_KEYLIST: if (code == LBN_DBLCLK) start_capture(); return 0;
        case ID_KEYSET: start_capture(); return 0;
        case ID_SOUNDTEST: run_soundtest(); return 0;
        case ID_SETTINGS: run_game_settings(); return 0;
        case ID_MODS: run_mods(); return 0;
        case ID_NEWGAME:
            collect();
            *s_cfg = s_work;
            s_result = LAUNCH_NEW;
            s_done = 1;
            return 0;
        case ID_KEYDEF: {
            Config d;
            config_defaults(&d);
            memcpy(s_work.keys, d.keys, sizeof d.keys);
            fill_keys();
            return 0;
        }
        case ID_PLAY:
        case IDOK:
            collect();
            *s_cfg = s_work;
            s_result = resume_active() ? LAUNCH_CONTINUE : LAUNCH_NEW;
            s_done = 1;
            return 0;
        case ID_QUIT:
        case IDCANCEL:
            if (s_capture >= 0) {
                end_capture(PK_NONE);
                return 0;
            }
            collect();
            *s_cfg = s_work; /* se guardan las opciones aunque se salga */
            s_result = 0;
            s_done = 1;
            return 0;
        default:
            break;
        }
        break;
    }
    case WM_HSCROLL:
        if ((HWND)lp == item(ID_VOLUME))
            update_volume_label();
        return 0;
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wp;
        SetBkMode(dc, TRANSPARENT);
        if ((HWND)lp == item(ID_ROMSTATUS)) {
            wchar_t t[8];
            GetWindowTextW((HWND)lp, t, 8);
            SetTextColor(dc, t[0] == L'S' ? RGB(0, 110, 40) : RGB(180, 30, 30));
        }
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }
    case WM_CLOSE:
        SendMessageW(h, WM_COMMAND, ID_QUIT, 0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static void build_ui(int nblocks, const char *message)
{
    const int W = 540;
    ctl(L"STATIC", L"The Simpsons (Konami, 1991)", SS_LEFT, 16, 12, W - 32, 30, 0);
    SendMessageW(GetWindow(s_win, GW_CHILD), WM_SETFONT, (WPARAM)s_font_title, TRUE);
    {
        char sub[200];
        snprintf(sub, sizeof sub, "Recompilación estática a C · %d bloques nativos en %d versiones · "
                 "intérprete %s", nblocks, kruntime_set_count(), s_has_interp ? "incluido" : "no incluido");
        HWND c = ctl(L"STATIC", L"", SS_LEFT, 16, 42, W - 32, 18, 0);
        wchar_t *w = w32_wide(sub);
        SetWindowTextW(c, w);
        free(w);
    }

    int y = 70;
    ctl(L"BUTTON", L"ROMs y versión del juego", BS_GROUPBOX, 10, y, W - 20, 84 + VER_ROW, 0);
    ctl(L"STATIC", L"Carpeta de las ROMs de MAME (el set simpsons y, en subcarpetas, sus clones):", SS_LEFT, 22, y + 20,
        W - 44, 18, 0);
    HWND e = ctl(L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 22, y + 38, W - 150, 24, ID_ROMDIR);
    ctl(L"BUTTON", L"Examinar…", WS_TABSTOP | BS_PUSHBUTTON, W - 120, y + 37, 98, 26, ID_BROWSE);
    ctl(L"STATIC", L"Versión del juego:", SS_LEFT, 22, y + 72, 120, 18, 0);
    ctl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 144, y + 68, W - 144 - 22, 260, ID_VERSION);
    ctl(L"STATIC", L"", SS_LEFT, 22, y + 64 + VER_ROW, W - 44, 16, ID_ROMSTATUS);
    {
        wchar_t *w = w32_wide(s_work.rom_dir);
        SetWindowTextW(e, w);
        free(w);
    }

    y += 94 + VER_ROW;
    ctl(L"BUTTON", L"Video y sonido", BS_GROUPBOX, 10, y, W - 20, 92, 0);
    ctl(L"STATIC", L"Escala de la ventana:", SS_LEFT, 22, y + 24, 130, 18, 0);
    HWND sc = ctl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 156, y + 20, 80, 200, ID_SCALE);
    for (int i = 1; i <= 6; i++) {
        wchar_t t[8];
        _snwprintf(t, 8, L"%dx", i);
        t[7] = 0;
        SendMessageW(sc, CB_ADDSTRING, 0, (LPARAM)t);
    }
    SendMessageW(sc, CB_SETCURSEL, (WPARAM)(s_work.scale - 1), 0);
    ctl(L"BUTTON", L"Pantalla completa", WS_TABSTOP | BS_AUTOCHECKBOX, 256, y + 20, 140, 22, ID_FULL);
    ctl(L"BUTTON", L"Suavizado", WS_TABSTOP | BS_AUTOCHECKBOX, 404, y + 20, 110, 22, ID_SMOOTH);
    ctl(L"BUTTON", L"Sonido", WS_TABSTOP | BS_AUTOCHECKBOX, 22, y + 56, 90, 22, ID_AUDIO);
    ctl(L"STATIC", L"", SS_LEFT, 120, y + 59, 102, 18, ID_VOLLABEL);
    HWND tb = ctl(TRACKBAR_CLASSW, L"", WS_TABSTOP | TBS_HORZ | TBS_NOTICKS, 226, y + 54, 160, 28, ID_VOLUME);
    ctl(L"BUTTON", L"Pantalla ancha 16:9", WS_TABSTOP | BS_AUTOCHECKBOX, 394, y + 56, 132, 22, ID_WIDE);
    SendMessageW(tb, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessageW(tb, TBM_SETPOS, TRUE, s_work.volume);
    SendMessageW(item(ID_FULL), BM_SETCHECK, s_work.fullscreen ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(item(ID_SMOOTH), BM_SETCHECK, s_work.smooth ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(item(ID_WIDE), BM_SETCHECK, s_work.wide ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(item(ID_AUDIO), BM_SETCHECK, s_work.audio ? BST_CHECKED : BST_UNCHECKED, 0);
    update_volume_label();

    y += 102;
    ctl(L"BUTTON", L"CPU principal", BS_GROUPBOX, 10, y, W - 20, 92, 0);
    ctl(L"STATIC", L"Modo:", SS_LEFT, 22, y + 24, 50, 18, 0);
    HWND mc = ctl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST, 76, y + 20, 320, 200, ID_MODE);
    int nmodes = s_has_interp ? 4 : 1;
    for (int i = 0; i < nmodes; i++)
        SendMessageW(mc, CB_ADDSTRING, 0, (LPARAM)s_mode_names[i]);
    SendMessageW(mc, CB_SETCURSEL, (WPARAM)(s_work.mode < nmodes ? s_work.mode : 0), 0);
    ctl(L"STATIC", L"", SS_LEFT, 22, y + 50, W - 44, 36, ID_MODEINFO);
    update_mode_info();

    y += 102;
    ctl(L"BUTTON", L"Controles", BS_GROUPBOX, 10, y, W - 20, 214, 0);
    HWND pc = ctl(L"COMBOBOX", L"", WS_TABSTOP | CBS_DROPDOWNLIST, 22, y + 22, 120, 200, ID_PLAYER);
    for (int i = 1; i <= CFG_PLAYERS; i++) {
        wchar_t t[16];
        _snwprintf(t, 16, L"Jugador %d", i);
        t[15] = 0;
        SendMessageW(pc, CB_ADDSTRING, 0, (LPARAM)t);
    }
    SendMessageW(pc, CB_SETCURSEL, 0, 0);
    HWND lb = ctl(L"LISTBOX", L"", WS_TABSTOP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_USETABSTOPS,
                  22, y + 54, 250, 150, ID_KEYLIST);
    {
        int tabs = 60;
        SendMessageW(lb, LB_SETTABSTOPS, 1, (LPARAM)&tabs);
    }
    ctl(L"BUTTON", L"Cambiar tecla", WS_TABSTOP | BS_PUSHBUTTON, 286, y + 54, 120, 28, ID_KEYSET);
    ctl(L"BUTTON", L"Restablecer", WS_TABSTOP | BS_PUSHBUTTON, 286, y + 88, 120, 28, ID_KEYDEF);
    ctl(L"STATIC", L"", SS_LEFT, 286, y + 124, W - 306, 80, ID_KEYHINT);
    fill_keys();
    end_capture(PK_NONE);

    y += 224;
    ctl(L"STATIC", L"En el juego: Esc abre el menú (mando: LB+RB; ahí vuelves aquí) · F5 guarda estado · F8 lo carga · F6 cambia de "
                   L"ranura · P pausa · F2 modo de prueba · F3 reinicia · "
                   L"Retroceso (mantener) rebobina · Tab avance rápido · F11 o Alt+Enter pantalla completa.",
        SS_LEFT, 16, y, W - 32, 70, 0); /* hasta 4 líneas */
    if (message && *message) {
        HWND c = ctl(L"STATIC", L"", SS_LEFT, 16, y + 72, W - 32, 34, ID_ROMSTATUS + 1000);
        wchar_t *w = w32_wide(message);
        SetWindowTextW(c, w);
        free(w);
    }
    /* dos filas de botones: arriba las herramientas, abajo las acciones principales */
    y += 110;
    ctl(L"BUTTON", L"Prueba de sonido…", WS_TABSTOP | BS_PUSHBUTTON, 16, y, 150, 32, ID_SOUNDTEST);
    ctl(L"BUTTON", L"Ajustes del juego…", WS_TABSTOP | BS_PUSHBUTTON, 174, y, 150, 32, ID_SETTINGS);
#ifndef SIMPSONS_NO_MODS
    ctl(L"BUTTON", L"Mods…", WS_TABSTOP | BS_PUSHBUTTON, 332, y, 170, 32, ID_MODS);
#endif
    y += 40;
    HWND play = ctl(L"BUTTON", s_can_resume ? L"Continuar" : L"Jugar", WS_TABSTOP | BS_DEFPUSHBUTTON, W - 236, y,
                    104, 32, ID_PLAY);
    if (s_can_resume)
        ctl(L"BUTTON", L"Nueva partida", WS_TABSTOP | BS_PUSHBUTTON, W - 350, y, 108, 32, ID_NEWGAME);
    ctl(L"BUTTON", L"Salir", WS_TABSTOP | BS_PUSHBUTTON, W - 122, y, 104, 32, ID_QUIT);
    update_rom_status();
    SetFocus(play);
}

int launcher_run(Config *cfg, int nblocks, int has_interp, const char *message, int can_resume)
{
    HINSTANCE inst = GetModuleHandleW(NULL);
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_STANDARD_CLASSES | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    s_cfg = cfg;
    s_work = *cfg;
    s_has_interp = has_interp;
    s_can_resume = can_resume;
    snprintf(s_session_set, sizeof s_session_set, "%s", can_resume ? cfg->game_set : "");
    s_done = 0;
    s_result = 0;
    s_capture = -1;

    HDC sdc = GetDC(NULL);
    s_ui = GetDeviceCaps(sdc, LOGPIXELSY) / 96.0;
    ReleaseDC(NULL, sdc);

    NONCLIENTMETRICSW ncm = { sizeof ncm };
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
    s_font = CreateFontIndirectW(&ncm.lfMessageFont);
    LOGFONTW lf = ncm.lfMessageFont;
    lf.lfHeight = (LONG)(lf.lfHeight * 1.7);
    lf.lfWeight = FW_BOLD;
    s_font_title = CreateFontIndirectW(&lf);

    WNDCLASSEXW wc = { sizeof wc };
    wc.lpfnWndProc = launcher_wndproc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.lpszClassName = L"SimpsonsLauncher";
    RegisterClassExW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    int extra = (message && *message) ? 0 : -40;
    RECT r = { 0, 0, px(540), px(782 + VER_ROW + extra) };
    AdjustWindowRect(&r, style, FALSE);
    int ww = r.right - r.left, wh = r.bottom - r.top;
    s_win = CreateWindowExW(WS_EX_CONTROLPARENT, L"SimpsonsLauncher", L"The Simpsons — Launcher", style,
                            (GetSystemMetrics(SM_CXSCREEN) - ww) / 2, (GetSystemMetrics(SM_CYSCREEN) - wh) / 2,
                            ww, wh, NULL, NULL, inst, NULL);
    if (!s_win)
        return 0;
    build_ui(nblocks, message);
    if (extra) {
        /* sin mensaje: los botones suben */
        int ids[6] = { ID_PLAY, ID_QUIT, ID_SOUNDTEST, ID_NEWGAME, ID_SETTINGS, ID_MODS };
        for (int i = 0; i < 6; i++) {
            if (!item(ids[i]))
                continue;
            RECT br;
            GetWindowRect(item(ids[i]), &br);
            MapWindowPoints(NULL, s_win, (POINT *)&br, 2);
            SetWindowPos(item(ids[i]), NULL, br.left, br.top + px(extra), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        }
    }
    ShowWindow(s_win, SW_SHOW);
    SetForegroundWindow(s_win);

    MSG msg;
    while (!s_done && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (s_capture >= 0 && (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN)) {
            if (msg.wParam == VK_ESCAPE)
                end_capture(PK_NONE);
            else
                end_capture(w32_vk_to_pk((int)msg.wParam, msg.lParam));
            continue;
        }
        if (s_capture >= 0 && (msg.message == WM_CHAR || msg.message == WM_SYSCHAR ||
                               msg.message == WM_KEYUP || msg.message == WM_SYSKEYUP))
            continue;
        if (!IsDialogMessageW(s_win, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    DestroyWindow(s_win);
    s_win = NULL;
    DeleteObject(s_font);
    DeleteObject(s_font_title);
    /* Vaciar mensajes pendientes (WM_QUIT incluido no se generó). */
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return s_result;
}
