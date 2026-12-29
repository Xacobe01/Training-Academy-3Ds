// Efectos de sonido. Se sintetizan al abrir la app; no hay archivos de audio.
// Usan los canales 8 a 15 (la musica va en los primeros).
#pragma once
#include <stdbool.h>
typedef enum {
    SFX_NONE,
    SFX_MOVE,    // la seleccion cambia de sitio
    SFX_OK,      // entrar, aceptar
    SFX_BACK,    // volver
    SFX_PAGE,    // otra pestana, dia o semana
    SFX_PICK,    // elegir un numero o una respuesta
    SFX_WEIGHT,  // sube o baja el peso: el tono sigue a los kilos
    SFX_EDGE,    // no hay mas en esa direccion
    SFX_DISC,    // disco que entra en su pin
    SFX_UNDISC,  // disco que sale
    SFX_SAVE,    // sello de serie guardada
    SFX_EXERCISE,// ejercicio completo
    SFX_RECORD,  // record personal
    SFX_ERASE,   // borrar
    SFX_ERROR,   // falta algo o no se puede
    SFX_TURN,    // le toca a otra persona
    SFX_TALK,    // el entrenador habla
    SFX_LAND,    // cae una letra del titulo
    SFX_COUNT,   // 3, 2, 1
    SFX_GO,      // ¡YA!
    SFX_PIN,     // pasador que entra en la pila de placas: el tono sigue a los kilos
    SFX_LIFT,    // las placas suben
    SFX_STACK,   // las placas bajan y golpean
    SFX_CABLE,   // el cable corre por la polea
    SFX_WHISTLE, // silbato: se acaba el descanso en mitad de un minijuego
    SFX_N
} Sfx;
#define SFX_RATE 24000
bool sfxInit(void);              // false: no hay sonido en la consola, la app sigue muda
bool sfxStep(void);              // prepara un efecto cada vez; false: ya estan todos
void sfxExit(void);
void sfxVolume(float v);         // 0 a 1
void sfxPlay(Sfx s, float pitch);// pitch 1 = tal cual, 2 = una octava mas agudo
int sfxRender(Sfx s, short *out, int max); // muestras escritas
