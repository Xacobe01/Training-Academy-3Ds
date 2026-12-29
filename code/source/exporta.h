// La pantalla «Exportar»: que se lleva el movil, las tarjetas de la semana, el codigo y la ayuda. Lo que sale por la wifi, en web.c.
#pragma once
#include "web.h"
typedef enum { XA_NONE, XA_SHARE, XA_STOP, XA_OUT, XA_TRAIN } ExportAct; // empezar a compartir webSel, dejarlo, volver al menu o ir a entrenar
void pExportEnter(void);
void pExportTop(bool net, const char *address);
ExportAct pExportBottom(bool net, int visits);
bool pExportShares(void); // el codigo esta puesto: hay que tener la wifi
bool pExportCoach(bool net); // sale el entrenador
void pExportSay(bool net);
