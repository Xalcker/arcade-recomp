#include "controles.h"

#define UMBRAL_EJE 16000        /* cuánto hay que mover la palanca de un mando */

static SDL_Gamepad *mando[ARCADE_JUGADORES];

void controles_mando_abrir(SDL_JoystickID id)
{
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (mando[i] && SDL_GetGamepadID(mando[i]) == id) return;
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (!mando[i]) { mando[i] = SDL_OpenGamepad(id); return; }
}

void controles_mando_cerrar(SDL_JoystickID id)
{
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (mando[i] && SDL_GetGamepadID(mando[i]) == id) {
            SDL_CloseGamepad(mando[i]);
            mando[i] = NULL;
        }
}

void controles_cerrar(void)
{
    for (int i = 0; i < ARCADE_JUGADORES; i++) {
        if (mando[i]) SDL_CloseGamepad(mando[i]);
        mando[i] = NULL;
    }
}

/* El mando i es el jugador i: cruceta o palanca izquierda; Start y Back (moneda); los botones de juego según cuántos tenga
 * (arcade_mando_botones). Cualquiera abre el menú con LB+RB y lo mueve: A acepta y B vuelve */
static void leer_mando(int i, int botones, uint8_t pulsada[AC_TOTAL])
{
    static const struct { int accion; SDL_GamepadButton boton; } fijos[] = {
        { AC_ARR, SDL_GAMEPAD_BUTTON_DPAD_UP },     { AC_ABA, SDL_GAMEPAD_BUTTON_DPAD_DOWN },
        { AC_IZQ, SDL_GAMEPAD_BUTTON_DPAD_LEFT },   { AC_DER, SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
        { AC_START, SDL_GAMEPAD_BUTTON_START },     { AC_MONEDA, SDL_GAMEPAD_BUTTON_BACK },
    };
    static const struct { unsigned bit; SDL_GamepadButton boton; } de_juego[] = {
        { MANDO_OESTE, SDL_GAMEPAD_BUTTON_WEST },   { MANDO_SUR, SDL_GAMEPAD_BUTTON_SOUTH },
        { MANDO_ESTE, SDL_GAMEPAD_BUTTON_EAST },    { MANDO_NORTE, SDL_GAMEPAD_BUTTON_NORTH },
        { MANDO_DERECHO, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER },
    };
    SDL_Gamepad *g = mando[i];
    for (size_t b = 0; b < SDL_arraysize(fijos); b++)
        if (SDL_GetGamepadButton(g, fijos[b].boton)) pulsada[AC_DE(i, fijos[b].accion)] = 1;
    unsigned mando_juego = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > UMBRAL_EJE ? MANDO_GATILLO : 0;
    for (size_t b = 0; b < SDL_arraysize(de_juego); b++)
        if (SDL_GetGamepadButton(g, de_juego[b].boton)) mando_juego |= de_juego[b].bit;
    unsigned juego = arcade_mando_botones(botones, mando_juego);
    for (int k = 0; k < ARCADE_BOTONES; k++)
        if (juego & (1u << k)) pulsada[AC_DE(i, AC_BOTON(k))] = 1;
    int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
    if (x < -UMBRAL_EJE) pulsada[AC_DE(i, AC_IZQ)] = 1;
    if (x > UMBRAL_EJE) pulsada[AC_DE(i, AC_DER)] = 1;
    if (y < -UMBRAL_EJE) pulsada[AC_DE(i, AC_ARR)] = 1;
    if (y > UMBRAL_EJE) pulsada[AC_DE(i, AC_ABA)] = 1;

    if (y < -UMBRAL_EJE || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP)) pulsada[AC_M_ARR] = 1;
    if (y > UMBRAL_EJE || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) pulsada[AC_M_ABA] = 1;
    if (x < -UMBRAL_EJE || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) pulsada[AC_M_IZQ] = 1;
    if (x > UMBRAL_EJE || SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) pulsada[AC_M_DER] = 1;
    if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_SOUTH)) pulsada[AC_M_ACEPTAR] = 1;
    if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_EAST)) pulsada[AC_M_ATRAS] = 1;
    if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) &&
        SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) pulsada[AC_MENU] = 1;
}

void controles_leer(const Config *c, int botones, uint8_t pulsada[AC_TOTAL])
{
    int n = 0;
    const bool *estado = SDL_GetKeyboardState(&n);
    SDL_Keymod mod = SDL_GetModState();
    for (int s = 0; s < n; s++)
        if (estado[s]) config_tecla(c, (SDL_Scancode)s, (mod & SDL_KMOD_SHIFT) != 0, pulsada);
    if (mod & SDL_KMOD_ALT) pulsada[AC_M_ACEPTAR] = 0;       /* Alt+Enter es la pantalla completa */
    for (int i = 0; i < ARCADE_JUGADORES; i++)
        if (mando[i]) leer_mando(i, botones, pulsada);
}

SDL_Scancode controles_guion(const ArcadeGuion *g, long vuelta, const Config *c, uint8_t pulsada[AC_TOTAL])
{
    SDL_Scancode nueva = SDL_SCANCODE_UNKNOWN;
    arcade_guion_aplicar(g, vuelta, pulsada);
    for (int i = 0; i < g->n; i++) {
        if (g->linea[i].accion >= 0 || vuelta < g->linea[i].desde || vuelta >= g->linea[i].hasta) continue;
        SDL_Scancode s = SDL_GetScancodeFromName(g->linea[i].tecla);
        config_tecla(c, s, 0, pulsada);
        if (vuelta == g->linea[i].desde) nueva = s;
    }
    return nueva;
}
