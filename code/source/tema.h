// Temas: el aspecto de la app. Un tema son unos colores, un material para los botones y sus dibujos.
// Solo hay uno cargado. El 0 es el de siempre y no lleva material ni dibujos de mas.
#pragma once
#include <3ds.h>
#include <citro2d.h>
#include <stdbool.h>
#include "textos.h"
typedef enum { TM_ORIGINAL, TM_BARRIO, TM_COMERCIAL, TM_PARQUE, TM_CASA, TM_INSTITUTO, NTEMAS } Tema;
typedef enum { MT_LISO, MT_CLARO /*solo brillos*/, MT_DOS /*brillos y sombras*/, MT_PLASTICO /*sin dibujo: un reflejo*/ } Material;
typedef struct {
    const char *key;    // en ajustes.txt: «tema=barrio». No cambiarlo nunca
    Text name, about;
    Material mat;
    bool bolts;         // remaches en las esquinas de botones y tarjetas
    u32 soft, card, cardE, shadow, board, track, sun, sunE;
    u32 pend;           // puntos del camino por hacer y ejercicio a medias: que no parezca el verde de hecho
    u32 sunHi, sunTop;  // lo mas claro del amarillo cuando late: en los botones y en la portada
    u32 floor, floorD;  // suelo de la portada, de la cuenta atras y de la vuelta; y la sombra del entrenador
    u32 ring, ringD;    // aro del reloj de la portada, y su sombra
    u32 foot;           // la version, en la portada
    u32 bat;            // por dentro de la bateria
    u32 gym, gymL;      // suelo de la prueba y de la fiesta, y una viga
    u32 wood, woodL, woodD; // estante de los discos
    u32 plate[6], plateE[6];
    u32 shirt, pants;   // la ropa del muñeco de los ejercicios: que se distinga de los hierros y del trazo
} Theme;
extern const Theme THEMES[NTEMAS];
extern const Theme *th; // el que esta puesto
extern C2D_SpriteSheet sheetScene; // la portada; NULL en el original
bool themeStart(int i);          // los fondos, para la pantalla de carga
bool themeSprites(void);         // y el resto
bool themeSwap(int i);           // cambia de tema con la app en marcha: entre cuadros, con la pantalla ya dibujada. Si no puede, vuelve al original
void themeFree(void);
void themeSample(int i);         // la muestra de uno, para elegirlo: carga esa y suelta la de antes; -1, ninguna; -2, como este
C2D_Image *themeSampleImg(void); // NULL si no se ha podido cargar
int themeIndex(const char *key); // el original si no lo conoce
