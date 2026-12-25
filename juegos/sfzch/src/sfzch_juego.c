// license:BSD-3-Clause
// copyright-holders:Paul Leaman
/*
 * Street Fighter Zero (CPS Changer): lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h). La E/S se midió
 * en MAME 0.289; el mapeador y qué CPS-B lleva salen de cps1_v.cpp de MAME 0.289 (mapper_* y cps1_config_table), con este aviso:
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

static const Cps1Mapa SFZ63B = {
    { 0x8000, 0x8000, 0x8000, 0x8000 }, 4,
    { { CPS1_TILE_TODOS, 0x00000, 0x07FFF, 0 }, { CPS1_TILE_TODOS, 0x08000, 0x0FFFF, 1 }, { CPS1_TILE_TODOS, 0x10000, 0x17FFF, 2 },
      { CPS1_TILE_TODOS, 0x18000, 0x1FFFF, 3 } }
};

/* El CPS Changer: Select en vez de monedas y los botones repartidos entre IN0 e IN1 */
static const Cps1Perfil PERFILES[] = {
    { .sets = "sfzch sfach sfzbch",
      .es = { .cpsb = 0x140, .mul = CPS1_MUL, .id_reg = CPS1_SIN, .in2_forma = CPS1_IN2_NADA, .in0 = 0x18, .changer = 1,
              .dip = { 0xFF, 0xFF, 0xFF }, .latch = 0x180 },
      .video = { .cpsb = &cps1_b21, .mapa = &SFZ63B } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x800000, 12, PERFILES, ROM_N(PERFILES) };
