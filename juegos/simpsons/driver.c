/*
 * El driver de The Simpsons para la ventana común (frontal/arcade_juego.h). Aquí no hay ventana, teclas ni archivos de datos:
 * solo la traducción entre el contrato y la placa, y las opciones propias del juego (pantalla ancha, los ajustes de la EEPROM y
 * los mods).
 *
 * La placa guarda su estado en variables globales (chips, mods, pantalla ancha): solo puede haber una abierta.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arcade_juego.h"
#include "kruntime.h"
#include "mods/mods.h"
#include "romsets.h"
#include "savestate.h"
#include "settings.h"
#include "simpsons.h"
#include "video/video.h"

#define EEPROM_TAM SETTINGS_EEPROM_SIZE
#define FRECUENCIA 55930                 /* SOUND_RATE (3579545 / 64) redondeado */

/* las páginas, en el orden del menú */
enum { PAGINA_IMAGEN, PAGINA_AJUSTES, PAGINA_MODS, PAGINAS };
enum { MOD_VIDAS, MOD_DANO, MOD_NIVEL, MODS_OPCIONES };

typedef struct {
    Machine g;                           /* varios MB: va en el montón */
    int modo;                            /* KMODE_RECOMP o KMODE_INTERP */
    int prueba;                          /* el interruptor de prueba del gabinete */
    uint32_t mods;                       /* los que pide el jugador; las demás versiones juegan sin ellos */
    int nivel;                           /* nivel inicial, de 1 a MOD_STAGE_MAX */
    size_t audio_leido;                  /* muestras del último cuadro que ya salieron */
    uint8_t *estado;                     /* state_size() bytes para armar las instantáneas del rebobinado */
    char error[512];
    ArcadeOpcion ajustes[SETTINGS_COUNT];
    ArcadePagina pagina[PAGINAS];
} Maquina;

static const char *const no_si[] = { "No", "Sí" };

/* ---------- las opciones ---------- */
static void preparar_paginas(Maquina *m)
{
    static const char *const claves[SETTINGS_COUNT] = {
        "dificultad", "jugadores", "monedas", "inicio_premium", "sonido_atraccion", "pantalla_volteada", "salida_sonido",
        "boton_start"
    };
    static const char *const niveles[MOD_STAGE_MAX] = { "1", "2", "3", "4", "5", "6", "7", "8" };
    static const ArcadeOpcion imagen[] = { { "panoramico", "Panorámico", no_si, 2, NULL } };
    static const ArcadeOpcion mods[MODS_OPCIONES] = {
        { "vidas", "Vidas infinitas", no_si, 2, NULL },
        { "invencible", "Invencibilidad", no_si, 2, NULL },
        { "nivel", "Empezar en el nivel", niveles, MOD_STAGE_MAX, "El nivel elegido se usa al empezar una partida nueva" },
    };
    for (int i = 0; i < SETTINGS_COUNT; i++) {
        const SettingDef *d = settings_def(i);
        m->ajustes[i] = (ArcadeOpcion){ claves[i], d->label, d->names, d->count, NULL };
    }
    const char *sin_mods = NULL;
#ifdef SIMPSONS_NO_MODS
    sin_mods = "Esta versión se compiló sin mods";
#else
    if (m->g.romset != ROMSET_PARENT) sin_mods = "Los mods no están disponibles en esta versión del juego";
#endif
    m->pagina[PAGINA_IMAGEN] = (ArcadePagina){ NULL, NULL, NULL, 0, 1, imagen };
    m->pagina[PAGINA_AJUSTES] = (ArcadePagina){ "Ajustes del juego", "Los cambios se aplican al reiniciar la partida", NULL, 1,
                                                SETTINGS_COUNT, m->ajustes };
    m->pagina[PAGINA_MODS] = (ArcadePagina){ "Mods", "Los mods no se guardan en los estados", sin_mods, 0, MODS_OPCIONES, mods };
}

static int paginas(void *p, const ArcadePagina **salida)
{
    *salida = ((Maquina *)p)->pagina;
    return PAGINAS;
}

/* Los mods son un ajuste del jugador, no de la máquina: sus ganchos son direcciones del set principal */
static void aplicar_mods(const Maquina *m)
{
    mods_set(m->g.romset == ROMSET_PARENT ? m->mods : 0, m->nivel);
}

/* El cuadro ancho no es estado: se compone con el video que haya */
static void componer_ancho(Maquina *m)
{
    if (g_video_wide) video_render_wide(g_video_wide_frame, m->g.palram, g_video_wide);
}

static int opcion(const void *p, int pagina, int i)
{
    const Maquina *m = p;
    if (pagina == PAGINA_IMAGEN) return g_video_wide != 0;
    if (pagina == PAGINA_AJUSTES) return settings_get(m->g.eeprom.mem, i);
    if (i == MOD_VIDAS) return (m->mods & MOD_LIVES) != 0;
    if (i == MOD_DANO) return (m->mods & MOD_INVINCIBLE) != 0;
    return m->nivel - 1;
}

static void poner(void *p, int pagina, int i, int valor)
{
    Maquina *m = p;
    if (pagina == PAGINA_IMAGEN) {
        g_video_wide = valor ? VIDEO_WIDE_16_9 : 0;
        componer_ancho(m);
        return;
    }
    if (pagina == PAGINA_AJUSTES) {           /* se leen al arrancar: quien las pone reinicia después */
        settings_set(m->g.eeprom.mem, i, valor);
        settings_fix_checksum(m->g.eeprom.mem);
        eeprom_write_lines(&m->g.eeprom, 0, 0, 0);       /* CS bajo: la EEPROM queda en reposo */
        m->g.eeprom.write_enable = 0;
        return;
    }
    uint32_t bit = i == MOD_VIDAS ? MOD_LIVES : i == MOD_DANO ? MOD_INVINCIBLE : MOD_STAGE;
    if (i == MOD_NIVEL) m->nivel = valor + 1;
    m->mods = valor ? m->mods | bit : m->mods & ~bit;
    aplicar_mods(m);
}

/* ---------- la placa ---------- */
static void cerrar(void *p)
{
    Maquina *m = p;
    if (!m) return;
    machine_free_roms(&m->g);
    free(m->estado);
    free(m);
}

static void *abrir(const char *roms, const char *set, int interprete, char *err, size_t errn)
{
    int indice = romset_find(set);
    if (indice < 0) { snprintf(err, errn, "set desconocido: %s", set); return NULL; }
    Maquina *m = calloc(1, sizeof *m);
    if (m) m->estado = malloc(state_size());
    if (!m || !m->estado) { snprintf(err, errn, "sin memoria"); cerrar(m); return NULL; }
    m->nivel = 1;
    m->modo = interprete || !kruntime_has_set(set) ? KMODE_INTERP : KMODE_RECOMP;
    if (m->modo == KMODE_INTERP && !kruntime_has_interp()) {
        snprintf(err, errn, "este programa no trae el intérprete%s", interprete ? "" : " ni el código recompilado de ese set");
        cerrar(m);
        return NULL;
    }
    g_video_wide = 0;
    mods_set(0, 1);
    g_m = &m->g;
    kruntime_select_set(set);
    char detalle[512] = "";
    if (machine_load_set(&m->g, indice, roms, detalle, (int)sizeof detalle)) {
        snprintf(err, errn, "%s", detalle);
        cerrar(m);
        return NULL;
    }
    preparar_paginas(m);
    return m;
}

static int recompilado(const void *p) { return ((const Maquina *)p)->modo == KMODE_RECOMP; }

static void reiniciar(void *p)
{
    Maquina *m = p;
    machine_reset(&m->g);
    kruntime_init(m->modo);
}

static void encender(void *p, const uint8_t *nv, size_t n)
{
    Maquina *m = p;
    g_m = &m->g;
    kruntime_init(m->modo);
    eeprom_init(&m->g.eeprom, m->g.eeprom_default);
    /* Una EEPROM borrada por completo (todo 0xFF) no es una configuración válida: el juego la marca como «BAD» y arranca con la
     * pantalla volteada. Se queda la de fábrica */
    if (nv && n == EEPROM_TAM) {
        size_t i = 0;
        while (i < n && nv[i] == 0xFF) i++;
        if (i < n) memcpy(m->g.eeprom.mem, nv, EEPROM_TAM);
    }
    machine_reset(&m->g);
}

static void cuadro(void *p, const ArcadeEntradas *e)
{
    static const struct { unsigned control; uint8_t puerto; } bits[] = {
        { ARCADE_IZQ, IN_LEFT }, { ARCADE_DER, IN_RIGHT }, { ARCADE_ARR, IN_UP }, { ARCADE_ABA, IN_DOWN },
        { ARCADE_B1, IN_B1 }, { ARCADE_B2, IN_B2 }, { ARCADE_START, IN_START },
    };
    Maquina *m = p;
    memset(&m->g.in, 0, sizeof m->g.in);
    for (int j = 0; j < 4; j++) {
        uint8_t v = 0;
        for (size_t b = 0; b < sizeof bits / sizeof bits[0]; b++)
            if (e->jugador[j] & bits[b].control) v |= bits[b].puerto;
        /* izquierda y derecha, o arriba y abajo, a la vez confunden al juego */
        if ((v & (IN_LEFT | IN_RIGHT)) == (IN_LEFT | IN_RIGHT)) v &= (uint8_t)~(IN_LEFT | IN_RIGHT);
        if ((v & (IN_UP | IN_DOWN)) == (IN_UP | IN_DOWN)) v &= (uint8_t)~(IN_UP | IN_DOWN);
        m->g.in.player[j] = v;
    }
    m->g.in.coin = e->monedas & 0x0F;
    m->g.in.service = (uint8_t)m->prueba;
    machine_run_frame(&m->g);
    m->audio_leido = 0;
}

static const uint32_t *imagen(void *p)
{
    return g_video_wide ? g_video_wide_frame : ((Maquina *)p)->g.frame;
}

static int ancho_actual(const void *p) { (void)p; return SCREEN_W + 2 * g_video_wide; }

static size_t audio(void *p, int16_t *dst, size_t max)
{
    Maquina *m = p;
    size_t n = (size_t)m->g.audio_count - m->audio_leido;
    if (n > max) n = max;
    memcpy(dst, m->g.audio + 2 * m->audio_leido, n * 2 * sizeof *dst);
    m->audio_leido += n;
    return n;
}

/* ---------- estados ---------- */
static size_t estado_tam(const void *p) { (void)p; return state_file_size(); }

static size_t estado_guardar(const void *p, uint8_t *dst, size_t n)
{
    return n < state_file_size() ? 0 : state_write(&((const Maquina *)p)->g, dst);
}

/* La placa ya tiene el estado cargado: lo que no está en él se pone al día */
static void cargado(Maquina *m)
{
    kruntime_resync();
    m->audio_leido = (size_t)m->g.audio_count;      /* sin el sonido del cuadro guardado */
}

static int estado_cargar(void *p, const uint8_t *src, size_t n, char *err, size_t errn)
{
    Maquina *m = p;
    int r = state_read(&m->g, src, n);
    if (r == -3) {
        int otro = romset_find(state_file_set());
        snprintf(err, errn, "es de otra versión del juego (%s)", otro >= 0 ? romset_get(otro)->title : state_file_set());
        return 1;
    }
    if (r) { snprintf(err, errn, "no es un estado de esta versión del programa"); return 1; }
    cargado(m);
    componer_ancho(m);
    return 0;
}

/* Para rebobinar no hace falta guardar la imagen (la vuelven a dibujar los cuadros que siguen), y sin ella el estado queda en la
 * quinta parte: caben cinco veces más instantáneas */
static size_t instantanea_guardar(void *p, uint8_t *dst, size_t n)
{
    Maquina *m = p;
    size_t total = state_size(), en, largo;
    state_frame_range(&en, &largo);
    if (n < total - largo) return 0;
    state_save(&m->g, m->estado);
    memcpy(dst, m->estado, en);
    memcpy(dst + en, m->estado + en + largo, total - en - largo);
    return total - largo;
}

static int instantanea_cargar(void *p, const uint8_t *src, size_t n)
{
    Maquina *m = p;
    size_t total = state_size(), en, largo;
    state_frame_range(&en, &largo);
    if (n != total - largo) return 1;
    memcpy(m->estado, src, en);
    memcpy(m->estado + en, m->g.frame, largo);
    memcpy(m->estado + en + largo, src + en, total - en - largo);
    if (state_load(&m->g, m->estado, total)) return 1;
    cargado(m);
    return 0;
}

static size_t nv(const void *p, uint8_t *dst, size_t max)
{
    if (max < EEPROM_TAM) return 0;
    memcpy(dst, ((const Maquina *)p)->g.eeprom.mem, EEPROM_TAM);
    return EEPROM_TAM;
}

static int servicio(void *p)
{
    Maquina *m = p;
    m->prueba = !m->prueba;
    return m->prueba;
}

static const char *error(const void *p)
{
    Maquina *m = (Maquina *)p;
    const char *e = kruntime_error();
    if (!e) return NULL;
    snprintf(m->error, sizeof m->error, "%s%s", e,
             m->modo == KMODE_RECOMP && kruntime_has_interp() ? "\nArranca con --interprete para seguir jugando." : "");
    return m->error;
}

const ArcadeJuego arcade_juego = {
    "simpsons", "simpsons", SCREEN_W, SCREEN_H, FRAME_RATE, FRECUENCIA,
    abrir, cerrar, recompilado, encender, reiniciar, cuadro, imagen, audio,
    estado_tam, estado_guardar, estado_cargar, nv, NULL,
    ancho_actual, paginas, opcion, poner, servicio, error, instantanea_guardar, instantanea_cargar,
    2                               /* botones */
};
