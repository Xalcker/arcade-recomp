// license:BSD-3-Clause
// copyright-holders:Paul Leaman
/*
 * Street Fighter II' Hyper Fighting: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h). La E/S se midió
 * en MAME 0.289; qué mapeador y qué CPS-B lleva sale de cps1_v.cpp de MAME 0.289 (cps1_config_table), con este aviso:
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

static const Cps1Perfil PERFILES[] = {
    { .sets = "sf2hf sf2hfj sf2hfu",
      .es = { CPS1_ES_6_BOTONES_B21, .dip = { 0xFF, 0xFC, 0x9F } }, .video = { .cpsb = &cps1_b21, .mapa = &cps1_stf29 } },
};

const Cps1Juego cps1_juego = { &cps1_roms, 0x600000, 12, PERFILES, ROM_N(PERFILES) };
