// Lo que no se mueve de la vista isometrica (alfombra y aparato), pintado una vez en una imagen: cada cuadro solo la pone.
#pragma once
#include <citro2d.h>
typedef void (*IsoPaint)(bool front, float x, float y); // pinta una capa con el hueco del dibujo en x, y
bool isoCapaInit(C3D_RenderTarget *back);  // back: la pantalla en la que se dibuja, para volver a ella
void isoCapaForget(void);                  // al volver de HOME o de la tapa: se pinta otra vez
bool isoCapa(const char *code, bool other, bool front, float x, float y, IsoPaint paint); // false: no hay imagen, hay que pintarlo a mano
