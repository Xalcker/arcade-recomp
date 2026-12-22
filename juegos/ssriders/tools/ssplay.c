/*
 * ssplay: juega Sunset Riders en Windows con tus ROMs. Ventana (GDI), audio (waveOut) y teclado (GetAsyncKeyState);
 * sin más dependencias que las de Windows.
 *
 *   ssplay <carpeta ssriders> [--set nombre] [--escala N] [--datos carpeta] [--interprete] [--sin-sonido]
 *
 * La EEPROM (récords y opciones) y los estados guardados van a la carpeta de datos (ssplay_datos por omisión), un
 * archivo por set: <set>.nv y <set>.sav. El audio marca el ritmo: la emulación espera cuando hay cuatro cuadros de
 * audio sin reproducir (~59,18 cuadros por segundo); sin audio se usa el reloj.
 *
 * Teclas: jugador 1 flechas, Z X C y 1 (inicio); jugador 2 I J K L, N M "," y 2; jugador 3 teclado numérico
 * (8 4 5 6, 0 y "." y "+"); monedas 5 6 7 8; F5 guarda el estado, F7 lo carga, F3 reinicia la placa, P pausa,
 * M silencia, Esc sale.
 *
 * Con el set ssriders corre el código recompilado (si se construyó con tus ROMs); los demás sets, y --interprete,
 * usan el intérprete.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ss.h"
#include "ss_estado.h"
#include "ss_io.h"
#include "ss_load.h"
#include "ss_placa.h"
#include "ss_sonido.h"
#include "ss_video.h"
#ifdef SS_CON_RECOMP
#include "ss_recomp.h"
#endif

#define FREC_SALIDA 48000
#define NBUF 8
#define MAX_MUESTRAS 2048
#define CUADROS_EN_COLA 4

static Ss g;
static SsVideo *vid;
static HWND ventana;
static HWAVEOUT wo;
static WAVEHDR cab[NBUF];
static int16_t bufs[NBUF][2 * MAX_MUESTRAS];
static int audio_ok;
static int silencio, pausa, salir, usar_recomp;
static char set_nombre[64] = "ssriders";
static char datos_dir[512] = "ssplay_datos";
static u32 pixeles[SS_ANCHO * SS_ALTO];
static BITMAPINFO bmi;

static void aviso(const char *t)
{
    fprintf(stderr, "%s\n", t);
    MessageBoxA(NULL, t, "ssplay", MB_OK | MB_ICONERROR);
}

static void ruta_datos(char *dst, size_t n, const char *ext)
{
    snprintf(dst, n, "%s\\%s.%s", datos_dir, set_nombre, ext);
}

/* ---------- EEPROM en disco ---------- */
static int leer_nv(u8 img[128])
{
    char ruta[600];
    ruta_datos(ruta, sizeof ruta, "nv");
    FILE *f = fopen(ruta, "rb");
    if (!f) return 0;
    size_t n = fread(img, 1, 128, f);
    fclose(f);
    return n == 128;
}

static u8 nv_guardado[128];

static void guardar_nv(void)
{
    if (!memcmp(nv_guardado, g.eeprom.datos, 128)) return;
    char ruta[600];
    ruta_datos(ruta, sizeof ruta, "nv");
    CreateDirectoryA(datos_dir, NULL);
    FILE *f = fopen(ruta, "wb");
    if (!f) return;
    fwrite(g.eeprom.datos, 1, 128, f);
    fclose(f);
    memcpy(nv_guardado, g.eeprom.datos, 128);
}

/* ---------- audio ---------- */
static int16_t ent[2 * 8192];
static int nent;
static double pos;

static void audio_abrir(void)
{
    WAVEFORMATEX wf;
    memset(&wf, 0, sizeof wf);
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 2;
    wf.nSamplesPerSec = FREC_SALIDA;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4;
    wf.nAvgBytesPerSec = FREC_SALIDA * 4;
    if (waveOutOpen(&wo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return;
    for (int i = 0; i < NBUF; i++) {
        memset(&cab[i], 0, sizeof cab[i]);
        cab[i].lpData = (LPSTR)bufs[i];
        cab[i].dwBufferLength = sizeof bufs[i];
        waveOutPrepareHeader(wo, &cab[i], sizeof cab[i]);
        cab[i].dwFlags |= WHDR_DONE;     /* libre */
    }
    audio_ok = 1;
}

static int en_cola(void)
{
    int n = 0;
    for (int i = 0; i < NBUF; i++) if (!(cab[i].dwFlags & WHDR_DONE)) n++;
    return n;
}

/* Remuestrea (lineal) de 55930 Hz a 48000 Hz lo que dejó el cuadro y lo manda a la tarjeta */
static void audio_cuadro(void)
{
    int16_t nuevo[2 * 2048];
    size_t n;
    while ((n = ss_audio_leer(&g, nuevo, 2048)) > 0) {
        if (nent + (int)n > 8192) nent = 0;            /* nunca debería pasar */
        memcpy(ent + 2 * nent, nuevo, n * 4);
        nent += (int)n;
    }
    if (!audio_ok) { nent = 0; pos = 0; return; }
    int libre = -1;
    for (int i = 0; i < NBUF; i++) if (cab[i].dwFlags & WHDR_DONE) { libre = i; break; }
    const double razon = (double)SS_AUD_FRECUENCIA / FREC_SALIDA;
    int salida = 0;
    int16_t *d = libre >= 0 ? bufs[libre] : NULL;
    while (pos + 1 < nent) {
        if (d && salida < MAX_MUESTRAS) {
            int i = (int)pos;
            double f = pos - i;
            for (int c = 0; c < 2; c++) {
                double v = ent[2 * i + c] * (1.0 - f) + ent[2 * (i + 1) + c] * f;
                d[2 * salida + c] = silencio ? 0 : (int16_t)v;
            }
            salida++;
        }
        pos += razon;
    }
    int quita = (int)pos;
    if (quita > nent) quita = nent;
    memmove(ent, ent + 2 * quita, (size_t)(nent - quita) * 4);
    nent -= quita;
    pos -= quita;
    if (libre >= 0 && salida > 0) {
        cab[libre].dwBufferLength = (DWORD)salida * 4;
        cab[libre].dwFlags &= ~WHDR_DONE;
        waveOutWrite(wo, &cab[libre], sizeof cab[libre]);
    }
}

/* ---------- teclado ---------- */
static int tecla(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

static void entradas(void)
{
    int activa = GetForegroundWindow() == ventana;
#define T(vk) (activa && tecla(vk))
    struct { int izq, der, arr, aba, b1, b2, b3, ini; } m[3] = {
        { VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, 'Z', 'X', 'C', '1' },
        { 'J', 'L', 'I', 'K', 'N', 'M', VK_OEM_COMMA, '2' },
        { VK_NUMPAD4, VK_NUMPAD6, VK_NUMPAD8, VK_NUMPAD5, VK_NUMPAD0, VK_DECIMAL, VK_ADD, VK_MULTIPLY },
    };
    for (int j = 0; j < 3; j++) {
        u8 v = 0;
        if (T(m[j].izq)) v |= 0x01;
        if (T(m[j].der)) v |= 0x02;
        if (T(m[j].arr)) v |= 0x04;
        if (T(m[j].aba)) v |= 0x08;
        if (T(m[j].b1)) v |= 0x10;
        if (T(m[j].b2)) v |= 0x20;
        if (T(m[j].b3)) v |= 0x40;
        if (T(m[j].ini)) v |= 0x80;
        ss_pulsar(&g, j, 0xFF, 0);
        ss_pulsar(&g, j, v, 1);
    }
    u8 mon = 0;
    if (T('5')) mon |= 0x01;
    if (T('6')) mon |= 0x02;
    if (T('7')) mon |= 0x04;
    if (T('8')) mon |= 0x08;
    ss_pulsar_monedas(&g, 0x0F, 0);
    ss_pulsar_monedas(&g, mon, 1);
#undef T
}

/* Teclas de una sola pulsación */
static void teclas_de_control(void)
{
    static int antes[6];
    static const int vks[6] = { VK_ESCAPE, VK_F5, VK_F7, VK_F3, 'P', 'M' };
    int activa = GetForegroundWindow() == ventana;
    for (int i = 0; i < 6; i++) {
        int ahora = activa && tecla(vks[i]);
        if (ahora && !antes[i]) {
            char ruta[600], err[256];
            switch (i) {
            case 0: salir = 1; break;
            case 1:
                ruta_datos(ruta, sizeof ruta, "sav");
                CreateDirectoryA(datos_dir, NULL);
                if (ss_estado_guardar(&g, ruta, err, sizeof err)) fprintf(stderr, "no se guardó: %s\n", err);
                break;
            case 2:
                ruta_datos(ruta, sizeof ruta, "sav");
                if (ss_estado_cargar(&g, ruta, err, sizeof err)) fprintf(stderr, "no se cargó: %s\n", err);
                break;
            case 3: ss_reset(&g); break;
            case 4: pausa = !pausa; break;
            case 5: silencio = !silencio; break;
            }
        }
        antes[i] = ahora;
    }
}

/* ---------- ventana ---------- */
static void dibujar(HDC dc)
{
    RECT r;
    GetClientRect(ventana, &r);
    int w = r.right, h = r.bottom;
    int dw = w, dh = w * SS_ALTO / SS_ANCHO;
    if (dh > h) { dh = h; dw = h * SS_ANCHO / SS_ALTO; }
    int x = (w - dw) / 2, y = (h - dh) / 2;
    PatBlt(dc, 0, 0, w, h, BLACKNESS);
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, x, y, dw, dh, 0, 0, SS_ANCHO, SS_ALTO, pixeles, &bmi, DIB_RGB_COLORS, SRCCOPY);
}

static LRESULT CALLBACK proc_ventana(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_CLOSE: salir = 1; return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        dibujar(dc);
        EndPaint(h, &ps);
        return 0;
    }
    }
    return DefWindowProcA(h, m, w, l);
}

static void convertir(void)
{
    static u8 rgb[SS_ANCHO * SS_ALTO * 3];
    if (!ss_video_dibujar(vid, rgb, NULL)) return;
    for (int i = 0; i < SS_ANCHO * SS_ALTO; i++)
        pixeles[i] = (u32)rgb[3 * i] << 16 | (u32)rgb[3 * i + 1] << 8 | rgb[3 * i + 2];
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL;
    int escala = 3, interprete = 0, sin_sonido = 0;
    for (int i = 1; i < argc; i++) {
        if (i + 1 < argc && !strcmp(argv[i], "--set")) snprintf(set_nombre, sizeof set_nombre, "%s", argv[++i]);
        else if (i + 1 < argc && !strcmp(argv[i], "--escala")) escala = atoi(argv[++i]);
        else if (i + 1 < argc && !strcmp(argv[i], "--datos")) snprintf(datos_dir, sizeof datos_dir, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--interprete")) interprete = 1;
        else if (!strcmp(argv[i], "--sin-sonido")) sin_sonido = 1;
        else if (argv[i][0] != '-' && !carpeta) carpeta = argv[i];
        else { fprintf(stderr, "argumento no válido: %s\n", argv[i]); carpeta = NULL; break; }
    }
    if (!carpeta) {
        fputs("uso: ssplay <carpeta ssriders> [--set nombre] [--escala N] [--datos carpeta] [--interprete] [--sin-sonido]\n", stderr);
        return 2;
    }
    if (escala < 1 || escala > 8) escala = 3;

    char err[256];
    u8 eeprom[128];
    if (ss_cargar_set(&g, carpeta, set_nombre, eeprom, err, sizeof err)) { aviso(err); return 1; }
    if (leer_nv(eeprom)) fprintf(stderr, "EEPROM de %s leída de la carpeta de datos\n", datos_dir);
    memcpy(nv_guardado, eeprom, 128);
    vid = ss_video_nuevo();
    if (!vid || ss_video_cargar(vid, carpeta, err, sizeof err)) { aviso(vid ? err : "sin memoria"); return 1; }
    g.video = vid;
    ss_encender(&g, eeprom);
#ifdef SS_CON_RECOMP
    usar_recomp = !interprete && !strcmp(set_nombre, "ssriders");
#else
    (void)interprete;
#endif

    memset(&bmi, 0, sizeof bmi);
    bmi.bmiHeader.biSize = sizeof bmi.bmiHeader;
    bmi.bmiHeader.biWidth = SS_ANCHO;
    bmi.bmiHeader.biHeight = -SS_ALTO;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    WNDCLASSA wc;
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = proc_ventana;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.lpszClassName = "ssplay";
    RegisterClassA(&wc);
    RECT r = { 0, 0, SS_ANCHO * escala, SS_ALTO * escala };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    char titulo[128];
    snprintf(titulo, sizeof titulo, "Sunset Riders (%s)%s", set_nombre, usar_recomp ? " - recompilado" : " - intérprete");
    ventana = CreateWindowA("ssplay", titulo, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                            r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    if (!ventana) { aviso("no se pudo crear la ventana"); return 1; }
    if (!sin_sonido) audio_abrir();
    timeBeginPeriod(1);

    LARGE_INTEGER frec, t0;
    QueryPerformanceFrequency(&frec);
    QueryPerformanceCounter(&t0);
    double proximo = (double)t0.QuadPart;
    const double periodo = (double)frec.QuadPart * (double)SS_CICLOS_CUADRO / 16000000.0;
    unsigned long cuadro = 0;

    while (!salir) {
        MSG msg;
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) salir = 1;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (salir) break;
        teclas_de_control();
        if (pausa) { Sleep(10); proximo = 0; continue; }

        /* Ritmo: con audio, espera a que la tarjeta consuma; sin audio, el reloj */
        if (audio_ok) {
            while (en_cola() >= CUADROS_EN_COLA && !salir) Sleep(1);
        } else {
            LARGE_INTEGER t;
            QueryPerformanceCounter(&t);
            if (proximo == 0 || (double)t.QuadPart - proximo > 5 * periodo) proximo = (double)t.QuadPart;
            while ((double)t.QuadPart < proximo) { Sleep(1); QueryPerformanceCounter(&t); }
            proximo += periodo;
        }

        entradas();
#ifdef SS_CON_RECOMP
        if (usar_recomp) ss_cuadro_nativo(&g); else
#endif
        ss_cuadro(&g);
        audio_cuadro();
        convertir();
        HDC dc = GetDC(ventana);
        dibujar(dc);
        ReleaseDC(ventana, dc);
        if (++cuadro % 600 == 0) guardar_nv();
    }

    guardar_nv();
    if (audio_ok) {
        waveOutReset(wo);
        for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(wo, &cab[i], sizeof cab[i]);
        waveOutClose(wo);
    }
    timeEndPeriod(1);
    ss_video_libre(vid);
    return 0;
}
