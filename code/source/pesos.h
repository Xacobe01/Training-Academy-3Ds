// La pantalla «Otro peso»: un teclado de cifras y los pesos guardados. p_pesos.c dibuja y dice que se ha pedido; los cambios los hace main.c.
#pragma once
#include "core.h"
#include "rutinas.h"
enum { PD_NADA, PD_ATRAS, PD_PONER /*v: kilos, como en las series; i: guardarlo*/, PD_QUITAR /*v*/ };
void pPadEnter(const Exercise *e, int w, const char *art); // w: el que lleva ahora
void pPadTop(void);
Act pPadBottom(void);
void pPadDropped(void); // se ha quitado el que estaba escrito
