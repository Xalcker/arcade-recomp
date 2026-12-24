/*
 * Lo propio de Sunset Riders (Konami 1991) dentro de la placa konami-tmnt2 (placas/konami-tmnt2/src/kt2.h, que incluye este
 * archivo). Mapa según MAME (ssriders_main_map); está resumido en la ficha (juegos/ssriders/ficha.md). Frente a TMNT2
 * cambian los tamaños de las ROM, el ancho visible, la mezcla del K053260, la protección (una simulación de MAME en
 * ss_prot.c) y los detalles de abajo.
 */
#ifndef KT2_JUEGO_H
#define KT2_JUEGO_H

#define KT2_ID        "ssriders"    /* el nombre del juego y de su set padre */

/* Programa del 68000: 0x000000-0x0BFFFF (768 KB, cuatro archivos entrelazados por byte) */
#define KT2_ROM_TAM      0xC0000u
#define KT2_ROM_DATOS    0xC0000u
#define KT2_KMUESTRAS_TAM 0x100000u                 /* 064e06.1d, 1 MB */
#define KT2_SPRITES_TAM  0x200000u                  /* 2 MB */

/* El área visible es de 288 columnas, desde la 16 */
#define KT2_ANCHO 288
#define KT2_X0    16
/* Con volteo, el píxel de origen de un sprite se cuenta como 15 menos el del sentido normal (0; con 1, desde el otro
 * extremo del destino) */
#define KT2_VOLTEO_EN_DESTINO 0

#define KT2_AUD_K260_GANANCIA 0.70                  /* YM2151 a 1,0 y K053260 a 0,70 por lado */

/* Lo que se lee de una dirección sin dispositivo o que no se puede leer: todo unos */
#define KT2_BUS_VACIO 0xFFFFu
/* 1 si una lectura de programa sin dispositivo también anota la dirección en ult_sin_dispositivo */
#define KT2_FETCH_ANOTA 0
/* El vblank que ve el puerto 0x1C0102, con `t` en ciclos desde el inicio del cuadro (negativo antes del primero) */
#define KT2_EN_VBLANK(t) ((t) >= (int64_t)KT2_CICLOS_VBLANK)

#define KT2_PROT_BYTES 4u                           /* 0x1C0800-0x1C0803 (solo se lee 0x1C0800) */
/* Al escribir el registro de la IRQ del K052109 se anotan el PC y el valor (diagnóstico de F2) */
#define KT2_ANOTA_IRQ_REG(g, v) ((g)->irq_reg_pc = (u32)(g)->cpu.pc, (g)->irq_reg_val = (v))
/* El encendido borra la RAM, la memoria de los chips y las estadísticas (1) o da por hecho que la estructura ya está en
 * cero y solo enciende la EEPROM y el sonido (0) */
#define KT2_ENCENDIDO_BORRA 0
/* Lo que solo tiene este juego y el encendido también borra: nada (no se llama con KT2_ENCENDIDO_BORRA a 0) */
#define KT2_BORRAR_PROPIO(g) ((void)(g))

/* El volcado del oráculo (docs/ORACULO.md): las dos pilas del 68000 están en medio de la RAM (la de usuario acaba en
 * 0x104C00 y la de supervisor en 0x104E00, vector 0, con 0x200 bytes cada una), así que la RAM sin pilas son dos tramos,
 * como { desplazamiento, tamaño }: ram_baja_sin_pila y ram_alta_sin_pila */
#define KT2_ORACULO_REGIONES { { 0x000u, 0xA00u }, { 0xE00u, KT2_RAM_TAM - 0xE00u } }
/* Las escrituras del 68000 que anota el volcado: el K053260 y el disparo de la IRQ del Z80 (sin lecturas) */
#define KT2_ORACULO_OBSERVA(a) ((a) >= 0x5C0600u && (a) <= 0x5C0605u)

/* El estado guardado (kt2_formato.c) */
#define KT2_ESTADO_MINIMO 20u
#define KT2_ESTADO_TAM    (sizeof(Kt2) + 4096u)         /* lo más que puede ocupar: las ROM van a cero y dejan sitio */
#define KT2_ESTADO_MAXIMO (sizeof(Kt2) + 8192u)         /* lo más grande que se intenta leer */

/* El recompilador (kt2recomp.c) */
#define KT2_RECOMP_PROGRAMA  "ssrecomp"
#define KT2_RECOMP_VECTORES  256
/* ¿RAM o un chip de la placa? Un acceso absoluto ahí es señal de que un tramo suelto es código */
#define KT2_RECOMP_ES_DISPOSITIVO(a) (((a) >= 0x104000u && (a) < 0x700000u) || (a) >= 0xC00000u)

struct Kt2 {
    KT2_CAMPOS_CPU
    KT2_CAMPOS_MEMORIA
    u8   k53251[0x20];          /* prioridad 0x5C0700 (solo bytes impares) */
    u16  k53245_buf[0x400];     /* búfer de sprites del K053245 (128 sprites de 8 palabras): lo llena el registro 6 */
    struct Kt2Video *video;     /* NULL, o el renderizador (kt2_video.h): foto del vídeo al empezar el cuadro y el vblank */
    KT2_CAMPOS_PUERTOS
    KT2_CAMPOS_REG_1C
    Z80  z80;                   /* registros del Z80 (nucleos/z80) */
    u8   zrom[KT2_ZROM_TAM];    /* programa del Z80 (064e01.2f): se leen 0x0000-0xEFFF */
    KT2_CAMPOS_Z80_YM
    u8   z80_en_paso;           /* 1 mientras corre una instrucción del Z80 */
    u8   nmi_rearme;            /* 1 si la instrucción escribió 0xFC00: se aplica al acabar, en el ciclo de la escritura */
    u64  nmi_fin;               /* hasta cuándo el K053260 no puede pedir NMI (4 T tras escribir 0xFC00) */
    KT2_CAMPOS_K260
    u8   kmuestras[KT2_KMUESTRAS_TAM];  /* 064e06.1d: muestras del K053260 */
    KT2_CAMPOS_AUDIO
    KT2_CAMPOS_ENTRADAS

    /* Tiempo y cuadros */
    u64  cuadro_ini;            /* ciclo en que empezó el cuadro actual */
    u64  wd_ultimo;             /* ciclo del último toque al watchdog */
    u8   reinicio_wd;           /* 1 si el último kt2_despues reinició el 68000 (lo lee el código recompilado) */
    u64  met_c0;                /* ciclo en que empezó la instrucción en curso del código recompilado (métrica) */
    int  vblank_hecho;          /* 1 si ya se emitió la IRQ de este cuadro */
    u32  cuadros;

    /* Estadística (sscheck y las pruebas) */
    KT2_CAMPOS_EST_IRQ
    u32  irq_reg_pc, irq_reg_val; /* PC y valor de la última escritura a 0x1D00 */
    KT2_CAMPOS_EST_WD
    u32  est_prot_lecturas;     /* lecturas de 0x1C0800 (todas) */
    u32  est_prot_desconocida;  /* lecturas de 0x1C0800 con un comando que la simulación no conoce */
    u32  prot_pc, prot_cmd;     /* PC y comando de la última lectura desconocida */
    u32  est_prot_prio;         /* escrituras a 0x1C0802 (prioridad de sprites) */
    KT2_CAMPOS_EST_SONIDO
};

/* Imagen de fábrica de la EEPROM (128 bytes), calculada desde la ROM ya cargada: la tabla de valores por defecto que lleva el
 * programa, la firma que el juego comprueba y el checksum. Devuelve 0 si la ROM tiene la firma esperada; si no, 1 (otra
 * revisión del programa: no se inventa la imagen). Está en kt2_sets.c */
int ss_eeprom_de_fabrica(const Kt2 *g, u8 out[128]);

#endif
