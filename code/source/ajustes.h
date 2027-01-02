// Ajustes y recuperar datos: ajustes.c hace lo que se pide, p_ajustes.c lo dibuja y dice que se ha pedido.
#pragma once
#include "copias.h"
#include "textos.h"

#ifndef ACT
#define ACT
typedef struct { int what, i, v; } Act; // what: 0, nada
#endif

// ---------- Ajustes ----------
typedef enum { AJ_NADA, AJ_IDIOMA /*v: Lang*/, AJ_MUSICA /*v: 0 a 100*/, AJ_EFECTOS /*v: 0 a 100*/, AJ_PASO /*v: centesimas de kg*/, AJ_COPIAR, AJ_VER_COPIAS, AJ_BORRAR, AJ_TEMA, AJ_ATRAS } AjWhat;
typedef struct {
    Lang lang;
    int music, sfx;     // 0, 25, 50, 75 o 100
    int step;           // 100, 125, 200, 250 o 500
    bool sound;         // false: falta dspfirm.cdc y no suena nada (TX_FALTA_DSPFIRM_CDC_EN_LA_SD)
    char copy[24];      // fecha de la ultima copia, ya escrita; vacio si no hay ninguna
    bool stale;         // hay cambios que aun no estan en ella
} SettingsView;
void pSettingsTop(const SettingsView *s);
Act pSettingsBottom(const SettingsView *s); // se llama en cada cuadro; la fila elegida la lleva ella
void pSettingsEnter(void);                  // al entrar: vuelve a la primera fila

// ---------- Tema ----------
typedef enum { TE_NADA, TE_PONER /*i: cual*/, TE_ATRAS } TeWhat;
void pThemeEnter(int on);   // on: el que lleva puesto
void pThemeTop(int on);
Act pThemeBottom(int on);
int pThemeLooking(void);    // el que se esta mirando, para cargar su muestra

// ---------- Borrar datos ----------
typedef enum { BO_NADA, BO_ENTRENOS, BO_CERO, BO_ATRAS } BoWhat; // ya confirmado, manteniendo pulsado
typedef struct {
    const char *who;    // el perfil abierto
    int sets;           // series que tiene
    bool working;       // se dibuja una vez y la app se para; no responde a nada
} EraseView;
void pEraseEnter(void);
void pEraseTop(const EraseView *v);
Act pEraseBottom(const EraseView *v);

// ---------- Recuperar datos: al abrir la app sin datos, y desde Ajustes ----------
typedef enum { RC_NADA, RC_RECUPERAR /*i: cual*/, RC_DE_CERO, RC_ATRAS, RC_SEGUIR } RcWhat;
typedef enum {
    RC_ELEGIR,      // una o varias copias. Con first, la primera es la de datos.zip y se puede empezar de cero
    RC_PERDIDAS,    // una version vieja ha quitado columnas: TX_COPIA_COLUMNAS_PERDIDAS, con las mismas opciones
    RC_TRABAJANDO,  // se dibuja una vez y la app se para unos segundos; no responde a nada
    RC_HECHO, RC_FALLO, RC_MAS_NUEVA // solo «seguir»
} RcState;
typedef struct {
    RcState state;
    bool first;     // app vacia, recien instalada: no hay «Atras»; RC_DE_CERO pide confirmacion en la misma pantalla
    int n;
    const CopyInfo *copies;
    char (*date)[24]; // la fecha de cada una, ya escrita
} RestoreView;
void pRestoreTop(const RestoreView *r);
Act pRestoreBottom(const RestoreView *r);
void pRestoreEnter(int at);  // at: la que sale elegida
