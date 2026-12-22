/*
 * tmnt2play: juega TMNT2 (Turtles in Time) en Windows con tus ROM. Ventana (GDI), audio (waveOut) y teclado (GetAsyncKeyState);
 * sin más dependencias que las de Windows. Mismo modelo que ssplay de Sunset Riders.
 *
 *   tmnt2play CARPETA [--set nombre] [--escala N] [--datos carpeta] [--interprete] [--sin-sonido] [--cuadros N] [--guion ARCHIVO]
 *
 * CARPETA es la del set padre (tmnt2); los clones, en CARPETA/<clon>/. La EEPROM y los estados guardados van a la carpeta de datos
 * (tmnt2play_datos por omisión), un archivo por set: <set>.nv y <set>.sav. El audio marca el ritmo: la emulación espera cuando hay
 * cuatro cuadros de audio sin reproducir (~59,19 cuadros por segundo); sin audio se usa el reloj.
 *
 * Teclas: jugador 1 flechas, Z (atacar), X (saltar) y 1 (Start); jugador 2 I J K L, N M y 2; jugador 3 teclado numérico
 * (8 4 5 6, 0, «.» y «*»); jugador 4 T F G H, V B y 4; monedas 5 6 7 8. F5 guarda el estado, F7 lo carga, F3 reinicia la placa,
 * P pausa, F8 silencia, Esc sale. Solo se conectan los jugadores que tiene el set, y Start solo si lo tiene (en tmnt2 y
 * tmht24pe la partida se arranca con el botón de atacar).
 *
 * Con el set del que se generó el código (el padre, si no se dijo otro al compilar) corre el código recompilado; los demás sets, y
 * --interprete, usan el intérprete.
 *
 * Para probarlo sin tocar el teclado: --cuadros N sale tras N cuadros y no abre avisos, y --guion ARCHIVO sustituye el teclado por
 * líneas «desde hasta tecla» (números de cuadro corrido por este programa y el código virtual-key en hexadecimal): la tecla está
 * pulsada en los cuadros desde <= n < hasta.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tmnt2_estado.h"
#include "tmnt2_frontal.h"
#include "tmnt2_load.h"
#include "tmnt2_placa.h"
#include "tmnt2_sonido.h"
#include "tmnt2_video.h"
#ifdef TMNT2_CON_RECOMP
#include "tmnt2_recomp.h"
#endif
#ifndef TMNT2_SET_RECOMP
#define TMNT2_SET_RECOMP "tmnt2"
#endif

#define FREC_SALIDA 48000
#define NBUF 8
#define MAX_MUESTRAS 2048
#define CUADROS_EN_COLA 4
#define MAX_GUION 256

static Tmnt2 g;                     /* 3 MB: no cabe en la pila */
static Tmnt2Video *vid;
static HWND ventana;
static HWAVEOUT wo;
static WAVEHDR cab[NBUF];
static int16_t bufs[NBUF][2 * MAX_MUESTRAS];
static Tmnt2Remuestreo remuestreo;
static int audio_ok;
static int silencio, pausa, salir;
static int desatendido;             /* --cuadros o --guion: sin ventanas de aviso */
static char set_nombre[64] = "tmnt2";
static char datos_dir[512] = "tmnt2play_datos";
static u32 pixeles[TMNT2_ANCHO * TMNT2_ALTO];
static BITMAPINFO bmi;
static u8 nv_guardado[128];
static long cuadro;                 /* cuadros que ha corrido este programa */

static struct { long desde, hasta; int vk; } guion[MAX_GUION];
static int nguion = -1;             /* -1: sin guion, manda el teclado */

/* Los textos del programa son UTF-8: en ventanas y avisos van por las funciones Unicode para que los acentos salgan bien */
static const wchar_t *ancho(const char *utf8)
{
    static wchar_t w[1024];
    if (!MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, 1024)) w[0] = 0;
    return w;
}

static void aviso(const char *t)
{
    fprintf(stderr, "%s\n", t);
    if (!desatendido) MessageBoxW(NULL, ancho(t), L"tmnt2play", MB_OK | MB_ICONERROR);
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

/* Remuestrea de 55930 Hz a 48000 Hz lo que dejó el cuadro y lo manda a la tarjeta */
static void audio_cuadro(void)
{
    int16_t nuevo[2 * 1024];
    size_t n;
    while ((n = tmnt2_audio_leer(&g, nuevo, 1024)) > 0) tmnt2_remuestreo_meter(&remuestreo, nuevo, n);
    int libre = -1;
    for (int i = 0; audio_ok && i < NBUF; i++) if (cab[i].dwFlags & WHDR_DONE) { libre = i; break; }
    if (libre < 0) {                       /* sin tarjeta (o sin búfer libre): se tira */
        int16_t tira[2 * MAX_MUESTRAS];
        while (tmnt2_remuestreo_sacar(&remuestreo, tira, MAX_MUESTRAS) > 0) { }
        return;
    }
    size_t salida = tmnt2_remuestreo_sacar(&remuestreo, bufs[libre], MAX_MUESTRAS);
    if (silencio) memset(bufs[libre], 0, salida * 4);
    if (salida > 0) {
        cab[libre].dwBufferLength = (DWORD)salida * 4;
        cab[libre].dwFlags &= ~WHDR_DONE;
        waveOutWrite(wo, &cab[libre], sizeof cab[libre]);
    }
}

/* ---------- teclado y guion ---------- */
static int tecla(void *ctx, int vk)
{
    (void)ctx;
    if (nguion >= 0) {
        for (int i = 0; i < nguion; i++)
            if (guion[i].vk == vk && cuadro >= guion[i].desde && cuadro < guion[i].hasta) return 1;
        return 0;
    }
    return GetForegroundWindow() == ventana && (GetAsyncKeyState(vk) & 0x8000) != 0;
}

static int leer_guion(const char *ruta)
{
    FILE *f = fopen(ruta, "r");
    if (!f) return 1;
    char linea[128];
    nguion = 0;
    int mal = 0;
    while (!mal && fgets(linea, sizeof linea, f)) {
        long desde, hasta;
        unsigned vk;
        if (linea[0] == '#' || linea[0] == '\n' || linea[0] == '\r') continue;
        if (nguion >= MAX_GUION || sscanf(linea, "%ld %ld %x", &desde, &hasta, &vk) != 3 || vk == 0 || vk > 0xFF) mal = 1;
        else { guion[nguion].desde = desde; guion[nguion].hasta = hasta; guion[nguion].vk = (int)vk; nguion++; }
    }
    fclose(f);
    return mal;
}

static void ordenes(void)
{
    static u8 antes[T2_ORDENES];
    unsigned nuevas = tmnt2_teclado_ordenes(antes, tecla, NULL);
    char ruta[600], err[600];
    ruta_datos(ruta, sizeof ruta, "sav");
    if (nuevas & (1u << T2_SALIR)) salir = 1;
    if (nuevas & (1u << T2_GUARDAR)) {
        CreateDirectoryA(datos_dir, NULL);
        if (tmnt2_estado_guardar(&g, ruta, err, sizeof err)) fprintf(stderr, "no se guardó: %s\n", err);
        else printf("estado guardado en el cuadro %lu: %s\n", (unsigned long)g.cuadros, ruta);
    }
    if (nuevas & (1u << T2_CARGAR)) {
        if (tmnt2_estado_cargar(&g, ruta, err, sizeof err)) fprintf(stderr, "no se cargó: %s\n", err);
        else {
            g.aud_leidas = g.aud_n;                                 /* sin audio atrasado */
            tmnt2_remuestreo_iniciar(&remuestreo, TMNT2_AUD_FRECUENCIA, FREC_SALIDA);
            printf("estado cargado: cuadro %lu\n", (unsigned long)g.cuadros);
        }
    }
    if (nuevas & (1u << T2_REINICIAR)) tmnt2_reset(&g);
    if (nuevas & (1u << T2_PAUSA)) pausa = !pausa;
    if (nuevas & (1u << T2_SILENCIO)) silencio = !silencio;
}

/* ---------- ventana ---------- */
static void dibujar(HDC dc)
{
    RECT r;
    GetClientRect(ventana, &r);
    int w = r.right, h = r.bottom;
    int dw = w, dh = w * TMNT2_ALTO / TMNT2_ANCHO;
    if (dh > h) { dh = h; dw = h * TMNT2_ANCHO / TMNT2_ALTO; }
    int x = (w - dw) / 2, y = (h - dh) / 2;
    /* las bandas de los lados, sin borrar la imagen (no parpadea) */
    PatBlt(dc, 0, 0, w, y, BLACKNESS);
    PatBlt(dc, 0, y + dh, w, h - y - dh, BLACKNESS);
    PatBlt(dc, 0, y, x, dh, BLACKNESS);
    PatBlt(dc, x + dw, y, w - x - dw, dh, BLACKNESS);
    SetStretchBltMode(dc, COLORONCOLOR);
    StretchDIBits(dc, x, y, dw, dh, 0, 0, TMNT2_ANCHO, TMNT2_ALTO, pixeles, &bmi, DIB_RGB_COLORS, SRCCOPY);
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
    static u8 rgb[TMNT2_ANCHO * TMNT2_ALTO * 3];
    if (!tmnt2_video_dibujar(vid, rgb, NULL)) return;
    for (int i = 0; i < TMNT2_ANCHO * TMNT2_ALTO; i++)
        pixeles[i] = (u32)rgb[3 * i] << 16 | (u32)rgb[3 * i + 1] << 8 | rgb[3 * i + 2];
}

int main(int argc, char **argv)
{
    const char *carpeta = NULL, *ruta_guion = NULL;
    int escala = 3, interprete = 0, sin_sonido = 0, usar_recomp = 0;
    long cuadros_max = 0;
    for (int i = 1; i < argc; i++) {
        if (i + 1 < argc && !strcmp(argv[i], "--set")) snprintf(set_nombre, sizeof set_nombre, "%s", argv[++i]);
        else if (i + 1 < argc && !strcmp(argv[i], "--escala")) escala = atoi(argv[++i]);
        else if (i + 1 < argc && !strcmp(argv[i], "--datos")) snprintf(datos_dir, sizeof datos_dir, "%s", argv[++i]);
        else if (i + 1 < argc && !strcmp(argv[i], "--cuadros")) cuadros_max = strtol(argv[++i], NULL, 10);
        else if (i + 1 < argc && !strcmp(argv[i], "--guion")) ruta_guion = argv[++i];
        else if (!strcmp(argv[i], "--interprete")) interprete = 1;
        else if (!strcmp(argv[i], "--sin-sonido")) sin_sonido = 1;
        else if (argv[i][0] != '-' && !carpeta) carpeta = argv[i];
        else { fprintf(stderr, "argumento no válido: %s\n", argv[i]); carpeta = NULL; break; }
    }
    if (!carpeta) {
        fputs("uso: tmnt2play CARPETA [--set nombre] [--escala N] [--datos carpeta] [--interprete] [--sin-sonido] [--cuadros N] "
              "[--guion ARCHIVO]\n", stderr);
        return 2;
    }
    desatendido = cuadros_max > 0 || ruta_guion != NULL;
    if (escala < 1 || escala > 8) escala = 3;
    if (ruta_guion && leer_guion(ruta_guion)) { aviso("no se pudo leer el guion"); return 1; }

    int jugadores = 4, start = 0;
    if (tmnt2_controles_de_set(set_nombre, &jugadores, &start)) { aviso("set desconocido"); return 1; }

    char err[512];
    u8 eeprom[128];
    if (tmnt2_cargar_set(&g, carpeta, set_nombre, eeprom, err, sizeof err)) { aviso(err); return 1; }
    if (leer_nv(eeprom)) fprintf(stderr, "EEPROM de %s leída de la carpeta de datos\n", datos_dir);
    memcpy(nv_guardado, eeprom, 128);
    vid = tmnt2_video_nuevo();
    if (!vid || tmnt2_video_cargar(vid, carpeta, set_nombre, err, sizeof err)) { aviso(vid ? err : "sin memoria"); return 1; }
    g.video = vid;
    tmnt2_encender(&g, eeprom);
#ifdef TMNT2_CON_RECOMP
    usar_recomp = !interprete && !strcmp(set_nombre, TMNT2_SET_RECOMP);
#else
    (void)interprete;
#endif

    memset(&bmi, 0, sizeof bmi);
    bmi.bmiHeader.biSize = sizeof bmi.bmiHeader;
    bmi.bmiHeader.biWidth = TMNT2_ANCHO;
    bmi.bmiHeader.biHeight = -TMNT2_ALTO;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    SetProcessDPIAware();       /* la escala es en píxeles de la pantalla: sin esto, Windows estira la ventana y se ve borrosa */
    WNDCLASSA wc;
    memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = proc_ventana;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursorA(NULL, (LPCSTR)IDC_ARROW);
    wc.lpszClassName = "tmnt2play";
    RegisterClassA(&wc);
    RECT r = { 0, 0, TMNT2_ANCHO * escala, TMNT2_ALTO * escala };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    ventana = CreateWindowA("tmnt2play", "TMNT2", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                            r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
    if (!ventana) { aviso("no se pudo crear la ventana"); return 1; }
    char titulo[128];
    snprintf(titulo, sizeof titulo, "TMNT2 (%s)%s", set_nombre, usar_recomp ? " - recompilado" : " - intérprete");
    SetWindowTextW(ventana, ancho(titulo));
    tmnt2_remuestreo_iniciar(&remuestreo, TMNT2_AUD_FRECUENCIA, FREC_SALIDA);
    if (!sin_sonido) audio_abrir();
    timeBeginPeriod(1);

    LARGE_INTEGER frec, t0, t1;
    QueryPerformanceFrequency(&frec);
    QueryPerformanceCounter(&t0);
    double proximo = (double)t0.QuadPart;
    const double periodo = (double)frec.QuadPart * (double)TMNT2_CICLOS_CUADRO / (double)TMNT2_RELOJ_68000;

    while (!salir && (cuadros_max <= 0 || cuadro < cuadros_max)) {
        MSG msg;
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) salir = 1;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (salir) break;
        ordenes();
        if (salir) break;
        if (pausa) {
            Sleep(10);
            proximo = 0;
            if (nguion >= 0) cuadro++;      /* con guion, el tiempo sigue: si no, la pausa no acabaría */
            continue;
        }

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

        tmnt2_teclado_aplicar(&g, jugadores, start, tecla, NULL);
#ifdef TMNT2_CON_RECOMP
        if (usar_recomp) tmnt2_cuadro_nativo(&g); else
#endif
        tmnt2_cuadro(&g);
        audio_cuadro();
        convertir();
        HDC dc = GetDC(ventana);
        dibujar(dc);
        ReleaseDC(ventana, dc);
        if (++cuadro % 600 == 0) guardar_nv();
    }

    QueryPerformanceCounter(&t1);
    double s = (double)(t1.QuadPart - t0.QuadPart) / (double)frec.QuadPart;
    printf("tmnt2play: %ld cuadros en %.2f s (%.2f cuadros/s), %s, audio %s, reinicios por watchdog: %lu\n", cuadro, s,
           s > 0 ? (double)cuadro / s : 0.0, usar_recomp ? "recompilado" : "intérprete", audio_ok ? "sí" : "no",
           (unsigned long)g.est_wd_reset);
    guardar_nv();
    if (audio_ok) {
        waveOutReset(wo);
        for (int i = 0; i < NBUF; i++) waveOutUnprepareHeader(wo, &cab[i], sizeof cab[i]);
        waveOutClose(wo);
    }
    timeEndPeriod(1);
    tmnt2_video_libre(vid);
    return 0;
}
