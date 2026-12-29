// Respuesta de los botones del menu principal: crecen, botan y se menean al elegirlos y al abrirlos.
#pragma once
#include "ui.h"
void menuPick(int i);                        // pasa a ser el elegido
void menuPress(int i);                       // se ha abierto
void menuStep(int sel);                      // una vez por dibujo; pide otro mientras algo se mueva
float menuGrow(int i);                       // pixeles que crece por cada lado
void menuView(int i, float w, float cx, float cy); // gira y estira lo que se dibuje despues, alrededor de (cx, cy)
bool menuTilted(int i);
float menuAway(float t);                     // parte del camino que ha salido el boton abierto, con t de 0 a 1 del cambio de pantalla
float menuIcon(int i, int sel, bool awake);  // giro del dibujo del boton
void menuSparks(float x, float y, float w, float h, float t);
