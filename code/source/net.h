#pragma once
#include <stdbool.h>
// Pagina web en la red local, solo mientras el codigo de «Exportar» esta en pantalla. Lo que sale, en web.c.
bool netStart(void);
bool netPoll(void); // una vez por cuadro, nunca espera; false si se ha perdido la wifi
void netStop(void);
const char *netAddress(void); // "" si no hay conexion
void netReset(void); // pone a cero las descargas
int netVisits(void); // descargas completas
