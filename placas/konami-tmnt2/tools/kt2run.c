/*
 * Lo que comparten los programas sin ventana de la placa konami-tmnt2 (kt2run.h).
 */
#include <stdio.h>
#include <string.h>

#include "kt2run.h"

long kt2_run_forzar_wd = -1;
int kt2_run_variantes, kt2_run_start;

static Kt2Video *vid;
static unsigned no_impl;        /* usos de funciones de vídeo sin dibujar */

const char *kt2_run_revisar(const RunOpciones *o)
{
    return kt2_run_variantes && !o->png ? "--variantes va con --png" : NULL;
}

int kt2_run_cargar(Kt2 *g, const RunOpciones *o, const uint8_t *nvram, char *err, size_t errn)
{
    u8 eeprom[KT2_EEPROM_TAM];
    memset(eeprom, 0xFF, sizeof eeprom);
    if (o->imagen ? kt2_cargar_imagen(g, o->imagen, err, errn) : kt2_cargar_set(g, o->carpeta, o->set, eeprom, err, errn)) return 1;
    kt2_encender(g, nvram ? nvram : eeprom);
    return 0;
}

int kt2_run_jugadores(const char *set)
{
    int n = 4;
    kt2_run_start = 0;
    kt2_controles_de_set(set, &n, &kt2_run_start);      /* a un set desconocido lo rechaza el cargador */
    return n;
}

int kt2_run_video(Kt2 *g, const RunOpciones *o, char *err, size_t errn)
{
    vid = kt2_video_nuevo();
    if (!vid) { snprintf(err, errn, "sin memoria"); return 1; }
    if (kt2_video_cargar(vid, o->carpeta, o->set, err, errn)) return 1;
    g->video = vid;
    return 0;
}

const uint8_t *kt2_run_dibujar(Kt2 *g, long k)
{
    static u8 rgb[KT2_ANCHO * KT2_ALTO * 3];
    (void)g;
    if (!kt2_video_dibujar(vid, rgb, &no_impl)) return NULL;
    unsigned sombra, resalte, atenuado;
    kt2_video_estadistica(vid, &sombra, &resalte, &atenuado);
    printf("cuadro %ld: píxeles en sombra %u, en resalte %u, con atenuado %u\n", k + 1, sombra, resalte, atenuado);
    return rgb;
}

static void variante(long k)
{
    const long i = (k - 1500) / 10;
    if (k < 1500 || i >= 36) { kt2_video_forzar(vid, 0, 0, 0, 0, 0); return; }
    static const int en[3] = { 0x3E, 0x2E, 0x3D }, dv[3] = { 0, 3, 7 }, dc[2] = { 0x00, 0x10 };
    kt2_video_forzar(vid, 1, dv[(i / 3) % 3], dc[(i / 9) % 2], en[i % 3], (int)((i / 18) % 2));
}

void kt2_run_antes(Kt2 *g, long k)
{
    if (k == kt2_run_forzar_wd) g->wd_ultimo = g->cyc - KT2_CICLOS_WATCHDOG;
    if (kt2_run_variantes) variante(k);
}

void kt2_run_medir_irq(Kt2 *g) { (void)g; kt2_gancho_irq = run_irq; }
void kt2_run_medir_watchdog(Kt2 *g) { (void)g; kt2_gancho_watchdog = run_watchdog; }
uint8_t *kt2_run_nvram(Kt2 *g) { return g->eeprom.datos; }

const char *kt2_run_comparar(const Kt2 *a, const Kt2 *b)
{
    if (memcmp(a->pal, b->pal, sizeof a->pal)) return "paleta";
    if (memcmp(a->spr, b->spr, sizeof a->spr)) return "sprites";
    if (memcmp(a->k52109, b->k52109, sizeof a->k52109)) return "K052109";
    if (memcmp(a->k53244, b->k53244, sizeof a->k53244) || memcmp(a->k53251, b->k53251, sizeof a->k53251) ||
        memcmp(a->k53260, b->k53260, sizeof a->k53260)) return "K053244, K053251 o K053260";
    if (memcmp(a->k53245_buf, b->k53245_buf, sizeof a->k53245_buf)) return "búfer de sprites del K053245";
    if (memcmp(a->ram1c, b->ram1c, sizeof a->ram1c) || a->reg_1c0200 != b->reg_1c0200 || a->reg_1c0300 != b->reg_1c0300)
        return "E/S 0x1C0200-0x1C08FF";
    if (memcmp(&a->eeprom, &b->eeprom, sizeof a->eeprom)) return "EEPROM";
    if (memcmp(&a->z80, &b->z80, sizeof a->z80) || a->zreloj != b->zreloj || memcmp(a->zram, b->zram, sizeof a->zram)) return "Z80";
    if (memcmp(&a->opm, &b->opm, sizeof a->opm) || a->ym_dir != b->ym_dir || a->ym_estado != b->ym_estado ||
        a->ym_a_proximo != b->ym_a_proximo || a->ym_b_proximo != b->ym_b_proximo || a->ym_a_resto != b->ym_a_resto ||
        a->ym_b_resto != b->ym_b_resto || a->ym_ocupado_fin != b->ym_ocupado_fin) return "YM2151";
    if (memcmp(&a->k260, &b->k260, sizeof a->k260) || a->nmi_linea != b->nmi_linea || a->nmi_fin != b->nmi_fin ||
        a->k_disparo != b->k_disparo || a->k_proximo != b->k_proximo) return "K053260 o NMI del Z80";
    if (a->aud_n != b->aud_n || memcmp(a->aud_anillo, b->aud_anillo, sizeof a->aud_anillo)) return "audio";
    if (a->est_z80_nmi != b->est_z80_nmi || a->est_z80_irq != b->est_z80_irq || a->est_z80_irq_acep != b->est_z80_irq_acep ||
        a->est_z80_latch != b->est_z80_latch || a->est_z80_estado != b->est_z80_estado || a->est_z80_ym != b->est_z80_ym ||
        a->est_z80_sin_dispositivo != b->est_z80_sin_dispositivo || a->z80_ult_sin_dispositivo != b->z80_ult_sin_dispositivo)
        return "estadística del sonido";
    if (a->irq_k52109 != b->irq_k52109 || a->vblank_hecho != b->vblank_hecho || a->cuadro_ini != b->cuadro_ini ||
        a->wd_ultimo != b->wd_ultimo) return "tiempo o IRQ del K052109";
    if (a->est_irq != b->est_irq || a->est_irq_ack != b->est_irq_ack || a->est_wd_reset != b->est_wd_reset ||
        a->est_wd_toques != b->est_wd_toques || a->est_sonido != b->est_sonido || a->est_sin_logica != b->est_sin_logica)
        return "estadística de la placa";
    return NULL;
}

void kt2_run_resumen(const Kt2 *g, const char *set)
{
    printf("%s: IRQ de nivel 4: %lu (reconocidas %lu), toques al watchdog: %lu, reinicios por watchdog: %lu\n", set,
           (unsigned long)g->est_irq, (unsigned long)g->est_irq_ack, (unsigned long)g->est_wd_toques, (unsigned long)g->est_wd_reset);
    printf("%s: EEPROM: %lu lecturas, %lu escrituras, %lu borrados\n", set, (unsigned long)g->eeprom.n_op[0],
           (unsigned long)g->eeprom.n_op[1], (unsigned long)g->eeprom.n_op[4]);
    printf("%s: sonido: NMI del K053260 %lu, kludge del 68000 %lu (IRQ del Z80 aceptadas %lu), lecturas de latch %lu, accesos al "
           "YM2151 %lu, accesos del Z80 sin dispositivo %lu (último %04X)\n", set, (unsigned long)g->est_z80_nmi,
           (unsigned long)g->est_z80_irq, (unsigned long)g->est_z80_irq_acep, (unsigned long)g->est_z80_latch,
           (unsigned long)g->est_z80_ym, (unsigned long)g->est_z80_sin_dispositivo, (unsigned)g->z80_ult_sin_dispositivo);
    if (vid)
        printf("%s: dibujo: %u usos de funciones sin dibujar (imagen volteada o scroll por filas y columnas a la vez)\n", set, no_impl);
}
