/*
 * Las ayudas de los programas sin ventana de la placa (kt2_diag.h).
 */
#include <stdio.h>
#include <string.h>

#include "kt2_diag.h"
#include "kt2_sonido.h"
#include "png.h"

/* --- WAV --- */

static const char *wav_ruta;
static FILE *wav_f;
static u32 wav_muestras;

static void wav_u32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }

/* Cabecera WAV de 44 bytes para `muestras` muestras estéreo de 16 bits */
static void wav_cabecera(u8 h[44], u32 muestras)
{
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0", 24);
    wav_u32(h + 4, 36u + muestras * 4u);
    wav_u32(h + 24, KT2_AUD_FRECUENCIA);
    wav_u32(h + 28, KT2_AUD_FRECUENCIA * 4u);
    h[32] = 4; h[33] = 0; h[34] = 16; h[35] = 0;
    memcpy(h + 36, "data", 4);
    wav_u32(h + 40, muestras * 4u);
}

int kt2_wav_abrir(const char *ruta)
{
    if (!ruta) return 0;
    wav_ruta = ruta;
    wav_muestras = 0;
    wav_f = fopen(ruta, "wb");
    if (!wav_f) { fprintf(stderr, "FALLA: no se pudo crear %s\n", ruta); return 1; }
    u8 h[44];
    wav_cabecera(h, 0);
    fwrite(h, 1, sizeof h, wav_f);
    return 0;
}

void kt2_wav_cuadro(Kt2 *g)
{
    if (!wav_f) return;
    int16_t buf[2 * 1024];
    size_t n;
    while ((n = kt2_audio_leer(g, buf, 1024)) > 0) {
        u8 b[4 * 1024];
        for (size_t i = 0; i < 2 * n; i++) { b[2 * i] = (u8)(buf[i] & 0xff); b[2 * i + 1] = (u8)((buf[i] >> 8) & 0xff); }
        fwrite(b, 4, n, wav_f);
        wav_muestras += (u32)n;
    }
}

void kt2_wav_cerrar(void)
{
    if (!wav_f) return;
    u8 h[44];
    wav_cabecera(h, wav_muestras);
    fseek(wav_f, 0, SEEK_SET);
    fwrite(h, 1, sizeof h, wav_f);
    fclose(wav_f);
    wav_f = NULL;
    printf("audio: %u muestras (%.2f s) en %s\n", wav_muestras, (double)wav_muestras / KT2_AUD_FRECUENCIA, wav_ruta);
}

/* --- Imagen --- */

void kt2_foto(Kt2Video *vid, const char *carpeta, long cada, long k, unsigned *no_impl)
{
    if (!carpeta || !vid || (k + 1) % cada) return;
    static u8 rgb[KT2_ANCHO * KT2_ALTO * 3];
    if (!kt2_video_dibujar(vid, rgb, no_impl)) return;
    char ruta[1024];
    snprintf(ruta, sizeof ruta, "%s/cuadro_%05ld.png", carpeta, k + 1);
    if (png_escribir_rgb(ruta, rgb, KT2_ANCHO, KT2_ALTO)) fprintf(stderr, "no se pudo escribir %s\n", ruta);
    unsigned sombra, resalte, atenuado;
    kt2_video_estadistica(vid, &sombra, &resalte, &atenuado);
    printf("cuadro %ld: píxeles en sombra %u, en resalte %u, con atenuado %u\n", k + 1, sombra, resalte, atenuado);
}

void kt2_variante(Kt2Video *vid, long cuadro)
{
    if (!vid) return;
    long i = (cuadro - 1500) / 10;
    if (cuadro < 1500 || i >= 36) { kt2_video_forzar(vid, 0, 0, 0, 0, 0); return; }
    static const int en[3] = { 0x3E, 0x2E, 0x3D }, dv[3] = { 0, 3, 7 }, dc[2] = { 0x00, 0x10 };
    kt2_video_forzar(vid, 1, dv[(i / 3) % 3], dc[(i / 9) % 2], en[i % 3], (int)((i / 18) % 2));
}

/* --- Traza y comparación --- */

int kt2_escribir_traza(const char *ruta, const u32 *t)
{
    FILE *f = fopen(ruta, "w");
    if (!f) { fprintf(stderr, "FALLA: no se pudo crear %s\n", ruta); return 1; }
    size_t n = 0;
    for (size_t i = 0; i < KT2_ROM_TAM / 2; i++)
        if (t[i] & 0x80000000u) {
            u32 pc = t[i] & 0x7FFFFFFFu;
            fprintf(f, "%02X:%06X\n", (unsigned)(pc >> 19), (unsigned)pc);
            n++;
        }
    fclose(f);
    printf("traza: %zu instrucciones de la ROM en %s\n", n, ruta);
    return 0;
}

const char *kt2_comparar(const Kt2 *a, const Kt2 *b)
{
    if (a->cyc != b->cyc) return "ciclos";
    if (memcmp(a->cpu.d, b->cpu.d, sizeof a->cpu.d) || memcmp(a->cpu.a, b->cpu.a, sizeof a->cpu.a) || a->cpu.osp != b->cpu.osp)
        return "registros";
    if (a->cpu.pc != b->cpu.pc || m68k_get_sr(&a->cpu) != m68k_get_sr(&b->cpu)) return "PC o SR";
    if (a->cpu.ipl != b->cpu.ipl || a->cpu.stopped != b->cpu.stopped || a->cpu.halted != b->cpu.halted)
        return "IRQ pendiente o CPU detenido";
    if (memcmp(a->ram, b->ram, sizeof a->ram)) return "RAM principal";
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
        a->wd_ultimo != b->wd_ultimo || a->cuadros != b->cuadros) return "tiempo o IRQ del K052109";
    if (a->est_irq != b->est_irq || a->est_irq_ack != b->est_irq_ack || a->est_wd_reset != b->est_wd_reset ||
        a->est_wd_toques != b->est_wd_toques || a->est_sonido != b->est_sonido || a->est_sin_logica != b->est_sin_logica)
        return "estadística de la placa";
    if (a->unmapped != b->unmapped || a->ult_sin_dispositivo != b->ult_sin_dispositivo ||
        memcmp(a->exc_count, b->exc_count, sizeof a->exc_count)) return "accesos sin dispositivo o excepciones";
    return kt2_comparar_juego(a, b);
}
