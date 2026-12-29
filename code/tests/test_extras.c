// Lo apuntado durante el dia: sumar, deshacer, corregir, guardar y volver a abrir.
#include "../source/extras.h"
#include <assert.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char err[160];
static void again(void) { assert(loadProfiles("a", err, sizeof err) && !err[0]); extraForget(); }
static char *file(void) { static char b[8192]; FILE *f = fopen("/tmp/btex/extras.csv", "rb"); int n = f ? fread(b, 1, 8191, f) : 0; if (f) fclose(f); b[n] = 0; return b; }
static void put(const char *t, const char *m) { FILE *f = fopen("/tmp/btex/extras.csv", m); fputs(t, f); fclose(f); }
#define TOT(d, c) extraGet(d, c).total
int main(void) {
    const Extra *e[8]; char b[200]; int D = 20816; // 2026-12-29
    lang = ES; assert(!system("rm -rf /tmp/btex; mkdir -p /tmp/btex")); strcpy(baseDir, "/tmp/btex"); again();
    assert(!nExtras && !*file()); quickOrder(); assert(!strcmp(quick[0], "CO01") && !strcmp(quick[10], "MO06"));
    for (int i = 0; i < 3; i++) assert(extraAdd(D, "CO01"));
    extraAdd(D, "CO15"); extraAdd(D, "MO02"); extraAdd(D, "MO01"); extraAdd(D, "MO01");
    assert(TOT(D, "CO01") == 30 && extraGet(D, "CO01").taps == 3 && extrasPending() && !*file()); assert(extrasFlush() && !extrasPending());
    assert(extrasOn(D, e, 8) == 4 && !strcmp(e[0]->code, "MO01") && !strcmp(e[3]->code, "CO01"));
    extraLine(D, 2, b, sizeof b); assert(!strcmp(b, "Caminar 10 min, Cuello 3 por lado y 2 más"));
    lang = EN; extraLine(D, 2, b, sizeof b); assert(!strcmp(b, "Walking 10 min, Neck turns 3 +2 more")); lang = ES;
    again(); lang = ES; assert(TOT(D, "CO01") == 30 && extrasOn(D, e, 8) == 4 && !strcmp(e[0]->code, "MO01") && !extraCanUndo(D));
    // deshacer: el ultimo toque, y solo los de esta visita y de ese dia
    extraAdd(D, "CO01"); extraAdd(D, "CA01"); assert(TOT(D, "CA01") == 10 && !extraCanUndo(D - 1) && extraUndo(D) && !TOT(D, "CA01") && extraUndo(D) && TOT(D, "CO01") == 30 && extraGet(D, "CO01").taps == 3 && !extraUndo(D));
    // corregir: los toques no cambian; con 0, quitado
    extraFix(D, "CO01", 1); extraFix(D, "CO15", 1); extraFix(D, "CO15", 1); assert(TOT(D, "CO01") == 31 && extraGet(D, "CO01").taps == 3 && TOT(D, "CO15") == 40);
    for (int i = 0; i < 3; i++) extraFix(D, "MO02", -1); assert(!TOT(D, "MO02") && !extraGet(D, "MO02").taps && extrasOn(D, e, 8) == 3);
    extraAdd(D, "CO07"); extraFix(D, "CO07", -1); assert(!extraCanUndo(D)); extraFix(D, "CO07", 0); assert(extrasOn(D, e, 8) == 3);
    extraAdd(D - 5, "CO01"); assert(extrasFrom(D) == 1 && extrasOn(D - 5, e, 8) == 1 && extrasOn(D - 4, e, 8) == 0);
    assert(extrasFlush()); again(); assert(TOT(D, "CO01") == 31 && TOT(D, "CO15") == 40 && !TOT(D, "MO02") && TOT(D - 5, "CO01") == 10);
    assert(tidyData()); assert(!strcmp(file(), "fecha;codigo;total;toques\n2026-12-24;CO01;10;1\n2026-12-29;MO01;10;2\n2026-12-29;CO15;40;1\n2026-12-29;CO01;31;3\n"));
    // lo que no se entiende no se borra, y una linea a medias no quita la buena
    put("2026-12-29;CO01;4", "a"); again(); assert(TOT(D, "CO01") == 31);
    put("fecha;codigo;total;toques\n2026-12-29;CO01;20;2\nmi nota\n", "w"); assert(loadProfiles("a", err, sizeof err) && err[0] && TOT(D, "CO01") == 20 && !access("/tmp/btex/extras-original.csv", 0));
    // la botonera: lo mas usado delante, y uno del catalogo quita al que menos se usa de los que se pueden buscar
    assert(!system("rm -rf /tmp/btex")); again(); extraAdd(D, "MO04"); extraAdd(D, "MO04"); extraAdd(D, "CO12"); for (int i = 0; i < 3; i++) extraAdd(D, "CA01"); quickOrder();
    assert(!strcmp(quick[0], "CA01") && !strcmp(quick[1], "MO04") && !strcmp(quick[2], "CO12") && !strcmp(quick[3], "CO01")); int mo = 0; for (int i = 0; i < NQUICK; i++) { mo += quick[i][0] == 'M'; assert(strcmp(quick[i], "CO10")); } assert(mo == 6);
    assert(quickAdd("CA08") >= 0 && quickAdd("CA01") == 0);
    // cada uno con nombre, frase y unidad en los dos idiomas; con el catalogo entero
    for (int l = 0; l < 2; l++) { lang = l; quickOrder(); for (int i = 0; i < NQUICK; i++) assert(*extraName(quick[i]) && *extraHow(quick[i])); for (int i = 0; i < nCat; i++) assert(extraTouch(catalog[i].code) >= 3 && strcmp(extraName(catalog[i].code), catalog[i].code)); }
    // en la copia y en los borrados va con el diario
    puts("extras: todo correcto");
}
