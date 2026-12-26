/*
 * La placa de mentira de test_z80_gen.py, sobre la de nucleos/bus_z80/pruebas. Sin CON_GENERADO es el recompilador, que solo lee
 * imágenes. Con CON_GENERADO, y lo que él generó, corre el programa con el intérprete y con el código recompilado a la vez y los
 * compara:
 *
 *   placa_gen IMAGEN VECTOR CUADROS        VECTOR: el byte del bus en hexadecimal
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bus_z80.h"
#include Z80_HOST_HEADER

static const BusZ80Rango RANGOS[] = {
    BUS_Z80_ROM(0x0000, 0x00FF, 0x0000, rom, NULL),         /* dos filas seguidas: son un solo tramo */
    BUS_Z80_ROM(0x0100, 0x0FFF, 0x0000, rom[0x100], NULL),
    BUS_Z80_RAM(0x4000, 0x47FF, 0x2000, ram, NULL),
    BUS_Z80_ROM(0x8000, 0x8FFF, 0x0000, rom[0x8000], NULL),
};
const BusZ80Mapa z80_mapa = { .rangos = RANGOS, .n = BUS_Z80_FILAS(RANGOS), .mascara = 0xFFFF };
const BusZ80Mapa z80_puertos = { .mascara = 0xFF };

static unsigned char vector;
unsigned char placa_vector(const Placa *g) { (void)g; return vector; }

static int leer_imagen(const char *ruta, u8 *rom, size_t max, size_t *tam)
{
    FILE *f = ruta ? fopen(ruta, "rb") : NULL;
    if (!f) return 1;
    *tam = fread(rom, 1, max, f);
    fclose(f);
    return 0;
}

#ifndef CON_GENERADO

#include "z80_gen.h"

static int cargar(const char *carpeta, const char *set, const char *imagen, const uint8_t **rom, size_t *tam, char *err,
                  size_t errn)
{
    static u8 bytes[0x9000];
    (void)carpeta;
    (void)set;
    if (leer_imagen(imagen, bytes, sizeof bytes, tam)) { snprintf(err, errn, "esta placa solo lee una imagen (--imagen)"); return 1; }
    *rom = bytes;
    return 0;
}

/* La rutina que el programa modifica cada vez: add a,n / ret, con un 0 o un 1. La otra que copia a la RAM no se dice, y esa la hace el
 * intérprete */
static int copias(const uint8_t *rom, size_t tam, Z80GenCopia *c)
{
    (void)rom;
    (void)tam;
    c[0] = (Z80GenCopia){ 0x4120, 3, { 0xC6, 0x00, 0xC9 } };
    c[1] = (Z80GenCopia){ 0x4120, 3, { 0xC6, 0x01, 0xC9 } };
    return 2;
}

int main(int argc, char **argv)
{
    static const uint16_t VECTORES[] = { 0x00F0, 0x00F2 };      /* el segundo no apunta a código: no es una semilla */
    static const Z80GenPlaca placa = {
        .programa = "pruebagen", .prefijo = "prueba", .set_padre = "prueba", .mapa = &z80_mapa, .vectores = VECTORES,
        .n_vectores = 2, .cargar = cargar, .copias = copias,
    };
    return z80_gen(argc, argv, &placa);
}

#else

#include "prueba_recomp.h"

METRICA_DEFINIR

static Placa a, b;              /* con el intérprete y con el código recompilado */
static u64 pedida[2], fin[2];
static u32 huella[2], atendidas[2];
int prueba_reinicio;

/* Tras cada instrucción, igual en las dos: la IRQ cada 997 ciclos, que se queda pedida hasta que el Z80 la atiende, y el fin del
 * cuadro cada 10 000. La huella dice que las instrucciones y los ciclos son los mismos, una por una */
int prueba_despues(Placa *g)
{
    const int i = g == &b;
    huella[i] = (huella[i] ^ (u32)g->cyc ^ (u32)g->cpu.pc << 16) * 16777619u;
    if (g->cyc >= pedida[i]) { pedida[i] += 997; g->cpu.irq = 1; }
    return g->cyc >= fin[i];
}

void z80_int_ack(Placa *g, int nivel) { atendidas[g == &b] += (u32)nivel; g->cpu.irq = 0; }

static int distintas(void)
{
    return memcmp(&a.cpu, &b.cpu, sizeof a.cpu) || a.cyc != b.cyc || memcmp(a.ram, b.ram, sizeof a.ram) || huella[0] != huella[1] ||
           atendidas[0] != atendidas[1] || a.unmapped != b.unmapped;
}

int main(int argc, char **argv)
{
    size_t tam;
    if (argc != 4 || leer_imagen(argv[1], a.rom, sizeof a.rom, &tam)) return 2;
    vector = (unsigned char)strtoul(argv[2], NULL, 16);
    memcpy(b.rom, a.rom, sizeof a.rom);
    static u32 traza[sizeof a.rom];
    a.trace = traza;
    z80_reset(&a.cpu);
    z80_reset(&b.cpu);
    metrica_reiniciar(&b);
    pedida[0] = pedida[1] = 997;
    for (int k = 0; k < atoi(argv[3]); k++) {
        fin[0] = fin[1] = 10000u * (u64)(k + 1);
        z80_correr(&a, prueba_despues, NULL);
        z80_correr(&b, prueba_despues, z80_nativo);
        if (distintas()) {
            printf("DIFERENCIA en el cuadro %d: PC %04X y %04X\n", k, a.cpu.pc, b.cpu.pc);
            return 1;
        }
    }
    printf("ciclos %llu irq %u nativas %llu interpretadas %llu falta %llu ram %llu espera %llu entrada %llu\nmarcas", (unsigned long long)b.cyc,
           atendidas[1], metrica.ins_nat, metrica.ins_int, metrica.motivo[MOTIVO_FALTA], metrica.motivo[MOTIVO_RAM], metrica.espera,
           metrica.irq);
    for (int i = 0; i < 17; i++) printf(" %02X", b.ram[i]);
    printf("\ntraza");
    for (u32 i = 0; i < sizeof a.rom; i++) if (traza[i]) printf(" %04X", (unsigned)(traza[i] & 0xFFFF));
    puts("");
    return 0;
}

#endif
