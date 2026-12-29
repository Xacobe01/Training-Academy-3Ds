// Boceto: los mismos ejercicios en vista isometrica, en el mismo hueco de 220x92. Mismos cuadros que artDraw.
#pragma once
#include "dib_ejercicios.h"
extern float isoZoom; // para ensenarlo mas grande
bool isoHas(const char *code);
void isoDraw(const char *code, float x, float y, const ArtLoad *l, int f);
