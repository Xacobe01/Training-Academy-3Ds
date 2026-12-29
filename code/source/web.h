// Lo que se puede llevar al movil: que hay en cada pagina y como son los archivos. Se hace en memoria al pedirlo; no escribe nada en la SD.
// Sin nada de la consola: se prueba en PC. net.c solo lo envia.
#pragma once
#include "semana.h"
typedef enum { WEB_CARDS, WEB_SETS, WEB_DIARY, WEB_ALL, NWEB } WebWhat;
typedef struct { WebWhat what; bool weight, notes, feel; } WebSel; // feel: sensaciones, solo en las tarjetas
typedef struct {
    int status;            // 200 o 404
    const char *type;
    char file[64];         // con que nombre se descarga; vacio, es una pagina
    char *mem;             // se suelta con free; NULL si sale de un archivo
    size_t len;
    char disk[192];        // archivo que se manda tal cual
} WebOut;
extern WebSel webSel;      // lo elegido: nada que no este aqui sale, aunque se escriba la direccion a mano
extern int webToday;
extern char webRom[64];    // «romfs:»
extern const char *webHistory; // el historial que venia dentro de la version personal: ya esta en Hevy. NULL en la limpia
void webGet(const char *path, WebOut *o);
void blockText(const BlockRec *k, char *b, size_t n);  // «9 min · 4 por minuto»
char *blockDone(const BlockRec *k, char *b, size_t n); // «8 de 9 minutos»
char *dayExtra(int day, char *b, size_t n);            // peso y sensaciones, si estan marcados
int webDays(void);                                     // dias del diario con algo
char *dateLong(int day, bool year, char b[48]); // «11 de diciembre de 2026»
char *datesLong(int from, int to, char b[96]);  // «del 21 al 27 de diciembre»
