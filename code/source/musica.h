// Musica de fondo: un tema estereo en bucle, con fundido al cambiar, y melodias cortas por encima.
// Usa los canales 0 a 7; los efectos, del 8 al 15.
//
// Los cuatro primeros temas y las melodias se quedan cargados desde el arranque. Los demas se cargan al pedirlos y se
// sueltan solos cuando dejan de sonar. Mientras uno carga sigue sonando el anterior.
#pragma once
#include <stdbool.h>

typedef enum {
    M_NONE = -1,
    M_TITLE, M_MENU, M_TRAIN, M_END,                      // siempre cargados
    M_PLAN, M_DIARY, M_ARCADE, M_ACTION, M_HEAD, M_PUSHUP, M_AWARDS, // se cargan al pedirlos
    NSONG
} Song;
// M_PLAN: crear rutinas y catalogo. M_DIARY: diario, calendario, progreso y grafico. M_HEAD: juegos de cabeza y preguntas. M_AWARDS: logros y nivel.
typedef enum { J_INTRO, J_RESULT, J_RECORD, J_MEDAL, J_TROPHY, NJINGLE } Jingle; // presentacion del juego, resultado, resultado con record; record en el entreno y logro

// Flexiones al compas: 25 compases de 4 golpes. Se baja en el golpe 1 y se sube en el 3.
enum { PUSHUP_BPM = 100, PUSHUP_FIRST = 2400, PUSHUP_LEN = 60000 }; // ms del primer golpe que cuenta y de toda la partida

bool musicInit(void);       // false: la consola no tiene dspfirm.cdc; el resto de funciones no hacen nada
void musicExit(void);       // calla y deja de leer
void musicFree(void);       // suelta las canciones: cuando ya nadie use el sonido, despues de sfxExit
void musicHold(bool hold);  // para la lectura de la SD al dormir o ir a HOME, y la sigue al volver
void musicSoon(Song s);     // este tema va a hacer falta: empieza a cargarlo. No espera; vale repetirla
void musicPlay(Song s);     // la misma cancion sigue por donde iba. M_TRAIN tambien sigue al volver de un tema de los que se piden
void musicStart(Song s);    // como musicPlay, pero desde el principio
bool musicReady(Song s);    // ya esta cargada
int musicPos(void);         // ms desde el primer compas del tema que suena; -1: no hay sonido o aun no ha empezado
void musicJingle(Jingle j); // suena una vez, con la musica por debajo
void musicPrize(Jingle j, float vol); // J_MEDAL o J_TROPHY, con el volumen de los efectos (0 a 1). Si ya suena uno, el otro va detras
void musicVolume(int pct);  // 0 a 100
void musicRoom(float peak, float vol, int ms); // la musica deja sitio a un efecto fuerte: su pico y su volumen, 0 a 1
void musicAlarm(float peak, float vol, int ms); // igual, pero baja siempre: un aviso que hay que oir
void musicTick(void);       // una vez por cuadro
