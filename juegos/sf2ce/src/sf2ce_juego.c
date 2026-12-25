// license:BSD-3-Clause
// copyright-holders:Paul Leaman
/*
 * Street Fighter II' Champion Edition: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h). La E/S y las
 * lecturas de los chips de protección se midieron en MAME 0.289; qué mapeador y qué CPS-B lleva cada set y las rarezas de los
 * piratas salen de cps1_v.cpp de MAME 0.289 (cps1_config_table), con este aviso:
 *
 * BSD 3-Clause License. Copyright (c) Paul Leaman (el titular que anota el encabezado de cps1_v.cpp). All rights reserved.
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met: (1) redistributions of source code must retain the above copyright notice, this list of
 * conditions and the following disclaimer; (2) redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided
 * with the distribution; (3) neither the name of the copyright holder nor the names of its contributors may be used
 * to endorse or promote products derived from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include "cps1_juego.h"

#define NORMAL  { 0xFF, 0xFC, 0x9F }

/* Los chips de protección de cuatro hackeos: lo que difiere de la región de ROM */
static const Cps1Fija FIJAS_BHH[] = { { 0x201201, 0x02 }, { 0x281201, 0x40 } };
static const Cps1Fija FIJAS_RB2[] = { { 0x281201, 0x40 } };
static const Cps1Fija FIJAS_DONGB[] = { { 0x180000, 0x02 }, { 0x180001, 0x10 }, { 0x1F7040, 0x02 }, { 0x1F7041, 0x10 } };

static const Cps1Perfil PERFILES[] = {
    /* Las placas de Capcom y los hackeos que las usan tal cual */
    { .sets = "sf2ce sf2acc sf2acca sf2cebltw sf2ceea sf2ceec sf2ceja sf2cejb sf2cejc sf2cet sf2ceua sf2ceub sf2ceuc sf2dkot2 "
              "sf2rb3 sf2red sf2reda sf2redp2 sf2v004",
      .es = { CPS1_ES_6_BOTONES_B21, .dip = NORMAL }, .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29 } },
    { .sets = "sf2accp2",
      .es = { CPS1_ES_6_BOTONES_B21, .dip = { 0x7F, 0xE4, 0x9D } }, .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29 } },
    { .sets = "sf2bhh sf2rb",
      .es = { CPS1_ES_6_BOTONES_B21, .dip = NORMAL, .fijas = FIJAS_BHH, .n_fijas = ROM_N(FIJAS_BHH) },
      .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29 } },
    { .sets = "sf2rb2",
      .es = { CPS1_ES_6_BOTONES_B21, .dip = NORMAL, .fijas = FIJAS_RB2, .n_fijas = ROM_N(FIJAS_RB2) },
      .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29 } },
    { .sets = "sf2dongb",
      .es = { CPS1_ES_6_BOTONES_B21, .dip = NORMAL, .fijas = FIJAS_DONGB, .n_fijas = ROM_N(FIJAS_DONGB) },
      .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29 } },

    /* Piratas con las patadas en el byte alto */
    { .sets = "sf2amf sf2amf2 sf2koryu sf2m5 sf2m6 sf2m7 sf2yyc",
      .es = { CPS1_ES_PIRATA, .mul = CPS1_MUL, .id_reg = CPS1_SIN, .dip = NORMAL },
      .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29, .pirata = 0x41 } },
    { .sets = "sf2m2",
      .es = { CPS1_ES_PIRATA, .mul = CPS1_MUL, .id_reg = CPS1_SIN, .dip = { 0xFF, 0xEC, 0x9F } },
      .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29, .pirata = 0x41 } },
    { .sets = "sf2m4",
      .es = { CPS1_ES_PIRATA, .mul = CPS1_SIN_MUL, .id_reg = CPS1_SIN, .dip = { 0xFF, 0xF4, 0x9F } },
      .video = { .cpsb = &cps1_b_pirata, .mapa = &cps1_stf29, .pirata = 0x41 } },
    /* y con otra ventana al CPS-A y más RAM (las ventanas de más salen de los mapas de cps1.cpp) */
    { .sets = "sf2m10 sf2ceupl",
      .es = { CPS1_ES_PIRATA, .mul = CPS1_SIN_MUL, .id_reg = CPS1_SIN, .dip = NORMAL },
      .video = { .cpsb = &cps1_b_pirata, .mapa = &cps1_stf29, .pirata = 0x41, .cpsa2 = 0x1A2, .cpsa2_tam = 0x12 },
      .ram_extra = 1 },
    /* Los que mueven las entradas y los latches de sonido y no tienen CPS-B legible */
    { .sets = "sf2level sf2m3 sf2m8 sf2re",
      .es = { .cpsb = 0x140, .mul = CPS1_SIN_MUL, .id_reg = CPS1_SIN, .in2 = 0x186, .in2_forma = CPS1_IN2_DOBLE, .in0 = 0x28,
              .in1 = 0x10, .doble = 1, .dip = NORMAL, .latch = 0x190 },
      .video = { .cpsb = &cps1_b_pirata, .mapa = &cps1_stf29, .pirata = 0x42, .cpsa2 = 0x1A0, .cpsa2_tam = 0x24,
                 .capas2 = 0x1C4 } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x600000, 12, PERFILES, ROM_N(PERFILES) };
