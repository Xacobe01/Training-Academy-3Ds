#include "core.h"
#include "copias.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

const int DISC[NDISC] = {2500, 2000, 1500, 1000, 500, 250, 125};
Routine routines[MAX_ROUTINES];
int nRoutines;
enum { MAX_PLANS = 8 };
typedef struct { int day; Routine r; } DayPlan;
static DayPlan dayPlan[MAX_PLANS]; // los dias en que se cambio el entreno sobre la marcha
static int nPlans;
static bool savePlans(void);
static int exIn(const Routine *r, const char *key);
SetRec *sets;
int nSets;
static int capSets;
static Diary *diary;
static int nDiary, capDiary;
static bool setsDirty;
// Corregir algo añade una linea al final del archivo, y al leer vale la ultima. Reescribirlo entero con
// dos años de datos se notaria en cada serie: se deja para cuando se sale de la app (tidyFiles).
static bool setsLoose, diaryLoose, timesLoose;
static int badLines, badFiles; // lineas de los .csv que no se entienden, para avisar
static char badName[16], badCopy[40];      // donde han quedado; vacio si no se ha podido copiar
static bool hadZeros, wasUtf16; // como era el ultimo archivo leido
static bool adopted;               // hay entrenos renombrados: lo del archivo no se llama igual que en memoria
static bool looseIn[100];          // perfiles, por numero, que se dejaron asi
// Cada ejercicio, con un numero: buscar uno entre miles de series no compara textos ni recorre los registros.
typedef struct { char key[NAME_LEN], name[NAME_LEN]; const Exercise *ex; int best, ver; } Known; // key: el codigo, o el nombre si no tiene
static Known *known;
static int nKnown, capKnown, dataVer = 1;
static int firstTouched;          // el primer dia que ha cambiado desde la ultima vez que se pregunto
void dataTouched(int day) { if (day < firstTouched) firstTouched = day; }
int dataChanged(void) { int d = firstTouched; firstTouched = INT_MAX; return d; }
static short *exId;                // el de cada serie, en el mismo orden que sets
#define CFG0 (Settings){.step = 250, .bar = 0, .music = 75, .sfx = 75, .rest = 90, .lang = -1}
Settings cfg = {250, 0, 75, 75, 90, -1, 0, 0};
Lang systemLang = ES;
int dataFormat;
bool dataLost;
static bool planMine;              // las rutinas de memoria son las de rutina.txt, y no las de fabrica por no entenderlo
// Lo que rutina.txt cuenta de cambios hechos en la app. «# cambiada [A] [B]»: el historial de A es de B, por si se corto antes de
// guardarlo. «# borrada [A]»: su historial se queda con su nombre y no pasa a otra parecida.
typedef struct { int nWas, nGone; char was[8][2][NAME_LEN], gone[24][NAME_LEN]; } Renames;
static Renames moves;
static bool planOld;               // los kilos de mancuernas de rutina.txt son de una mano: en memoria ya estan doblados
char baseDir[96] = "sdmc:/3ds/bigtrain";
char dataDir[128] = "sdmc:/3ds/bigtrain";
Person profiles[MAX_PROFILES];
int nProfiles, active;
static bool diaryDirty;
static int lateDay = -1;    // dia del diario que aun no esta en la SD; -1 = ninguno
static bool lateOld;        // ese dia ya tenia una linea en el archivo
static Session *times;
static int nTimes, capTimes;
static bool timesDirty;
static BlockRec *blocks;    // por orden de fecha; con el mismo dia, el ultimo apuntado detras
static int nBlocks, capBlocks;
static bool blocksDirty, blocksLoose;
Extra *extras;              // por orden de fecha; con el mismo dia, el ultimo tocado detras
int nExtras;
static int capExtras;
static bool extrasDirty, extrasLoose, extrasLate; // late: hay alguno que aun no ha ido a la SD

#define OLD_NOTE "# En mancuernas, los kilos son los de una mano. RIR: un - si no lo usas."
#define OLD_HEAD "# [NOMBRE DEL ENTRENO]   (hasta 6 entrenos, con hasta 12 ejercicios cada uno)"
#define HEAD_NOTE "# [NOMBRE DEL ENTRENO]   (hasta 12 entrenos, con hasta 12 ejercicios cada uno)"
#define NEW_NOTE "# En mancuernas, los kilos son la suma de las dos. RIR: un - si no lo usas."
// Las rutinas de ejemplo con las que se empieza. Sin revisar por un entrenador, y sin kilos: los pone cada uno.
static const char DEFAULT_HEAD[] =
"# Rutina de la app. Se puede editar en el ordenador con cualquier editor de texto.\n"
HEAD_NOTE "\n"
"# Ejercicio | tipo | series | reps | RIR | nota | kilos x reps de cada serie\n"
"# Tipos: barra, maquina, mancuernas, mancuerna (una sola), kettlebell, disco, prime, corporal, asistido (la goma quita peso)\n"
NEW_NOTE "\n"
"# Los kilos por serie son opcionales: solo cuentan hasta que haya una marca tuya.\n"
"# Detrás puede ir, separado por |: tiempo (las reps son segundos), por lado, y la barra con su peso (barra z 10).\n"
"# mancuernas=total\n"
"\n";
static const char DEFAULT_DAYS[] =
"[%s]\n"
"Press banca con mancuernas | mancuernas | 3 | 8-12 | - |  |  | MA01\n"
"Press declinado en máquina | maquina | 3 | 8-12 | - |  |\n"
"Elevaciones laterales | mancuernas | 3 | 12-15 | - |  |  | MA10\n"
"Extensión de tríceps en polea | maquina | 3 | 10-12 | - |  |\n"
"\n"
"[%s]\n"
"Jalón al pecho | maquina | 3 | 8-12 | - |  |\n"
"Remo sentado en polea | maquina | 3 | 8-12 | - |  |\n"
"Curl martillo | mancuernas | 3 | 10-12 | - |  |  | MA20\n"
"Plancha | corporal | 3 | 20-40 | - |  |  | tiempo | CO15\n"
"\n"
"[%s]\n"
"Prensa de piernas | maquina | 3 | 10-12 | - |  |\n"
"Curl femoral sentado | maquina | 3 | 10-12 | - |  |\n"
"Extensión de cuádriceps | maquina | 3 | 10-12 | - |  |\n"
"Gemelo de pie | corporal | 3 | 15-20 | - |  |\n";
const char *factoryPlan, *factoryGear; // las que trae dentro la version personal, si las trae: mandan sobre las de ejemplo
static char planText[4096];
static const char *defaultRoutine(void) {
    if (!factoryPlan) { snprintf(planText + snprintf(planText, sizeof planText, "%s", DEFAULT_HEAD), sizeof planText - sizeof DEFAULT_HEAD, DEFAULT_DAYS, T(TX_EJ_EMPUJE), T(TX_EJ_TIRON), T(TX_EJ_PIERNA)); return planText; }
    return !strncmp(factoryPlan, "# por bloques", 13) ? strchr(factoryPlan, '\n') + 1 : factoryPlan;
}

// ---------- Fechas (algoritmo de Howard Hinnant) ----------
int dayFromCivil(int y, int m, int d) {
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
void civilFromDay(int z, int *y, int *m, int *d) {
    z += 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = z - era * 146097;
    int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp + (mp < 10 ? 3 : -9);
    *y = yoe + era * 400 + (*m <= 2);
}
int weekday(int day) { return ((day + 3) % 7 + 7) % 7; }
int weekStart(int day) { return day - weekday(day); }

// ---------- Texto ----------
static char *trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    size_t n = strlen(s);
    while (n && strchr(" \t\r\n", s[n - 1])) s[--n] = 0;
    return s;
}
// Copia sin partir una letra UTF-8 y sin los caracteres que rompen el CSV. Devuelve si ha quedado igual.
static bool copyText(char *dst, size_t size, const char *src) {
    size_t n = strlen(src);
    if (n >= size) {
        n = size - 1;
        while (n && ((unsigned char)src[n] & 0xC0) == 0x80) n--;
    }
    memcpy(dst, src, n);
    dst[n] = 0;
    for (char *p = dst; *p; p++)
        if (*p == ';' || *p == '\n' || *p == '\r' || *p == '"') *p = ' ';
    return !strcmp(dst, src);
}
static char *decimal(int c, char dot, char *b) {
    int f = c % 100;
    if (!f) sprintf(b, "%d", c / 100);
    else if (f % 10 == 0) sprintf(b, "%d%c%d", c / 100, dot, f / 10);
    else sprintf(b, "%d%c%02d", c / 100, dot, f);
    return b;
}
char *fmtW(int c, char *b) { return decimal(c, lang == EN ? '.' : ',', b); }
static char *fileW(int c, char *b) { return decimal(c, ',', b); } // en los archivos, siempre igual
bool parseDec(const char *s, int *out) {
    int whole = 0, frac = 0, digits = 0, dec = 0;
    while (*s == ' ') s++;
    for (; *s >= '0' && *s <= '9'; s++, digits++) {
        if (digits > 6) return false;
        whole = whole * 10 + *s - '0';
    }
    if (*s == ',' || *s == '.')
        for (s++; *s >= '0' && *s <= '9'; s++, digits++)
            if (dec < 2) { frac = frac * 10 + *s - '0'; dec++; }
    while (*s == ' ') s++;
    if (*s || !digits) return false;
    if (dec == 1) frac *= 10;
    *out = whole * 100 + frac;
    return true;
}
char *pinText(const Pins *p, int pin, char *b, size_t n) {
    char w[16];
    size_t len = 0;
    b[0] = 0;
    for (int i = 0; i < NDISC; i++)
        for (int k = 0; k < p->n[pin][i] && len < n; k++)
            len += snprintf(b + len, n - len, "%s%s", len ? "+" : "", fileW(DISC[i], w));
    return b;
}
static bool parsePins(char *s, Pins *p, int pin) { // false si algo no es un disco de los que hay
    char *save = NULL;
    bool ok = true;
    for (char *t = strtok_r(s, "+", &save); t; t = strtok_r(NULL, "+", &save)) {
        int c, i = 0;
        if (!parseDec(trim(t), &c)) { ok = false; continue; }
        while (i < NDISC && DISC[i] != c) i++;
        if (i < NDISC && p->n[pin][i] < 9) p->n[pin][i]++; else ok = false;
    }
    return ok;
}
static int splitSemi(char *line, char **f, int max) {
    int n = 0;
    while (n < max) {
        f[n++] = line;
        char *q = strchr(line, ';');
        if (!q) break;
        *q = 0;
        line = q + 1;
    }
    for (int i = 0; i < n; i++) f[i] = trim(f[i]);
    return n;
}
static bool parseWhole(const char *s, int *v) { // vacio vale 0; las hojas de calculo pueden escribir 8 como 8,0
    char *end;
    long x = strtol(s, &end, 10);
    if (*s && end == s) return false;
    if (*end == ',' || *end == '.') { // pero 9.500 son miles, no un 9: que cuente como no entendido
        size_t zeros = strspn(end + 1, "0");
        if (zeros > 2) return false;
        end += 1 + zeros;
    }
    *v = x;
    return !*end && x > -10000000 && x < 10000000;
}
static bool monthFirst;        // el archivo que se lee trae las fechas como 12/25/2026
static bool parseDate(const char *s, int *day) {
    static char was[11];
    static int wasDay;
    static bool wasFirst;
    if (*was && wasFirst == monthFirst && !strcmp(s, was)) { *day = wasDay; return true; } // las series de un dia van seguidas
    int y, m, d;
    if (sscanf(s, "%4d-%2d-%2d", &y, &m, &d) != 3 && sscanf(s, "%2d/%2d/%4d", &d, &m, &y) != 3) return false;
    if (strchr(s, '/')) {
        if (y >= 0 && y < 100) y += 2000; // 25/12/26
        if (monthFirst) { int t = d; d = m; m = t; }
    }
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1 || d > 31) return false;
    *day = dayFromCivil(y, m, d);
    if (strlen(s) < sizeof was) { strcpy(was, s); wasDay = *day; wasFirst = monthFirst; }
    return true;
}
static void dateText(int day, char *b, size_t n) {
    static char was[16];
    static int wasDay;
    if (!*was || day != wasDay) {
        int y, m, d;
        civilFromDay(day, &y, &m, &d);
        snprintf(was, sizeof was, "%04d-%02d-%02d", y, m, d);
        wasDay = day;
    }
    snprintf(b, n, "%s", was);
}

// ---------- Archivos ----------
static void path(char *b, size_t n, const char *name, const char *ext) { snprintf(b, n, "%s/%s%s", dataDir, name, ext); }

// Escribe aparte y cambia al final: si se apaga la consola, siempre queda una copia buena.
static FILE *beginSave(const char *name) {
    static char block[32 * 1024] __attribute__((aligned(4))); // de 1 KB en 1 KB, la SD de la consola tarda mucho mas
    char t[192];
    path(t, sizeof t, name, ".tmp");
    FILE *f = fopen(t, "wb");
    if (f) setvbuf(f, block, _IOFBF, sizeof block);
    return f;
}
// Cerrar no basta: sin fsync lo ultimo puede no estar aun en la tarjeta.
static bool closeSaved(FILE *f) {
    bool ok = !fflush(f) && !ferror(f) && !fsync(fileno(f));
    return !fclose(f) && ok;
}
static bool endSave(FILE *f, const char *name) {
    char t[192], cur[192], bak[192];
    path(t, sizeof t, name, ".tmp");
    path(cur, sizeof cur, name, "");
    path(bak, sizeof bak, name, ".bak");
    if (!closeSaved(f)) return false;
    if (access(cur, F_OK) == 0) {
        remove(bak);
        if (rename(cur, bak)) return false;
    }
    if (rename(t, cur)) return false;
    copyTouch();
    return true;
}
static FILE *beginAppend(const char *name) {
    char p[192];
    path(p, sizeof p, name, "");
    FILE *f = fopen(p, "r+b"); // no lo crea: si no existe se guarda entero, con su cabecera
    if (f && fseek(f, 0, SEEK_END)) { fclose(f); return NULL; }
    return f;
}
static bool endAppend(FILE *f) { copyTouch(); return closeSaved(f); }
static void recoverFile(const char *name) {
    char t[192], cur[192], bak[192];
    path(t, sizeof t, name, ".tmp");
    path(cur, sizeof cur, name, "");
    path(bak, sizeof bak, name, ".bak");
    if (access(cur, F_OK) == 0 || access(bak, F_OK) != 0) return;
    if (access(t, F_OK) == 0) rename(t, cur);
    else rename(bak, cur);
}
// Un apagon puede dejar ceros en la SD. Para C el texto acabaria ahi y lo apuntado despues no se leeria, y al
// ordenar el archivo se borraria. Se quitan con la linea que dejaron a medias; lo de detras se conserva.
static void dropZeros(char *b, size_t n) {
    for (size_t i = strlen(b); i < n; i++) {
        if (b[i]) continue;
        for (size_t k = i; k && b[k - 1] != '\n'; k--) b[k - 1] = '\n';
        b[i] = '\n';
    }
}
// El «texto Unicode» de Excel es UTF-16. Devuelve otro texto en UTF-8, o NULL si no lo es.
static char *fromUtf16(const char *b, size_t n) {
    const unsigned char *p = (const unsigned char *)b;
    if (n < 2 || !((p[0] == 0xFF && p[1] == 0xFE) || (p[0] == 0xFE && p[1] == 0xFF))) return NULL;
    int hi = p[0] == 0xFF; // cual de los dos es el byte alto
    char *out = malloc(n / 2 * 3 + 1), *q = out;
    if (!out) return NULL;
    for (size_t i = 2; i + 1 < n; i += 2) {
        int c = p[i + hi] << 8 | p[i + !hi];
        if (c >= 0xD800 && c < 0xE000) c = '?'; // emojis y rarezas: el original queda en la copia
        if (c < 0x80) *q++ = c ? c : ' ';
        else if (c < 0x800) { *q++ = 0xC0 | c >> 6; *q++ = 0x80 | (c & 63); }
        else { *q++ = 0xE0 | c >> 12; *q++ = 0x80 | (c >> 6 & 63); *q++ = 0x80 | (c & 63); }
    }
    *q = 0;
    return out;
}
static char *readFile(const char *name) {
    char p[192];
    path(p, sizeof p, name, "");
    hadZeros = wasUtf16 = false;
    FILE *f = fopen(p, "rb");
    if (!f) { // en la consola cada consulta a la SD cuesta: solo se mira si hay copia cuando falta
        recoverFile(name);
        if (!(f = fopen(p, "rb"))) return NULL;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    char *b = n < 0 || n > 32 << 20 ? NULL : malloc(n + 1);
    if (b) {
        size_t got = fread(b, 1, n, f);
        b[got] = 0;
        if (ferror(f)) { free(b); b = NULL; }
        else {
            char *u = fromUtf16(b, got);
            wasUtf16 = u != NULL;
            if (u) { free(b); b = u; }
            else { hadZeros = strlen(b) != got; dropZeros(b, got); }
        }
    }
    fclose(f);
    return b;
}
char *dataText(const char *name) { return readFile(name); }
bool dataSave(const char *name, const char *text) {
    if (dataLost) return false;
    FILE *f = beginSave(name);
    if (!f) return false;
    fputs(text, f);
    return endSave(f, name);
}
// ---------- Leer los .csv ----------
// Se pueden haber abierto y guardado en un ordenador: separados por comas o tabuladores, entre comillas, o sin UTF-8.
// Lo que no se entiende no se borra nunca: antes de escribir encima se guarda una copia aparte (keepOriginal).
enum { SETS, DIARY, TIMES, BLOCKS, EXTRAS, NCSV };
static const char *const CSV[NCSV] = {"series", "diario", "tiempos", "bloques", "extras"};
static bool uncopied[NCSV]; // hay algo que no se entiende y aun no tiene copia: no se puede reescribir
typedef struct { char *text, *at, *told; int which, cols, full, bad; bool copy, foreign, torn, last, known; } Csv; // bad: lineas de las que avisar

static char *readRaw(const char *p, long *n) {
    FILE *f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    rewind(f);
    char *b = *n < 0 || *n > 32 << 20 ? NULL : malloc(*n + 1);
    if (b && fread(b, 1, *n, f) != (size_t)*n) { free(b); b = NULL; }
    fclose(f);
    return b;
}
// series-original.csv, o series-original-2.csv si ya habia otra distinta. Ninguna se pisa.
static bool keepOriginal(int which, char *out, size_t on) {
    char p[192], tmp[192];
    long n, m;
    snprintf(p, sizeof p, "%s/%s.csv", dataDir, CSV[which]);
    char *b = readRaw(p, &n);
    if (!b) return false;
    bool ok = false;
    for (int i = 1; i < 1000 && !ok; i++) {
        if (i == 1) snprintf(out, on, "%s-original.csv", CSV[which]); else snprintf(out, on, "%s-original-%d.csv", CSV[which], i);
        path(p, sizeof p, out, "");
        if (access(p, F_OK) == 0) { // la misma, de un arranque anterior: ya esta hecha
            char *q = readRaw(p, &m);
            ok = q && m == n && !memcmp(b, q, n);
            free(q);
            continue;
        }
        path(tmp, sizeof tmp, out, ".tmp");
        FILE *f = fopen(tmp, "wb");
        if (!f) break;
        bool wrote = fwrite(b, 1, n, f) == (size_t)n;
        ok = closeSaved(f) && wrote && !rename(tmp, p);
        if (!ok) { remove(tmp); break; }
    }
    free(b);
    if (ok) uncopied[which] = false;
    return ok;
}
static bool mayRewrite(int which) { char out[40]; return !uncopied[which] || keepOriginal(which, out, sizeof out); }
// Excel puede guardar en Windows-1252. Solo si no hay ni una letra UTF-8 buena: un byte estropeado no cambia lo demas.
static char *toUtf8(char *s) {
    static const unsigned short HI[32] = {0x20AC, '?', 0x201A, 0x192, 0x201E, 0x2026, 0x2020, 0x2021, 0x2C6, 0x2030, 0x160, 0x2039, 0x152, '?', 0x17D, '?',
                                          '?', 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x2DC, 0x2122, 0x161, 0x203A, 0x153, '?', 0x17E, 0x178};
    int odd = 0;
    for (unsigned char *p = (unsigned char *)s; *p; p++) {
        if (*p < 0x80) continue;
        int more = *p >= 0xF0 ? 3 : *p >= 0xE0 ? 2 : 1, k = 1;
        while (k <= more && (p[k] & 0xC0) == 0x80) k++;
        if (*p >= 0xC2 && *p < 0xF5 && k > more) return NULL;
        if (!p[k] && k > 1) continue; // letra cortada al final por un apagon
        odd++;
    }
    char *out = odd ? malloc(strlen(s) + 2 * odd + 8) : NULL, *q = out;
    if (!out) return NULL;
    for (unsigned char *p = (unsigned char *)s; *p; p++) {
        int c = *p < 0x80 || *p >= 0xA0 ? *p : HI[*p - 0x80];
        if (c < 0x80) *q++ = c;
        else if (c < 0x800) { *q++ = 0xC0 | c >> 6; *q++ = 0x80 | (c & 63); }
        else { *q++ = 0xE0 | c >> 12; *q++ = 0x80 | (c >> 6 & 63); *q++ = 0x80 | (c & 63); }
    }
    *q = 0;
    return out;
}
static bool csvOpen(Csv *c, int which, int cols) {
    char name[16];
    snprintf(name, sizeof name, "%s.csv", CSV[which]);
    *c = (Csv){.which = which, .cols = cols, .full = cols, .text = readFile(name)};
    if (!c->text) return false;
    c->copy = hadZeros;
    c->foreign = wasUtf16;
    char *u = toUtf8(c->text);
    if (u) { free(c->text); c->text = u; c->foreign = true; }
    size_t len = strlen(c->text);
    c->torn = len && c->text[len - 1] != '\n'; // ultima linea a medias
    c->at = c->text + (strncmp(c->text, "\xEF\xBB\xBF", 3) ? 0 : 3);
    bool dayOver = false, monthOver = false; // con un 25 en segundo lugar, y ninguno en el primero, son mes/dia
    for (char *l = c->at; *l; l += strcspn(l, "\n"), l += *l != 0) {
        char d[8]; // un trozo: sscanf mide antes todo lo que queda de archivo, y con miles de lineas tardaria muchos segundos
        int a, b;
        snprintf(d, sizeof d, "%.7s", l + (*l == '"'));
        if (*d < '0' || *d > '9' || !strchr(d, '/') || sscanf(d, "%2d/%2d/", &a, &b) != 2) continue;
        c->foreign = true;
        dayOver |= a > 12;
        monthOver |= b > 12;
    }
    monthFirst = monthOver && !dayOver;
    return true;
}
static void csvBad(Csv *c) { // la que dejo a medias un apagon se guarda, pero no hace falta avisar
    c->copy = true;
    if (c->told != c->at && !(c->last && c->torn)) c->bad++; // cada linea, una vez
    c->told = c->at;
}
// Separa una linea en su sitio. Las comillas solo cuentan al principio de una casilla. Devuelve cuantas hay, o -1.
static int splitCsv(char *s, char sep, char **f, int max, bool *extra) {
    int n = 0;
    for (bool more = true; more; n++) {
        char *from = s, *to = s;
        if (*s == '"') {
            for (s++; *s && (*s != '"' || s[1] == '"'); s++) { if (*s == '"') s++; *to++ = *s; }
            if (!*s++) return -1; // no se cierran
            s += strspn(s, " ");
            if (*s && *s != sep) return -1;
        } else {
            while (*s && *s != sep) s++;
            to = s;
        }
        more = *s;
        s += more;
        *to = 0;
        from = trim(from);
        if (n < max) f[n] = from; else if (*from) *extra = true;
    }
    return n;
}
// Las casillas de la siguiente linea con datos, 0 al terminar. El separador es el que hay detras de la fecha: asi
// tambien valen lineas de las dos clases en un archivo, y una coma en los kilos o en un nombre no confunde.
static int csvLine(Csv *c, char **f, int max) {
    while (*c->at) {
        char *l = c->at, *end = l + strcspn(l, "\n");
        c->at = end + (*end != 0);
        c->last = !*c->at;
        *end = 0;
        while (end > l && end[-1] == '\r') *--end = 0;
        if (!l[strspn(l, " \t;,\"")]) continue; // filas vacias
        if (!strncasecmp(l, "sep=", 4)) { c->foreign = true; continue; }
        char *q = l + strcspn(l, ";,\t");
        char sep = *q ? *q : ';';
        bool extra = false, head = !strncasecmp(l + (*l == '"'), "fecha", 5);
        if (sep != ';' || strchr(l, '"')) c->foreign = true;
        int n = splitCsv(l, sep, f, max, &extra);
        c->known |= head || n >= c->full;
        if (head) { if (sep == ',') c->cols = n; continue; }
        // Entre comas, una casilla de mas es un decimal o un nombre partido, y los numeros saldrian cambiados.
        if (n < 0 || (sep == ',' && n != c->cols && n != c->full)) { csvBad(c); continue; }
        if (extra) csvBad(c); // columnas añadidas: la linea vale, pero al reescribir se perderian
        return n < max ? n : max;
    }
    return 0;
}
static void csvClose(Csv *c, bool *dirty) {
    free(c->text);
    char out[40];
    if (c->copy && !c->known && !c->bad) c->bad = 1; // ni cabecera ni una linea entera: no es de los nuestros, se avisa
    *dirty = c->torn || c->foreign;
    uncopied[c->which] = c->copy || c->bad || c->foreign;
    // sin copia se sigue añadiendo al final, si el archivo lo admite, pero no se reescribe
    if (uncopied[c->which] && keepOriginal(c->which, out, sizeof out)) *dirty = true;
    if (!c->bad) return;
    badLines += c->bad;
    snprintf(badName, sizeof badName, "%s.csv", CSV[c->which]);
    if (badFiles++) strcpy(badCopy, uncopied[c->which] || !*badCopy ? "" : "*-original.csv");
    else strcpy(badCopy, uncopied[c->which] ? "" : out);
}
static bool exists(const char *name) {
    char p[192];
    path(p, sizeof p, name, "");
    return access(p, F_OK) == 0;
}

// ---------- Rutina ----------
static bool range(const char *s, int *a, int *b, int max) {
    int n = sscanf(s, "%d-%d", a, b);
    if (n == 1) *b = *a;
    return n >= 1 && *a >= 0 && *b >= *a && *b <= max;
}
// "14x10 16x10 47,5x8": kilos y repeticiones, o segundos, de cada serie.
static bool parsePlan(const char *s, Exercise *e) {
    while (*(s += strspn(s, " \t"))) {
        char w[12], *end;
        size_t n = strcspn(s, "xX");
        if (e->nPlan == e->sets || !s[n] || !n || n >= sizeof w) return false;
        memcpy(w, s, n);
        w[n] = 0;
        long reps = strtol(s + n + 1, &end, 10);
        if (!parseDec(w, &e->planW[e->nPlan]) || e->planW[e->nPlan] > MAX_KG || end == s + n + 1 || (*end && *end != ' ' && *end != '\t') || reps < 1 || reps > (e->timed ? MAX_SECS : 99)) return false;
        e->planR[e->nPlan++] = reps;
        s = end;
    }
    return true;
}
static const char *const TYPES[NEQ] = {"barra", "maquina", "mancuernas", "prime", "corporal", "asistido", "mancuerna", "kettlebell", "disco"};
static const char *const BARS[NBARS] = {"", "no contar", "olimpica", "corta", "z", "curl", "hexagonal", "guias"};
const int BAR_KG[NBARS] = {0, 0, 2000, 1500, 1000, 700, 2500, 1000};
static bool isCode(const char *s) { return strlen(s) == 4 && s[0] >= 'A' && s[0] <= 'Z' && s[1] >= 'A' && s[1] <= 'Z' && s[2] >= '0' && s[2] <= '9' && s[3] >= '0' && s[3] <= '9'; }
// Lo que va detras de los kilos, en cualquier orden: el codigo del catalogo, «tiempo», «por lado» o «barra z 10».
static bool parseExtra(char *s, Exercise *e) {
    if (!*s) return true;
    if (isCode(s)) { strcpy(e->code, s); return true; }
    if (!strcasecmp(s, "tiempo")) return e->timed = true;
    if (!strcasecmp(s, "por lado")) return e->sides = true;
    if (strncasecmp(s, "barra ", 6)) return false;
    s = trim(s + 6);
    for (int i = BAR_OFF; i < NBARS; i++) {
        size_t n = strlen(BARS[i]);
        if (strncasecmp(s, BARS[i], n) || (s[n] && s[n] != ' ')) continue;
        e->bar = i;
        e->barW = BAR_KG[i];
        return i == BAR_OFF || !s[n] || (parseDec(s + n, &e->barW) && e->barW <= 5000);
    }
    return false;
}
static bool parseExercise(char *s, Exercise *e) {
    char *f[12];
    int k = 0, eq = -1;
    for (int i = 0; i < 12; i++) f[i] = "";
    for (char *p = s; p && k < 12;) {
        f[k++] = p;
        if ((p = strchr(p, '|'))) *p++ = 0;
    }
    for (int i = 0; i < k; i++) f[i] = trim(f[i]);
    for (int i = 0; i < NEQ; i++) if (!strcasecmp(f[1], TYPES[i])) eq = i;
    if (!strcasecmp(f[1], "máquina")) eq = EQ_MACHINE;
    if (!strcasecmp(f[1], "goma")) eq = EQ_ASSIST;
    *e = (Exercise){.eq = eq, .sets = atoi(f[2])};
    for (int i = 7; i < k; i++) if (!parseExtra(f[i], e)) return false;
    if (!strcmp(f[4], "-")) f[4] = "0-4";
    if (k < 5 || eq < 0 || !*f[0] || e->sets < 1 || e->sets > MAX_SETS || !range(f[3], &e->repMin, &e->repMax, e->timed ? MAX_SECS : 99) || !range(f[4], &e->rirMin, &e->rirMax, 99) || !parsePlan(f[6], e)) return false;
    copyText(e->name, NAME_LEN, f[0]);
    copyText(e->note, NOTE_LEN, f[5]);
    for (char *p = e->note; (p = strstr(p, "\\n")); memmove(p, p + 1, strlen(p))) p[0] = p[1] = '\n'; // dos letras, un salto
    return true;
}
// ---------- Bloques de calistenia ----------
static const char *const FORMATS[NFM] = {"series", "emom", "circuito", "escalera"};
static bool blockLine(const char *s, Exercise *e) { // «# bloque emom 1», «# mismo bloque» o «# calistenia». e NULL: solo dice si es una
    if (*s != '#') return false;
    s += 1 + strspn(s + 1, " \t");
    if (!strcasecmp(s, "calistenia")) return true;
    if (!strcasecmp(s, "mismo bloque")) { if (e) e->link = true; return true; }
    if (strncasecmp(s, "bloque ", 7)) return false;
    s += 7 + strspn(s + 7, " \t");
    for (int i = FM_EMOM; i < NFM; i++) {
        size_t n = strlen(FORMATS[i]);
        if (strncasecmp(s, FORMATS[i], n) || s[n] != ' ') continue;
        int v = atoi(s + n);
        if (v < 1 || v > 60) return false;
        if (e) { e->fmt = i; e->every = v; }
        return true;
    }
    return false;
}
int blockFirst(const Routine *r, int i) { while (i > 0 && r->ex[i].link) i--; return i; }
int blockLen(const Routine *r, int first) { int n = 1; while (first + n < r->n && r->ex[first + n].link) n++; return n; }
void fixBlocks(Routine *r) {
    static const int MOST[NFM] = {0, 3, 60, 5};
    for (int i = 0, first = 0; i < r->n; i++) {
        Exercise *e = &r->ex[i], *p = &r->ex[first];
        if (e->link && (!i || (p->fmt != FM_EMOM && p->fmt != FM_CIRC) || i - first >= MAX_GROUP)) { e->link = false; e->fmt = FM_SETS; }
        if (e->link) { // todos dan las mismas vueltas
            e->fmt = p->fmt; e->every = p->every;
            if (e->sets != p->sets) { e->sets = p->sets; if (e->nPlan > e->sets) e->nPlan = e->sets; }
            continue;
        }
        first = i;
        if (e->fmt && (e->every < 1 || e->every > MOST[e->fmt])) e->fmt = FM_SETS;
        if (e->fmt == FM_LADDER && (e->timed || e->sets % e->every)) e->fmt = FM_SETS;
        if (e->fmt == FM_CIRC && e->sets != 1) { e->sets = 1; if (e->nPlan > 1) e->nPlan = 1; }
        if (!e->fmt) e->every = 0;
    }
    for (int i = 0; i < r->n; i++) r->cali |= r->ex[i].fmt != FM_SETS;
}
static void writeBlock(FILE *f, const Exercise *e) {
    if (e->link) fputs("# mismo bloque\n", f);
    else if (e->fmt) fprintf(f, "# bloque %s %d\n", FORMATS[e->fmt], e->every);
}
static void writeExercise(FILE *f, const Exercise *e) {
    char w[16];
    fprintf(f, "%s | %s | %d | %d", e->name, TYPES[e->eq], e->sets, e->repMin);
    if (e->repMax != e->repMin) fprintf(f, "-%d", e->repMax);
    if (e->rirMin == 0 && e->rirMax == 4) fputs(" | -", f);
    else if (e->rirMin == e->rirMax) fprintf(f, " | %d", e->rirMin);
    else fprintf(f, " | %d-%d", e->rirMin, e->rirMax);
    fputs(" | ", f);
    for (const char *p = e->note; *p; p++) if (*p == '\n') fputs("\\n", f); else fputc(*p == '|' ? '/' : *p, f);
    fputs(" |", f);
    for (int i = 0; i < e->nPlan; i++) fprintf(f, " %sx%d", fileW(e->planW[i] > MAX_KG ? MAX_KG : e->planW[i], w), e->planR[i]); // nunca uno que parsePlan no lea: se perderian todas las rutinas
    if (e->timed) fputs(" | tiempo", f);
    if (e->sides) fputs(" | por lado", f);
    if (e->bar == BAR_OFF) fprintf(f, " | barra %s", BARS[BAR_OFF]);
    else if (e->bar) fprintf(f, " | barra %s %s", BARS[e->bar], fileW(e->barW, w));
    if (e->code[0]) fprintf(f, " | %s", e->code);
    fputc('\n', f);
}
// La siguiente linea de un texto, sin espacios alrededor. Deja t en la que va detras.
static char *nextLine(const char **t, char *b, size_t n) {
    size_t len = strcspn(*t, "\n"), c = len < n - 1 ? len : n - 1;
    memcpy(b, *t, c);
    b[c] = 0;
    *t += len + ((*t)[len] == '\n');
    return trim(b);
}
static bool isTotal(const char *s) { // con # delante, la 0.8.1 la toma por una nota y sigue entendiendo el archivo
    s += strspn(s, "# ");
    return !strncasecmp(s, "mancuernas", 10) && !strcasecmp(s + strcspn(s, "="), "=total");
}
static int parseList(const char *text, Routine tmp[MAX_ROUTINES], bool *sum, char *err, size_t en) { // cuantas rutinas; 0, no se entiende
    memset(tmp, 0, MAX_ROUTINES * sizeof *tmp);
    int n = 0, lineNo = 0;
    bool total = false;
    char line[640];
    Exercise how = {0}; // lo que dicen las lineas de encima
    if (!strncmp(text, "\xEF\xBB\xBF", 3)) text += 3;
    for (const char *t = text; *t && !total;) total = isTotal(nextLine(&t, line, sizeof line));
    while (*text) {
        char *s = nextLine(&text, line, sizeof line);
        lineNo++;
        if (n && blockLine(s, &how)) tmp[n - 1].cali = true;
        if (!*s || *s == '#' || isTotal(s)) continue;
        if (*s == '[') {
            char *e = strchr(s, ']');
            if (!e || n == MAX_ROUTINES) { snprintf(err, en, T(TX_RUTINA_TXT_LINEA_ENTRENO_NO), lineNo); return 0; }
            *e = 0;
            copyText(tmp[n++].name, NAME_LEN, trim(s + 1));
            how = (Exercise){0};
            continue;
        }
        Exercise e;
        if (!n || tmp[n - 1].n == MAX_EX || !parseExercise(s, &e)) {
            snprintf(err, en, T(TX_RUTINA_TXT_LINEA_NO_SE), lineNo);
            return 0;
        }
        for (int i = 0; i < e.nPlan && e.eq == EQ_DUMBBELL && !total; i++) e.planW[i] *= 2;
        e.fmt = how.fmt; e.every = how.every; e.link = how.link;
        how = (Exercise){0};
        tmp[n - 1].ex[tmp[n - 1].n++] = e;
    }
    for (int i = 0; i < n; i++) fixBlocks(&tmp[i]);
    for (int i = 0; i < n; i++) if (!tmp[i].n) { snprintf(err, en, T(TX_RUTINA_TXT_NO_TIENE), tmp[i].name); return 0; }
    if (!n) { snprintf(err, en, T(TX_RUTINA_TXT_NO_TIENE_ENTRENOS)); return 0; }
    *sum = total;
    return n;
}
static void knowAgain(void) { for (int i = 0; i < nKnown; i++) known[i].ex = findExercise(known[i].key); }
bool parseRoutines(const char *text, char *err, size_t en) {
    static Routine tmp[MAX_ROUTINES];
    bool total;
    int n = parseList(text, tmp, &total, err, en);
    if (!n) return false;
    memcpy(routines, tmp, sizeof tmp);
    nRoutines = n;
    planOld = !total;
    knowAgain();
    return true;
}
// Vuelve a escribir rutina.txt con lo que hay en memoria. Solo cambian las lineas de key, o las de mancuernas al pasar a la
// suma de las dos: las notas y lo demas se quedan como estaban.
static bool saveRoutines(const char *key) {
    char *old = readFile("rutina.txt"), line[640];
    if (!old) return false;
    FILE *f = beginSave("rutina.txt");
    if (!f) { free(old); return false; }
    const char *t = old;
    if (!strncmp(t, "\xEF\xBB\xBF", 3)) { fwrite(t, 1, 3, f); t += 3; }
    bool sum = planOld;
    if (sum) fputs("# mancuernas=total\n", f);
    for (int r = -1, i = 0; *t;) {
        const char *from = t;
        char *s = nextLine(&t, line, sizeof line);
        if (*s == '[') { r++; i = 0; }
        else if (*s && *s != '#' && !isTotal(s) && r >= 0 && r < nRoutines && i < routines[r].n) {
            const Exercise *e = &routines[r].ex[i++];
            if ((sum && e->eq == EQ_DUMBBELL && e->nPlan) || (key && !strcmp(exKey(e), key))) { writeExercise(f, e); continue; }
        } else if (sum && !strcmp(s, OLD_NOTE)) { fputs(NEW_NOTE "\n", f); continue; }
        fwrite(from, 1, t - from, f);
        if (t[-1] != '\n') fputc('\n', f);
    }
    free(old);
    if (!endSave(f, "rutina.txt")) return false;
    planOld = false;
    return true;
}

// ---------- Cambiar las rutinas desde la app ----------
bool sameExercise(const Exercise *a, const Exercise *b) {
    return !strcmp(a->name, b->name) && !strcmp(a->note, b->note) && !strcmp(a->code, b->code) && a->eq == b->eq && a->sets == b->sets
        && a->repMin == b->repMin && a->repMax == b->repMax && a->rirMin == b->rirMin && a->rirMax == b->rirMax && a->timed == b->timed && a->sides == b->sides
        && a->fmt == b->fmt && a->every == b->every && a->link == b->link
        && a->bar == b->bar && a->barW == b->barW && a->nPlan == b->nPlan
        && !memcmp(a->planW, b->planW, a->nPlan * sizeof(int)) && !memcmp(a->planR, b->planR, a->nPlan * sizeof(int));
}
static void putText(FILE *f, const char *from, const char *to) {
    if (from == to) return;
    fwrite(from, 1, to - from, f);
    if (to[-1] != '\n') fputc('\n', f);
}
static void putNotes(FILE *f, const char *from, const char *to) { // sin las lineas de los bloques, que se escriben de nuevo
    char b[640];
    while (from < to) { const char *l = from; if (!blockLine(nextLine(&from, b, sizeof b), NULL)) putText(f, l, from); }
}
// Un entreno. was: como estaba; t: su trozo del archivo, sin la linea del nombre. Los ejercicios que no cambian se quedan
// letra por letra, cada uno con las notas que tenia encima; las de uno quitado pasan al final.
static void writeRoutine(FILE *f, const Routine *r, const Routine *was, const char *t, const char *end) {
    const char *from[MAX_EX + 1], *line[MAX_EX + 1]; // donde empiezan sus notas y donde su linea
    bool used[MAX_EX + 1] = {0};
    int n = 0;
    char b[640];
    for (from[0] = t; was && t < end;) {
        const char *l = t;
        char *s = nextLine(&t, b, sizeof b);
        if (*s && *s != '#' && !isTotal(s) && n < was->n) { line[n++] = l; from[n] = t; }
    }
    if (!was) from[0] = end;
    if (r->cali) fputs("# calistenia\n", f);
    for (int i = 0; i < r->n; i++) {
        int k = 0;
        while (k < n && (used[k] || strcmp(exKey(&was->ex[k]), exKey(&r->ex[i])))) k++;
        if (k == n) { writeBlock(f, &r->ex[i]); writeExercise(f, &r->ex[i]); continue; }
        used[k] = true;
        putNotes(f, from[k], line[k]);
        writeBlock(f, &r->ex[i]);
        if (sameExercise(&was->ex[k], &r->ex[i])) putText(f, line[k], from[k + 1]); else writeExercise(f, &r->ex[i]);
    }
    for (int k = 0; k < n; k++) if (!used[k]) putNotes(f, from[k], line[k]);
    if (from[n] == end) fputc('\n', f);
    else putNotes(f, from[n], end);
}
static bool rewriteSets(void), saveTimes(void), saveBlocks(void), saveDiary(void), renameDiary(const char *was, const char *now);
// Una letra que separa casillas no puede ir en un nombre: ni en rutina.txt ni en los .csv.
void cleanName(char *s) {
    for (char *p = s; *p; p++) *p = *p == ';' ? ',' : *p == '|' ? '/' : *p == '"' ? '\'' : *p == '[' ? '(' : *p == ']' ? ')' : (unsigned char)*p < ' ' ? ' ' : *p;
    char *t = trim(s);
    memmove(s, t, strlen(t) + 1);
}
static bool moveLine(const char *s, Renames *m) { // m NULL: solo dice si es una de estas
    bool was = !strncmp(s, "# cambiada [", 12);
    if (!was && strncmp(s, "# borrada [", 11)) return false;
    const char *a = strchr(s, '[') + 1, *z = strchr(a, ']'), *b = z && was ? strchr(z, '[') : NULL, *y = b ? strchr(++b, ']') : NULL;
    if (!z || z - a >= NAME_LEN || (was && (!y || y - b >= NAME_LEN))) return false;
    if (was && m && m->nWas < 8) { snprintf(m->was[m->nWas][0], NAME_LEN, "%.*s", (int)(z - a), a); snprintf(m->was[m->nWas++][1], NAME_LEN, "%.*s", (int)(y - b), b); }
    if (!was && m && m->nGone < 24) snprintf(m->gone[m->nGone++], NAME_LEN, "%.*s", (int)(z - a), a);
    return true;
}
static bool isGone(const Renames *m, const char *name) { for (int i = 0; i < m->nGone; i++) if (!strcmp(m->gone[i], name)) return true; return false; }
static void nextRenames(Renames *m, const Routine *list, int n, const int *from) {
    *m = moves;
    if (!setsDirty && !timesDirty && !diaryDirty && !blocksDirty) m->nWas = 0; // los cambios de antes ya estan en la SD
    for (int k = 0; k < nRoutines; k++) {
        const char *name = routines[k].name;
        int i = 0;
        while (i < n && from[i] != k) i++;
        if (i < n && strcmp(list[i].name, name)) {
            if (m->nWas == 8) memmove(m->was, m->was + 1, --m->nWas * sizeof *m->was);
            strcpy(m->was[m->nWas][0], name);
            strcpy(m->was[m->nWas++][1], list[i].name);
        }
        if (i < n || isGone(m, name)) continue;
        bool any = false;
        for (int s = 0; s < nSets && !any; s++) any = !strcmp(sets[s].routine, name);
        if (!any) continue;
        if (m->nGone == 24) memmove(m->gone, m->gone + 1, --m->nGone * sizeof *m->gone);
        strcpy(m->gone[m->nGone++], name);
    }
    for (int g = 0; g < m->nGone;) { // vuelve a haber una con ese nombre
        int i = 0;
        while (i < n && strcmp(list[i].name, m->gone[g])) i++;
        if (i == n) g++; else memmove(m->gone + g, m->gone + g + 1, (--m->nGone - g) * sizeof *m->gone);
    }
}
int putRoutines(const Routine *list, int n, const int *from) {
    if (!planMine) return PUT_NOT_MINE;
    if (n < 1 || n > MAX_ROUTINES) return PUT_FAIL;
    for (int i = 0; i < n; i++) if (!list[i].n || !*list[i].name) return PUT_FAIL;
    if (planOld && !saveRoutines(NULL)) return PUT_FAIL;
    char *old = readFile("rutina.txt"), b[640];
    if (!old) return PUT_FAIL;
    const char *head[MAX_ROUTINES + 1], *name[MAX_ROUTINES], *body[MAX_ROUTINES], *t = old, *lead = NULL; // las notas pegadas encima, la linea del nombre y lo que lleva detras
    int m = 0;
    if (!strncmp(t, "\xEF\xBB\xBF", 3)) t += 3;
    const char *start = t;
    while (*t) {
        const char *l = t;
        char c = *nextLine(&t, b, sizeof b);
        if (c != '[') { lead = c != '#' ? NULL : lead ? lead : l; continue; }
        if (m == nRoutines) { free(old); return PUT_FAIL; } // lo ha cambiado alguien mientras tanto
        head[m] = lead && m ? lead : l;
        name[m] = l;
        lead = NULL;
        body[m++] = t;
    }
    head[m] = t;
    FILE *f = m == nRoutines ? beginSave("rutina.txt") : NULL;
    if (!f) { free(old); return PUT_FAIL; }
    if (start != old) fwrite(old, 1, 3, f);
    bool total = false;
    for (const char *p = start; p < head[0];) {
        const char *l = p;
        char *s = nextLine(&p, b, sizeof b);
        total |= isTotal(s);
        if (!strcmp(s, OLD_HEAD)) fputs(HEAD_NOTE "\n", f); else if (!moveLine(s, NULL)) putText(f, l, p);
    }
    if (!total) fputs("# mancuernas=total\n", f); // podia estar dentro de un entreno que se quita
    static Renames now;
    nextRenames(&now, list, n, from);
    for (int i = 0; i < now.nWas; i++) fprintf(f, "# cambiada [%s] [%s]\n", now.was[i][0], now.was[i][1]);
    for (int i = 0; i < now.nGone; i++) fprintf(f, "# borrada [%s]\n", now.gone[i]);
    for (int i = 0; i < n; i++) {
        int k = from[i];
        if (k < 0) {
            fprintf(f, "[%s]\n", list[i].name);
            writeRoutine(f, &list[i], NULL, NULL, NULL);
            continue;
        }
        putText(f, head[k], name[k]);
        if (strcmp(list[i].name, routines[k].name)) fprintf(f, "[%s]\n", list[i].name); else putText(f, name[k], body[k]);
        writeRoutine(f, &list[i], &routines[k], body[k], head[k + 1]);
    }
    free(old);
    if (!endSave(f, "rutina.txt")) return PUT_FAIL;
    moves = now;
    // El historial de un entreno sigue al nombre nuevo. Si se corta aqui, al abrir lo acaba finishRenames.
    bool any[4] = {false};
    for (int i = 0; i < n; i++) {
        if (from[i] < 0 || !strcmp(list[i].name, routines[from[i]].name)) continue;
        const char *was = routines[from[i]].name;
        for (int k = 0; k < nSets; k++) if (!strcmp(sets[k].routine, was)) { strcpy(sets[k].routine, list[i].name); any[0] = true; }
        for (int k = 0; k < nTimes; k++) if (!strcmp(times[k].routine, was)) { strcpy(times[k].routine, list[i].name); any[1] = true; }
        any[2] |= renameDiary(was, list[i].name);
        for (int k = 0; k < nBlocks; k++) if (!strcmp(blocks[k].routine, was)) { strcpy(blocks[k].routine, list[i].name); any[3] = true; }
    }
    static char names[MAX_PLANS][NAME_LEN]; // de una vez, por si dos se cambian el nombre
    bool plans = false;
    for (int k = 0; k < nPlans; k++) {
        strcpy(names[k], dayPlan[k].r.name);
        for (int i = 0; i < n; i++) if (from[i] >= 0 && !strcmp(routines[from[i]].name, names[k])) { plans |= strcmp(names[k], list[i].name) != 0; strcpy(dayPlan[k].r.name, list[i].name); break; }
    }
    static Routine tmp[MAX_ROUTINES];
    memset(tmp, 0, sizeof tmp);
    memcpy(tmp, list, n * sizeof *tmp);
    memcpy(routines, tmp, sizeof tmp);
    nRoutines = n;
    knowAgain();
    dataVer++;
    bool ok = !any[0] || rewriteSets();
    ok &= !any[1] || saveTimes();
    ok &= !any[2] || saveDiary();
    ok &= !any[3] || saveBlocks();
    ok &= !plans || savePlans();
    if (!cfg.given) { cfg.given = 1; ok &= saveSettings(); } // desde ahora la lista es cosa suya
    return ok ? PUT_OK : PUT_LATE;
}
bool plansMine(void) { return planMine; }
// ---------- El plan de un dia ----------
// Lo que se cambia durante un entreno vale solo para ese dia. hoy.txt guarda los ultimos MAX_PLANS dias cambiados, para que tambien
// despues se sepa cuantas series tocaban; lo demas sigue saliendo de la rutina. Las versiones de antes no miran este archivo.
Routine *planOf(int day, int r) {
    for (int i = 0; i < nPlans; i++) if (dayPlan[i].day == day && !strcmp(dayPlan[i].r.name, routines[r].name)) return &dayPlan[i].r;
    return &routines[r];
}
static bool savePlans(void) {
    FILE *f = beginSave("hoy.txt");
    if (!f) return false;
    fputs("# Training Academy 3DS: entrenos cambiados para un solo dia\n", f);
    for (int i = 0; i < nPlans; i++) {
        const Routine *r = &dayPlan[i].r;
        char d[16];
        dateText(dayPlan[i].day, d, sizeof d);
        fprintf(f, "# dia %s\n# mancuernas=total\n[%s]\n", d, r->name);
        if (r->cali) fputs("# calistenia\n", f);
        for (int k = 0; k < r->n; k++) { writeBlock(f, &r->ex[k]); writeExercise(f, &r->ex[k]); }
    }
    return endSave(f, "hoy.txt");
}
static void loadPlans(void) {
    static Routine tmp[MAX_ROUTINES];
    char *t = readFile("hoy.txt"), err[160];
    nPlans = 0;
    for (char *p = t ? strstr(t, "# dia ") : NULL; p && nPlans < MAX_PLANS;) { // uno estropeado se salta: ese dia vale la rutina
        char *next = strstr(p + 1, "\n# dia "), *body = strchr(p, '\n'), d[16];
        bool total;
        int day;
        if (next) *next++ = 0;
        snprintf(d, sizeof d, "%.*s", (int)strcspn(p + 6, "\r\n"), p + 6);
        if (body && parseDate(d, &day) && parseList(body, tmp, &total, err, sizeof err) == 1) {
            DayPlan *q = &dayPlan[nPlans++];
            *q = (DayPlan){day, tmp[0]};
            for (int m = 0; m < moves.nWas && routineIndex(q->r.name) < 0; m++) if (!strcmp(moves.was[m][0], q->r.name)) strcpy(q->r.name, moves.was[m][1]); // se corto al cambiarle el nombre
        }
        p = next;
    }
    free(t);
}
int lastDone(int day, const char *routine, const char *key) { // hasta que serie ha llegado
    int k = MAX_SETS;
    while (k && !findSet(day, routine, key, k)) k--;
    return k;
}
static int exIn(const Routine *r, const char *key) { for (int i = 0; i < r->n; i++) if (!strcmp(exKey(&r->ex[i]), key)) return i; return -1; }
static bool sameRoutine(const Routine *a, const Routine *b) {
    bool same = a->n == b->n && a->cali == b->cali;
    for (int i = 0; i < a->n && same; i++) same = sameExercise(&a->ex[i], &b->ex[i]);
    return same;
}
static void takeOut(Routine *r, int i) {
    if (i + 1 < r->n && !r->ex[i].link) r->ex[i + 1].link = false; // el siguiente abre el bloque
    memmove(&r->ex[i], &r->ex[i + 1], (--r->n - i) * sizeof *r->ex);
}
static bool putIn(Routine *r, int at, const Exercise *e, int n) {
    if (r->n + n > MAX_EX) return false;
    if (at > r->n) at = r->n;
    while (at < r->n && r->ex[at].link) at++; // no parte ningun bloque
    memmove(&r->ex[at + n], &r->ex[at], (r->n - at) * sizeof *e);
    memcpy(&r->ex[at], e, n * sizeof *e);
    r->n += n;
    return true;
}
bool planFit(int day, int r, Routine *q) { // lo ya hecho no se quita
    const Routine *was = planOf(day, r);
    fixBlocks(q); // antes de mirar lo hecho: puede unir uno suelto al bloque de delante
    for (int i = 0; i < q->n; i++) {
        Exercise *e = &q->ex[i];
        if (!*e->name || exIn(q, exKey(e)) != i) return false; // dos iguales compartirian las series
        if (e->sets > MAX_SETS) e->sets = MAX_SETS;
        if (e->sets < 1) e->sets = 1;
        if (e->nPlan > e->sets) e->nPlan = e->sets;
    }
    for (int i = 0, len; i < was->n; i += len) {
        const Exercise *e = &was->ex[i];
        len = blockLen(was, i);
        if (e->fmt) { // un bloque empezado se queda como estaba
            bool begun = findBlock(day, was->name, exKey(e)) != NULL, same;
            for (int k = i; k < i + len; k++) begun |= lastDone(day, was->name, exKey(&was->ex[k])) > 0;
            if (!begun) continue;
            int at = exIn(q, exKey(e));
            same = at >= 0 && at + len <= q->n && blockLen(q, at) == len;
            for (int k = 0; k < len && same; k++) same = sameExercise(&q->ex[at + k], &e[k]);
            if (same) continue;
            for (int k = 0, j; k < len; k++) if ((j = exIn(q, exKey(&e[k]))) >= 0) takeOut(q, j);
            if (!putIn(q, at < 0 ? i : at, e, len)) return false;
            continue;
        }
        int done = lastDone(day, was->name, exKey(e)), at = exIn(q, exKey(e));
        if (!done) continue;
        if (at >= 0 && q->ex[at].fmt) { takeOut(q, at); at = -1; }
        if (at < 0) {
            Exercise left = *e; // se quita lo que faltaba
            left.sets = done;
            if (left.nPlan > done) left.nPlan = done;
            if (!putIn(q, i, &left, 1)) return false;
        } else if (q->ex[at].sets < done) q->ex[at].sets = done;
    }
    if (q->n < 1 || q->n > MAX_EX) return false;
    strcpy(q->name, routines[r].name);
    fixBlocks(q);
    return true;
}
bool planChanged(int day, int r) { const Routine *q = planOf(day, r); return q != &routines[r] && !sameRoutine(q, &routines[r]); }
bool planPut(int day, int r, const Routine *in) {
    static Routine q;
    static DayPlan was[MAX_PLANS];
    int n = nPlans, i = 0;
    q = *in;
    if (!planFit(day, r, &q)) return false;
    memcpy(was, dayPlan, sizeof was);
    while (i < nPlans && (dayPlan[i].day != day || strcmp(dayPlan[i].r.name, q.name))) i++;
    if (sameRoutine(&q, &routines[r])) { // como la rutina: no hace falta
        if (i == n) return true;
        memmove(&dayPlan[i], &dayPlan[i + 1], (--nPlans - i) * sizeof *dayPlan);
    } else {
        if (i == MAX_PLANS) { // sobra el dia mas viejo
            for (int k = i = 0; k < nPlans; k++) if (dayPlan[k].day < dayPlan[i].day) i = k;
        } else if (i == nPlans) nPlans++;
        dayPlan[i] = (DayPlan){day, q};
    }
    bool ok = savePlans();
    if (!ok) { memcpy(dayPlan, was, sizeof was); nPlans = n; } // ni en la SD ni en pantalla
    knowAgain();
    dataVer++;
    return ok;
}
// La que la version personal ofrece por bloques: «# por bloques | NOMBRE | ejercicio=formato | ...», en la primera linea.
static Routine model;
const Routine *factoryDay(void) { return model.n ? &model : NULL; }
static void loadModel(void) {
    char line[640], *f[MAX_EX + 2], err[96];
    int n = 0;
    memset(&model, 0, sizeof model);
    if (!factoryPlan || strncmp(factoryPlan, "# por bloques", 13)) return;
    const char *t = factoryPlan;
    for (char *p = nextLine(&t, line, sizeof line); p && n < MAX_EX + 2; f[n++] = p) if ((p = strchr(p, '|'))) *p++ = 0;
    if (n < 2 || !f[0] || !parseRoutines(t, err, sizeof err)) return; // las de verdad se leen despues
    int r = routineIndex(trim(f[0]));
    if (r < 0) return;
    model = routines[r];
    for (int i = 0; i < model.n; i++) for (int k = 1; k < n && f[k]; k++) {
        size_t z = strcspn(f[k], "=");
        char *name = f[k] + strspn(f[k], " "), *fmt = f[k] + z + (f[k][z] != 0);
        if (strncmp(name, exKey(&model.ex[i]), f[k] + z - name) || exKey(&model.ex[i])[f[k] + z - name]) continue;
        for (int m = FM_EMOM; m < NFM; m++) if (!strncasecmp(fmt, FORMATS[m], strlen(FORMATS[m]))) model.ex[i].fmt = m;
    }
}

// ---------- Series ----------
static void writeSet(FILE *f, const SetRec *r) {
    char d[16], w[16], p[3][320], x[4][12] = {"", "", "", ""}; // caben 9 discos de cada clase
    dateText(r->day, d, sizeof d);
    for (int i = 0; i < 3; i++) pinText(&r->pins, i, p[i], sizeof p[i]);
    if (r->secs) snprintf(x[0], 12, "%d", r->secs);
    if (r->other) snprintf(x[1], 12, "%d", r->other);
    if (r->hands) snprintf(x[2], 12, "%d", r->hands - 1);
    if (r->bar) fileW(r->bar, x[3]);
    fprintf(f, "%s;%s;%s;%d;%s;%d;%d;%s;%s;%s;%s;%s;%s;%s;%s\n", d, r->routine, r->ex, r->set, fileW(r->w, w), r->reps, r->rir, p[0], p[1], p[2], r->code, x[0], x[1], x[2], x[3]);
}
// Las diez primeras son las de siempre. mancuernas: 2, los kilos son la suma de las dos; vacio, serie de antes de la 0.9.
enum { SET_COLS = 15, OLD_COLS = 10 };
static const char SETS_HEAD[] = "fecha;entreno;ejercicio;serie;kg;reps;rir;pin inicio;pin medio;pin final;codigo;segundos;otro lado;mancuernas;barra\n";
static bool rewriteSets(void) {
    setsDirty = true; // hasta que se guarde entero
    if (!mayRewrite(SETS)) return false;
    FILE *f = beginSave("series.csv");
    if (!f) return false;
    fputs(SETS_HEAD, f);
    for (int i = 0; i < nSets; i++) writeSet(f, &sets[i]);
    if (!endSave(f, "series.csv")) return false;
    setsDirty = setsLoose = false;
    return true;
}
const char *exKey(const Exercise *e) { return e->code[0] ? e->code : e->name; }
const char *setKey(const SetRec *s) { return s->code[0] ? s->code : s->ex; }
static int knownId(const char *key, const char *name) { // -1 si no esta; con name, se añade
    static int last;
    if (last < nKnown && !strcmp(known[last].key, key)) return last;
    for (int i = 0; i < nKnown; i++) if (!strcmp(known[i].key, key)) return last = i;
    if (!name || nKnown == 32767) return -1;
    if (nKnown == capKnown) {
        int c = capKnown ? capKnown * 2 : 64;
        Known *p = realloc(known, c * sizeof *p);
        if (!p) return -1;
        known = p;
        capKnown = c;
    }
    known[nKnown] = (Known){.ex = findExercise(key)};
    strcpy(known[nKnown].key, key);
    strcpy(known[nKnown].name, name);
    return nKnown++;
}
const char *nameOf(const char *key) {
    const Exercise *e = findExercise(key);
    int id = e ? -1 : knownId(key, NULL);
    return e ? e->name : id >= 0 ? known[id].name : key;
}
const Exercise *exerciseOf(const SetRec *s) {
    return s >= sets && s < sets + nSets ? known[exId[s - sets]].ex : findExercise(setKey(s));
}
// Las series se guardan en memoria ordenadas por dia: asi se encuentra una fecha sin mirarlas todas.
int firstOf(int day) { // primera serie de ese dia o posterior
    int a = 0, b = nSets;
    while (a < b) { int m = (a + b) / 2; if (sets[m].day < day) a = m + 1; else b = m; }
    return a;
}
static bool pushSet(const SetRec *r) {
    if (nSets == capSets) {
        int c = capSets ? capSets * 2 : 512;
        SetRec *p = realloc(sets, c * sizeof *p);
        if (!p) return false;
        sets = p;
        short *q = realloc(exId, c * sizeof *q);
        if (!q) return false;
        exId = q;
        capSets = c;
    }
    int id = knownId(setKey(r), r->ex);
    if (id < 0) return false;
    int i = nSets && sets[nSets - 1].day > r->day ? firstOf(r->day + 1) : nSets;
    memmove(&sets[i + 1], &sets[i], (nSets - i) * sizeof *sets);
    memmove(&exId[i + 1], &exId[i], (nSets - i) * sizeof *exId);
    sets[i] = *r;
    exId[i] = id;
    nSets++;
    dataVer++;
    dataTouched(r->day);
    return true;
}
static bool loadSets(void) {
    Csv c;
    char *f[SET_COLS];
    if (!csvOpen(&c, SETS, SET_COLS)) return false;
    c.full = OLD_COLS;
    char head[400];
    snprintf(head, sizeof head, "%.*s", (int)strcspn(c.at, "\n"), c.at);
    bool marks = strstr(head, "mancuernas") != NULL;
    dataLost = dataFormat >= 2 && !marks && !strncasecmp(head + (*head == '"'), "fecha", 5);
    int commas = 0; // sin cabecera, cuantas columnas son lo dice la primera linea
    for (char *p = c.at; *p && *p != '\n'; p++) commas += *p == ',';
    if (!marks && commas != SET_COLS - 1) c.cols = OLD_COLS;
    bool ok = true;
    for (int n; ok && (n = csvLine(&c, f, SET_COLS));) {
        SetRec r = {0};
        bool torn = c.last && c.torn && n < SET_COLS && (marks || n > OLD_COLS); // le falta la marca: sus kilos ya son los buenos
        for (int i = n; i < SET_COLS; i++) f[i] = "";
        // Falta una casilla de en medio y los numeros saldrian corridos. Si solo faltan las vacias del final (las quita alguna hoja de calculo), vale.
        int whole = marks ? SET_COLS : OLD_COLS;
        bool shifted = n < whole && n != OLD_COLS && !(c.last && c.torn) && n > 7 && (!*f[n - 1] || (n == SET_COLS - 1 && (strlen(f[13]) != 1 || *f[13] > '2')) || (n > 9 && isCode(f[9])));
        if (shifted) { csvBad(&c); continue; }
        if (n < 7 || !parseDate(f[0], &r.day) || !parseDec(f[4], &r.w) || !parseWhole(f[3], &r.set) || !parseWhole(f[5], &r.reps) || !parseWhole(f[6], &r.rir) || r.set < 1 || !*f[2] || (!*f[5] && atoi(f[11]) < 1)) { csvBad(&c); continue; }
        bool all = copyText(r.routine, NAME_LEN, f[1]) & copyText(r.ex, NAME_LEN, f[2]);
        for (int i = 7; i < 10; i++) all &= parsePins(f[i], &r.pins, i - 7);
        if (isCode(f[10])) strcpy(r.code, f[10]); else all &= !*f[10];
        int hands = -1;
        all &= parseWhole(f[11], &r.secs) && r.secs >= 0 && r.secs <= MAX_SECS && parseWhole(f[12], &r.other) && r.other >= 0;
        if (*f[13]) { if (parseWhole(f[13], &hands) && hands >= 0 && hands <= 2) r.hands = hands + 1; else all = false; }
        if (*f[14] && (!parseDec(f[14], &r.bar) || r.bar > 99900)) { r.bar = 0; all = false; }
        if ((torn || (marks && n == OLD_COLS)) && !r.hands) r.hands = HANDS_ASIS; // diez casillas entre las nuevas: la ha apuntado una version vieja, que ya enseñaba la suma
        if (!all) csvBad(&c); // vale, pero algo no cabe o no se entiende
        SetRec *old = findSet(r.day, r.routine, setKey(&r), r.set);
        if (old) { // corregida despues; si es la linea a medias, vale la de antes
            setsLoose = true;
            if (c.last && c.torn) c.copy = true; else *old = r;
        } else ok = pushSet(&r);
    }
    csvClose(&c, &setsDirty);
    return ok;
}
static int handsOf(const Exercise *e) { return e->eq == EQ_DUMBBELL ? HANDS_TWO : e->eq == EQ_SINGLE ? HANDS_ONE : HANDS_NONE; }
// Las series de antes de la 0.9 no llevan marca. Las de dos mancuernas son kilos de una mano: se doblan y se marcan a la vez,
// asi que no se puede hacer dos veces. Si el ejercicio no esta en la rutina no se sabe de que es: se queda igual, sin marca.
char loadNote[2][160];
static bool upgradeSets(char *gone, size_t gn, bool *doubled) {
    bool any = false;
    for (int i = 0; i < nSets; i++) {
        SetRec *s = &sets[i];
        const Exercise *e = known[exId[i]].ex;
        if (s->hands && s->hands != HANDS_ASIS) continue;
        if (!e) { if (!s->hands && !*gone) snprintf(gone, gn, "%s", s->ex); if (s->hands) s->hands = 0; continue; }
        if (!s->hands && !dataLost && e->eq == EQ_DUMBBELL) { s->w *= 2; *doubled = true; }
        if (!s->hands && e->eq == EQ_BAR && !s->bar) s->bar = cfg.bar; // lo que se les sumo entonces
        s->hands = handsOf(e);
        any = true;
    }
    if (any) dataVer++;
    return any;
}
int exerciseCount(void) { return nKnown; }
const char *exerciseKey(int id) { return known[id].key; }
int exerciseId(int set) { return exId[set]; }
SetRec *findSet(int day, const char *routine, const char *ex, int set) {
    int i = firstOf(day + 1) - 1;
    if (i < 0 || sets[i].day != day) return NULL;
    int id = knownId(ex, NULL);
    for (; i >= 0 && sets[i].day == day; i--)
        if (exId[i] == id && sets[i].set == set && !strcmp(sets[i].routine, routine)) return &sets[i];
    return NULL;
}
bool putSet(const SetRec *in) {
    SetRec full = *in, *r = &full;
    const Exercise *e = findExercise(setKey(r));
    if (!r->hands && e) r->hands = handsOf(e);
    SetRec *old = findSet(r->day, r->routine, setKey(r), r->set);
    if (old) *old = *r;
    else if (!pushSet(r)) return false;
    dataVer++;
    dataTouched(r->day);
    if (setsDirty || (old && adopted)) return rewriteSets();
    FILE *f = beginAppend("series.csv");
    if (!f) return rewriteSets();
    writeSet(f, r);
    if (!endAppend(f)) { setsDirty = true; return false; }
    if (old) setsLoose = true;
    return true;
}
bool deleteSet(SetRec *r) {
    int i = r - sets;
    dataTouched(r->day);
    memmove(r, r + 1, (nSets - i - 1) * sizeof *r);
    memmove(&exId[i], &exId[i + 1], (nSets - i - 1) * sizeof *exId);
    nSets--;
    dataVer++;
    return rewriteSets();
}
SetRec *previousMark(int day, const char *ex, int set) {
    int id = knownId(ex, NULL);
    for (int i = id < 0 ? -1 : firstOf(day) - 1; i >= 0; i--)
        if (exId[i] == id && sets[i].set == set) return &sets[i];
    return NULL;
}
// Lo preguntan las pantallas en cada dibujo, y recorrer dos años de series cada vez las frenaba: se recuerda hasta que cambien los datos.
bool doneIn(int day, const char *routine, const char *ex) {
    static struct { int id, day; unsigned ver; bool done; char routine[NAME_LEN]; } memo[64];
    int id = knownId(ex, NULL);
    if (id < 0) return false;
    int k = id % 64;
    if (memo[k].routine[0] && memo[k].id == id && memo[k].day == day && memo[k].ver == (unsigned)dataVer && !strcmp(memo[k].routine, routine)) return memo[k].done;
    bool done = false;
    for (int i = firstOf(day) - 1; i >= 0 && !done; i--) done = exId[i] == id && !strcmp(sets[i].routine, routine);
    memo[k].id = id; memo[k].day = day; memo[k].ver = dataVer; memo[k].done = done;
    copyText(memo[k].routine, NAME_LEN, routine);
    return done;
}
SetRec *lastMark(const char *ex) { // la mejor serie del ultimo dia que se hizo
    SetRec *best = NULL;
    int id = knownId(ex, NULL);
    for (int i = id < 0 ? -1 : nSets - 1; i >= 0 && (!best || sets[i].day == best->day); i--)
        if (exId[i] == id && (!best || setScore(&sets[i]) > setScore(best))) best = &sets[i];
    return best;
}
SetRec *bestBefore(int day, const char *ex) {
    SetRec *best = NULL;
    int id = knownId(ex, NULL);
    for (int i = id < 0 ? -1 : firstOf(day) - 1; i >= 0; i--)
        if (exId[i] == id && (!best || setScore(&sets[i]) > setScore(best))) best = &sets[i];
    return best;
}
int lastTrainDay(int day) { int i = firstOf(day); return i ? sets[i - 1].day : -1; }
// Peso que se podria levantar a una repeticion (formula de Epley). Sin peso cuentan las repeticiones; por tiempo, los segundos.
int setScore(const SetRec *s) {
    const Exercise *e = exerciseOf(s);
    bool less = e && e->eq == EQ_ASSIST; // cuanto menos quita la goma, mejor
    int reps = s->other && s->other < s->reps ? s->other : s->reps, w = s->w; // por lados manda el que hizo menos
    if (s->secs) {
        int secs = s->other && s->other < s->secs ? s->other : s->secs, kg = w / 125 < 999 ? w / 125 : 999;
        return secs * 1000 + (less ? 999 - kg : kg);
    }
    if (less) return (100000 - w) * 100 + reps;
    if (s->hands == HANDS_TWO && w % 2 == 0) return 2 * (int)((long long)(w / 2) * (30 + reps) / 30); // el doble exacto de cuando se apuntaba una
    return w > 0 ? (int)((long long)w * (30 + reps) / 30) : reps;
}
bool outdone(const SetRec *s, const SetRec *by) {
    if (!s->secs || !by->secs) return setScore(by) >= setScore(s);
    const Exercise *e = exerciseOf(s);
    int a = s->other && s->other < s->secs ? s->other : s->secs, b = by->other && by->other < by->secs ? by->other : by->secs;
    return b >= a && (e && e->eq == EQ_ASSIST ? by->w <= s->w : by->w >= s->w); // hacen falta las dos cosas
}
bool isRecord(const SetRec *s, int day) {
    bool any = false;
    int id = knownId(setKey(s), NULL);
    for (int i = id < 0 ? -1 : firstOf(day) - 1; i >= 0; i--) {
        if (exId[i] != id) continue;
        if (outdone(s, &sets[i])) return false;
        any = true;
    }
    return any;
}
int setsDone(int day, const Routine *r, const Exercise *e) {
    int n = 0;
    if (e->fmt) {
        int i = 0;
        while (i < r->n && strcmp(exKey(&r->ex[i]), exKey(e))) i++;
        if (i < r->n && findBlock(day, r->name, exKey(&r->ex[blockFirst(r, i)]))) return e->sets;
        if (e->fmt == FM_CIRC) return 0; // las vueltas apuntadas no dicen que haya acabado
    }
    for (int s = 1; s <= e->sets; s++) n += findSet(day, r->name, exKey(e), s) != NULL;
    return n;
}
int plannedSets(const Routine *r) {
    int n = 0;
    for (int i = 0; i < r->n; i++) n += r->ex[i].sets;
    return n;
}
int routineSetsDone(int day, const Routine *r) {
    int n = 0;
    for (int i = 0; i < r->n; i++) n += setsDone(day, r, &r->ex[i]);
    return n;
}
bool trained(int day, const char *routine) {
    for (int i = firstOf(day + 1) - 1; i >= 0 && sets[i].day == day; i--)
        if (!routine || !strcmp(sets[i].routine, routine)) return true;
    return false;
}
int routineIndex(const char *name) {
    for (int r = 0; r < nRoutines; r++) if (!strcmp(routines[r].name, name)) return r;
    return -1;
}
int dayRoutines(int day, const char *out[], int max) {
    int n = 0;
    for (int i = firstOf(day); i < nSets && sets[i].day == day; i++) {
        bool dup = false;
        for (int k = 0; k < n && !dup; k++) dup = !strcmp(out[k], sets[i].routine);
        if (!dup && n < max) out[n++] = sets[i].routine;
    }
    return n;
}
int weekStreak(int today) {
    int n = 0;
    for (int w = weekStart(today);; w -= 7) {
        int last = lastTrainDay(w + 7);
        if (last >= w) n++;
        else if (w < weekStart(today)) return n;
        if (last < 0) return n;
    }
}
int weekTrainings(int start) {
    int n = 0;
    for (int d = start; d < start + 7; d++)
        for (int r = 0; r < nRoutines; r++) n += trained(d, routines[r].name);
    return n;
}
int leftHalf(int day, int r) {
    const Routine *q = planOf(day, r);
    int n = routineSetsDone(day, q);
    const Session *s = n ? sessionOn(day, q->name) : NULL;
    return n >= plannedSets(q) || (s && s->secs > s->last && s->last > 0) ? 0 : n; // acabado a mano: no quedo a medias. El que se cierra solo acaba en su ultima serie
}
int nextRoutine(int today) {
    int best = -1, bestDay = 0;
    Session *live = runningSession();
    for (int r = 0; live && r < nRoutines; r++) if (!strcmp(routines[r].name, live->routine)) return r;
    for (int i = firstOf(today + 1) - 1; i >= 0 && best < 0; i--)
        for (int r = 0; r < nRoutines; r++)
            if (!strcmp(routines[r].name, sets[i].routine)) { best = r; bestDay = sets[i].day; }
    if (best < 0) return 0;
    if (bestDay == today && leftHalf(today, best)) return best;
    return (best + 1) % nRoutines;
}
int pinTotal(const Pins *p, int pin) {
    int t = 0;
    for (int i = 0; i < NDISC; i++) t += p->n[pin][i] * DISC[i];
    return t;
}
int pinsTotal(const Pins *p) { return pinTotal(p, 0) + pinTotal(p, 1) + pinTotal(p, 2); }
int platesPerSide(int side, int count[NDISC]) {
    for (int i = 0; i < NDISC; i++) {
        count[i] = side > 0 ? side / DISC[i] : 0;
        side -= count[i] * DISC[i];
    }
    return side;
}
const Exercise *findExercise(const char *key) {
    for (int r = 0; r < nRoutines; r++)
        for (int i = 0; i < routines[r].n; i++) if (!strcmp(exKey(&routines[r].ex[i]), key)) return &routines[r].ex[i];
    for (int d = nPlans - 1; d >= 0; d--) { int i = exIn(&dayPlan[d].r, key); if (i >= 0) return &dayPlan[d].r.ex[i]; } // añadido solo para un dia
    return NULL;
}
double setVolume(const SetRec *r) {
    const Exercise *e = exerciseOf(r);
    if (r->secs || (e && e->eq == EQ_ASSIST)) return 0; // esos kilos ayudan, no se levantan
    return r->w / 100.0 * (e && e->sides ? r->reps + (r->other ? r->other : r->reps) : r->reps);
}
int dumbbellAt(int i) { return (i < 10 ? i + 1 : i < 20 ? 10 + 2 * (i - 9) : 30 + 5 * (i - 19)) * 100; }
int dumbbellStep(int w, int dir) {
    if (dir > 0) {
        for (int i = 0; i < NDUMB; i++) if (dumbbellAt(i) > w) return dumbbellAt(i);
        return w;
    }
    for (int i = NDUMB - 1; i >= 0; i--) if (dumbbellAt(i) < w) return dumbbellAt(i);
    return 0;
}
int dumbbellRank(int w) { return w <= 1000 ? 0 : w <= 3000 ? 1 : 2; }
char *fmtMark(const SetRec *r, char *b, size_t n) {
    const Exercise *e = exerciseOf(r);
    char w[16], q[40], a[16], o[16];
    bool body = e && e->eq == EQ_BODY, bare = (body || !e) && !r->w, sides = e && e->sides;
    if (r->secs) {
        fmtSecs(r->secs, a);
        if (r->other) snprintf(q, sizeof q, T(TX_MARCA_Y), a, fmtSecs(r->other, o));
        else snprintf(q, sizeof q, sides ? T(TX_MARCA_POR_LADO) : "%s", a);
    } else if (r->other || sides) {
        snprintf(a, sizeof a, "%d", r->reps);
        snprintf(o, sizeof o, "%d", r->other);
        if (r->other) snprintf(q, sizeof q, T(TX_MARCA_Y), a, o); else snprintf(q, sizeof q, T(TX_MARCA_POR_LADO), a);
    } else snprintf(q, sizeof q, bare ? r->reps == 1 ? "1 rep" : "%d reps" : "%d", r->reps);
    if (bare) snprintf(b, n, "%s", q);
    else snprintf(b, n, "%s%s kg × %s", body ? "+" : e && e->eq == EQ_ASSIST ? "-" : "", fmtW(r->w, w), q);
    return b;
}
char *fmtSecs(int s, char *b) { if (s < 60) sprintf(b, "%d s", s); else sprintf(b, "%d:%02d", s / 60, s % 60); return b; }
int exerciseNames(const char *out[], int max) {
    int n = 0;
    char *seen = calloc(nKnown + 1, 1);
    for (int i = nSets - 1; seen && i >= 0 && n < max; i--) if (!seen[exId[i]]) { seen[exId[i]] = 1; out[n++] = known[exId[i]].key; }
    free(seen);
    return n;
}
int exerciseHistory(const char *ex, SetRec **out, int max) {
    int n = 0, id = knownId(ex, NULL);
    for (int i = 0; i < nSets; i++) {
        SetRec *s = &sets[i];
        if (exId[i] != id) continue;
        int k = n;
        while (k > 0 && out[k - 1]->day > s->day) k--;
        if (k > 0 && out[k - 1]->day == s->day) {
            SetRec *b = out[k - 1];
            if (setScore(s) > setScore(b)) out[k - 1] = s;
            continue;
        }
        if (n == max) {           // lleno: se olvida el dia mas antiguo
            if (k == 0) continue;
            memmove(out, out + 1, (k - 1) * sizeof *out);
            out[k - 1] = s;
        } else {
            memmove(out + k + 1, out + k, (n - k) * sizeof *out);
            out[k] = s;
            n++;
        }
    }
    return n;
}

// ---------- Diario ----------
static const char DIARY_HEAD[] = "fecha;peso kg;cardio;recuperacion;tipo de dia;entreno;sens. entreno;pasos;agua l;sens. dieta;comida libre;suplementos;notas\n";
SetRec *bestSet(const char *ex, int day) {
    const Exercise *e = findExercise(ex);
    int sign = e && e->eq == EQ_ASSIST ? -1 : 1; // con goma, el maximo es quitarse menos kilos
    SetRec *b = NULL;
    int id = knownId(ex, NULL);
    if (id < 0) return NULL;
    if (day < 0 && known[id].ver == dataVer) return known[id].best < 0 ? NULL : &sets[known[id].best];
    for (int i = day < 0 ? 0 : firstOf(day); i < nSets && (day < 0 || sets[i].day == day); i++)
        if (exId[i] == id && (!b || (sets[i].secs && b->secs ? setScore(&sets[i]) > setScore(b) // por tiempo, los segundos
            : sign * sets[i].w > sign * b->w || (sets[i].w == b->w && sets[i].reps > b->reps)))) b = &sets[i];
    if (day < 0) { known[id].best = b ? b - sets : -1; known[id].ver = dataVer; }
    return b;
}
int lastDay(const char *routine, int before) {
    for (int i = firstOf(before) - 1; i >= 0; i--) if (!strcmp(sets[i].routine, routine)) return sets[i].day;
    return -1;
}

// ---------- Tiempos ----------
static long long began(const Session *s) { return s->day * 86400LL + s->start; }
static void writeTime(FILE *f, const Session *s) {
    char d[16];
    dateText(s->day, d, sizeof d);
    fprintf(f, "%s;%s;%02d:%02d:%02d;%d;", d, s->routine, s->start / 3600, s->start / 60 % 60, s->start % 60, s->last);
    if (s->secs >= 0) fprintf(f, "%d", s->secs);
    fputc('\n', f);
}
static bool saveTimes(void) {
    timesDirty = true;
    if (!mayRewrite(TIMES)) return false;
    FILE *f = beginSave("tiempos.csv");
    if (!f) return false;
    fputs("fecha;entreno;hora de inicio;segundos hasta la ultima serie;segundos en total\n", f);
    for (int i = 0; i < nTimes; i++) writeTime(f, &times[i]);
    if (!endSave(f, "tiempos.csv")) return false;
    timesDirty = timesLoose = false;
    return true;
}
static bool appendTime(void) { // solo el entreno en marcha, que es el ultimo
    FILE *f = timesDirty || adopted ? NULL : beginAppend("tiempos.csv");
    if (!f) return saveTimes();
    writeTime(f, &times[nTimes - 1]);
    if (!endAppend(f)) { timesDirty = true; return false; }
    return true;
}
static bool pushTime(const Session *s) {
    if (nTimes == capTimes) {
        int c = capTimes ? capTimes * 2 : 64;
        Session *p = realloc(times, c * sizeof *p);
        if (!p) return false;
        times = p;
        capTimes = c;
    }
    times[nTimes++] = *s;
    return true;
}
static bool parseClock(const char *s, int *secs) { // 18:30:00, 18:30 o 6:30:00 PM
    int h, m, sec = 0, n = sscanf(s, "%2d:%2d:%2d", &h, &m, &sec);
    if (n < 2 || h < 0 || h > 23 || m < 0 || m > 59 || sec < 0 || sec > 59) return false;
    if (strpbrk(s, "pP") && h < 12) h += 12; else if (strpbrk(s, "aA") && h == 12) h = 0;
    *secs = h * 3600 + m * 60 + sec;
    return true;
}
static bool loadTimes(void) {
    Csv c;
    char *f[5];
    if (!csvOpen(&c, TIMES, 5)) return false;
    bool ok = true;
    for (int n; ok && (n = csvLine(&c, f, 5));) {
        Session s = {0};
        if (n < 5 || !parseDate(f[0], &s.day) || !*f[1] || !parseClock(f[2], &s.start) || !parseWhole(f[3], &s.last) || !parseWhole(f[4], &s.secs) || s.last < 0 || s.secs < 0) { csvBad(&c); continue; }
        if (!*f[4]) s.secs = -1;
        if (!copyText(s.routine, NAME_LEN, f[1])) csvBad(&c);
        Session *old = nTimes ? &times[nTimes - 1] : NULL;
        if (old && old->day == s.day && old->start == s.start && !strcmp(old->routine, s.routine)) { // el mismo, mas tarde
            timesLoose = true;
            if (c.last && c.torn) c.copy = true; else *old = s;
        } else ok = pushTime(&s);
    }
    csvClose(&c, &timesDirty);
    return ok;
}
Session *runningSession(void) { return nTimes && times[nTimes - 1].secs < 0 ? &times[nTimes - 1] : NULL; }
int elapsed(const Session *s, long long now) {
    if (s->secs >= 0) return s->secs;
    long long e = now - began(s);
    return e < s->last ? s->last : e > 359999 ? 359999 : e; // si se atrasa el reloj de la consola no va hacia atras
}
static void finish(int secs) {
    if (secs > 0) times[nTimes - 1].secs = secs;
    else nTimes--; // no llego a hacerse nada
}
bool endSession(long long now) {
    Session *s = runningSession();
    if (!s) return true;
    finish(elapsed(s, now));
    return saveTimes();
}
bool dropSession(void) {
    if (!runningSession()) return true;
    finish(0);
    return saveTimes();
}
bool startSession(const char *routine, long long now) {
    Session *old = runningSession(), s = {.day = now / 86400, .start = now % 86400, .secs = -1};
    if (old) finish(old->last); // cambio de entreno: el otro acabo en su ultima serie
    copyText(s.routine, NAME_LEN, routine);
    return pushTime(&s) && (old ? saveTimes() : appendTime());
}
bool touchSession(long long now) {
    Session *s = runningSession();
    if (!s) return true;
    s->last = elapsed(s, now);
    timesLoose = true;
    return appendTime();
}
bool closeForgotten(long long now) {
    Session *s = runningSession();
    if (!s || (elapsed(s, now) - s->last <= MAX_REST && now >= began(s) - 60)) return false;
    finish(s->last);
    saveTimes();
    return true;
}
// ---------- Bloques hechos ----------
#define BLOCK_COLS 14
static void writeBlockRec(FILE *f, const BlockRec *b) {
    char d[16];
    dateText(b->day, d, sizeof d);
    fprintf(f, "%s;%s;%s;%s;%s;%d;%d;%d;%d;%d;%d;%d;%d;%s", d, b->routine, b->ex, b->code, FORMATS[b->fmt], b->every, b->plan, b->reps, b->full, b->of, b->extra, b->secs, b->paused, b->with[0]);
    for (int i = 1; i < MAX_GROUP - 1 && *b->with[i]; i++) fprintf(f, "|%s", b->with[i]);
    fputc('\n', f);
}
static bool saveBlocks(void) {
    blocksDirty = true;
    if (!mayRewrite(BLOCKS)) return false;
    FILE *f = beginSave("bloques.csv");
    if (!f) return false;
    fputs("fecha;entreno;ejercicio;codigo;formato;cada;reps previstas;reps hechas;completos;de;reps de mas;segundos;con pausa;junto a\n", f);
    for (int i = 0; i < nBlocks; i++) writeBlockRec(f, &blocks[i]);
    if (!endSave(f, "bloques.csv")) return false;
    blocksDirty = blocksLoose = false;
    return true;
}
static const char *blockKey(const BlockRec *b) { return b->code[0] ? b->code : b->ex; }
static BlockRec *blockOf(int day, const char *routine, const char *key) {
    for (int i = nBlocks - 1; i >= 0 && blocks[i].day >= day; i--)
        if (blocks[i].day == day && !strcmp(blockKey(&blocks[i]), key) && !strcmp(blocks[i].routine, routine)) return &blocks[i];
    return NULL;
}
const BlockRec *findBlock(int day, const char *routine, const char *key) { return blockOf(day, routine, key); }
const BlockRec *lastBlock(int day, const char *routine, const char *key) {
    for (int i = nBlocks - 1; i >= 0; i--)
        if (blocks[i].day < day && !strcmp(blockKey(&blocks[i]), key) && !strcmp(blocks[i].routine, routine)) return &blocks[i];
    return NULL;
}
bool inBlock(const SetRec *s) { // se hizo en un EMOM, un circuito o una escalera
    if (s->set == TRY_SET) return false;
    int a = 0, b = nBlocks;
    while (a < b) { int m = (a + b) / 2; if (blocks[m].day < s->day) a = m + 1; else b = m; }
    for (; a < nBlocks && blocks[a].day == s->day; a++) {
        if (strcmp(blocks[a].routine, s->routine)) continue;
        if (!strcmp(blockKey(&blocks[a]), setKey(s))) return true;
        for (int i = 0; i < MAX_GROUP - 1; i++) if (*blocks[a].with[i] && !strcmp(blocks[a].with[i], setKey(s))) return true;
    }
    return false;
}
static bool pushBlock(const BlockRec *b) {
    if (nBlocks == capBlocks) {
        int c = capBlocks ? capBlocks * 2 : 64;
        BlockRec *p = realloc(blocks, c * sizeof *p);
        if (!p) return false;
        blocks = p;
        capBlocks = c;
    }
    int i = nBlocks++;
    for (; i && blocks[i - 1].day > b->day; i--) blocks[i] = blocks[i - 1];
    blocks[i] = *b;
    return true;
}
bool putBlock(const BlockRec *b) {
    BlockRec *old = blockOf(b->day, b->routine, blockKey(b));
    if (old && !memcmp(old, b, sizeof *b)) return true;
    if (old) *old = *b; else if (!pushBlock(b)) return false;
    dataVer++;
    dataTouched(b->day);
    FILE *f = blocksDirty || adopted || !exists("bloques.csv") ? NULL : beginAppend("bloques.csv");
    if (!f) return saveBlocks();
    writeBlockRec(f, b);
    if (!endAppend(f)) { blocksDirty = true; return false; }
    if (old) blocksLoose = true;
    return true;
}
static bool loadBlocks(void) {
    Csv c;
    char *f[BLOCK_COLS];
    nBlocks = 0;
    blocksDirty = blocksLoose = false;
    if (!csvOpen(&c, BLOCKS, BLOCK_COLS)) return false;
    bool ok = true;
    for (int n; ok && (n = csvLine(&c, f, BLOCK_COLS));) {
        BlockRec b;
        memset(&b, 0, sizeof b); // se comparan enteros
        int *const v[] = {&b.every, &b.plan, &b.reps, &b.full, &b.of, &b.extra, &b.secs}, paused = 0;
        bool good = n == BLOCK_COLS && parseDate(f[0], &b.day) && *f[1] && *f[2] && (!*f[3] || isCode(f[3])) && parseWhole(f[12], &paused);
        for (int i = 0; i < 7 && good; i++) good = parseWhole(f[5 + i], v[i]) && *v[i] >= 0;
        for (int i = FM_EMOM; i < NFM && good; i++) if (!strcasecmp(f[4], FORMATS[i])) b.fmt = i;
        if (!good || !b.fmt) { csvBad(&c); continue; }
        b.paused = paused;
        if (!(copyText(b.routine, NAME_LEN, f[1]) & copyText(b.ex, NAME_LEN, f[2]))) csvBad(&c);
        strcpy(b.code, f[3]);
        char *p = f[13];
        for (int i = 0; i < MAX_GROUP - 1 && p && *p; i++) { char *z = strchr(p, '|'); if (z) *z++ = 0; copyText(b.with[i], NAME_LEN, p); p = z; }
        BlockRec *old = blockOf(b.day, b.routine, blockKey(&b));
        if (old) { blocksLoose = true; if (c.last && c.torn) c.copy = true; else *old = b; }
        else ok = pushBlock(&b);
    }
    csvClose(&c, &blocksDirty);
    return ok;
}
bool planWeight(const char *routine, const char *key, int w) {
    int r = routineIndex(routine);
    bool ok = true, found = false;
    for (int i = 0; r >= 0 && i < routines[r].n; i++) {
        Exercise *e = &routines[r].ex[i];
        if (strcmp(exKey(e), key)) continue;
        bool same = true;
        for (int k = 0; k < e->nPlan; k++) { same &= e->planW[k] == w; e->planW[k] = w; }
        ok = same || !planMine || saveRoutines(key);
        found = true;
        break;
    }
    bool any = false;
    for (int d = 0; d < nPlans; d++) {
        int i = strcmp(dayPlan[d].r.name, routine) ? -1 : exIn(&dayPlan[d].r, key);
        if (i < 0) continue;
        found = true;
        Exercise *e = &dayPlan[d].r.ex[i];
        for (int k = 0; k < e->nPlan; k++) { any |= e->planW[k] != w; e->planW[k] = w; }
    }
    return found && (!any || savePlans()) && ok;
}

static SetRec *topSet(int day, const char *routine, const Exercise *e) {
    SetRec *b = NULL;
    for (int k = 1; k <= e->sets; k++) {
        SetRec *q = findSet(day, routine, exKey(e), k);
        if (q && (!b || setScore(q) > setScore(b))) b = q;
    }
    return b;
}
Perf perfOf(int day, int before, const char *routine, const Exercise *e) {
    Perf p = {.best = topSet(day, routine, e), .prev = before < 0 ? NULL : topSet(before, routine, e)};
    if (!p.best) return p;
    p.record = isRecord(p.best, day);
    p.state = P_NEW;
    if (!p.prev) return p;
    int a = setScore(p.best), b = setScore(p.prev);
    p.state = a > b ? P_BETTER : a < b ? P_WORSE : P_SAME;
    p.dw = p.best->w - p.prev->w;
    p.dreps = p.best->secs || p.prev->secs ? p.best->secs - p.prev->secs : p.best->reps - p.prev->reps; // por tiempo, segundos
    return p;
}
// Mitad por acabar las series, mitad por como sale cada ejercicio frente a la vez anterior.
int perfPoints(int day, int before, const Routine *r) {
    static const int worth[] = {[P_NEW] = 80, [P_WORSE] = 20, [P_SAME] = 60, [P_BETTER] = 100};
    int sum = 0, n = 0, plan = plannedSets(r), done = routineSetsDone(day, r);
    for (int i = 0; i < r->n; i++) {
        Perf p = perfOf(day, before, r->name, &r->ex[i]);
        if (p.state != P_NONE) { sum += worth[p.state]; n++; }
    }
    if (!n || !plan) return 0;
    return ((done < plan ? done : plan) * 100 / plan + sum / n) / 2;
}
float routineVolume(int day, const Routine *r) {
    float v = 0;
    for (int i = 0; i < r->n; i++)
        for (int k = 1; k <= r->ex[i].sets; k++) {
            SetRec *q = findSet(day, r->name, exKey(&r->ex[i]), k);
            if (q) v += setVolume(q);
        }
    return v;
}
Totals totals(int from, int to) {
    Totals t = {0};
    for (int d = from, i = firstOf(from); d < to && i < nSets; d++) {
        bool did[MAX_ROUTINES] = {0}, any = false;
        for (; i < nSets && sets[i].day == d; i++) {
            int r = routineIndex(sets[i].routine);
            any = true;
            if (r >= 0) did[r] = true;
            t.sets++;
            t.vol += setVolume(&sets[i]);
        }
        t.days += any;
        for (int r = 0; r < MAX_ROUTINES; r++) t.by[r] += did[r];
    }
    for (int i = 0; i < nTimes; i++) if (times[i].day >= from && times[i].day < to && times[i].secs > 0) t.secs += times[i].secs;
    return t;
}
const Session *sessionOn(int day, const char *routine) {
    for (int i = nTimes - 1; i >= 0 && times[i].day >= day; i--) if (times[i].day == day && !strcmp(times[i].routine, routine)) return &times[i];
    return NULL;
}
const BlockRec *blockAt(int i) { return i < nBlocks ? &blocks[i] : NULL; }
const Session *sessionAt(int i) { return i < nTimes ? &times[i] : NULL; }
Session *lastSession(const char *routine) {
    for (int i = nTimes - 1; i >= 0; i--) if (times[i].secs >= 0 && !strcmp(times[i].routine, routine)) return &times[i];
    return NULL;
}
char *fmtTime(int s, char *b) {
    if (s >= 3600) sprintf(b, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    else sprintf(b, "%d:%02d", s / 60, s % 60);
    return b;
}

// ---------- Diario ----------
static Diary emptyDiary(int day) {
    Diary d = {.day = day, .weight = -1, .cardio = -1, .recovery = -1, .type = -1, .feel = -1, .steps = -1, .water = -1, .diet = -1, .freeMeal = -1, .supps = -1};
    return d;
}
static int yesNo(const char *s) { return *s == 'S' || *s == 's' ? 1 : *s == 'N' || *s == 'n' ? 0 : -1; }
static int num(const char *s, int lo, int hi) {
    if (*s < '0' || *s > '9') return -1;
    int v;
    return !parseWhole(s, &v) || v < lo || v > hi ? -1 : v;
}
static int diaryAt(int day) { // donde esta o iria ese dia: van en orden
    int a = 0, b = nDiary;
    while (a < b) { int m = (a + b) / 2; if (diary[m].day < day) a = m + 1; else b = m; }
    return a;
}
static bool sameDay(int i, int day) { return i < nDiary && diary[i].day == day; }
static void writeDiary(FILE *f, const Diary *d) {
    static const char *yn[] = {"", "No", "Sí"};
    char dt[16], w[16] = "", a[16] = "", n[4][12] = {"", "", "", ""};
    dateText(d->day, dt, sizeof dt);
    if (d->weight >= 0) fileW(d->weight, w);
    if (d->water >= 0) fileW(d->water, a);
    int v[4] = {d->recovery, d->feel, d->steps, d->diet};
    for (int k = 0; k < 4; k++) if (v[k] >= 0) snprintf(n[k], 12, "%d", v[k]);
    fprintf(f, "%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s\n", dt, w, yn[d->cardio + 1], n[0],
            d->type < 0 ? "" : d->type ? "Descanso" : "Entreno", d->training, n[1], n[2], a, n[3],
            yn[d->freeMeal + 1], yn[d->supps + 1], d->notes);
}
static bool saveDiary(void) {
    diaryDirty = true;
    if (!mayRewrite(DIARY)) return false;
    FILE *f = beginSave("diario.csv");
    if (!f) return false;
    fputs(DIARY_HEAD, f);
    for (int i = 0; i < nDiary; i++) writeDiary(f, &diary[i]);
    if (!endSave(f, "diario.csv")) return false;
    diaryDirty = diaryLoose = false;
    lateDay = -1;
    return true;
}
static bool renameDiary(const char *was, const char *now) {
    bool any = false;
    for (int i = 0; i < nDiary; i++) if (!strcmp(diary[i].training, was)) { strcpy(diary[i].training, now); any = true; }
    return any;
}
static bool pushDiary(const Diary *d) {
    if (nDiary == capDiary) {
        int c = capDiary ? capDiary * 2 : 64;
        Diary *p = realloc(diary, c * sizeof *p);
        if (!p) return false;
        diary = p;
        capDiary = c;
    }
    int i = nDiary && diary[nDiary - 1].day > d->day ? diaryAt(d->day) : nDiary;
    memmove(&diary[i + 1], &diary[i], (nDiary - i) * sizeof *diary);
    diary[i] = *d;
    nDiary++;
    return true;
}
static bool loadDiary(void) {
    Csv c;
    char *f[13];
    if (!csvOpen(&c, DIARY, 13)) return false;
    bool ok = true;
    for (int n, day; ok && (n = csvLine(&c, f, 13));) {
        if (!parseDate(f[0], &day)) { csvBad(&c); continue; }
        for (; n < 13; n++) f[n] = "";
        Diary d = emptyDiary(day);
        if (!parseDec(f[1], &d.weight)) d.weight = -1;
        d.cardio = yesNo(f[2]);
        d.recovery = num(f[3], 1, 5);
        d.type = *f[4] == 'E' ? 0 : *f[4] == 'D' ? 1 : -1;
        d.feel = num(f[6], 1, 5);
        d.steps = num(f[7], 0, 999999);
        if (!parseDec(f[8], &d.water)) d.water = -1;
        d.diet = num(f[9], 1, 5);
        d.freeMeal = yesNo(f[10]);
        d.supps = yesNo(f[11]);
        bool all = copyText(d.training, NAME_LEN, f[5]) & copyText(d.notes, sizeof d.notes, f[12]);
        const int got[13] = {0, d.weight, d.cardio, d.recovery, d.type, 0, d.feel, d.steps, d.water, d.diet, d.freeMeal, d.supps, 0};
        for (int i = 0; i < 13; i++) all &= !*f[i] || got[i] >= 0;
        if (!all) csvBad(&c); // el dia vale, pero alguna casilla no se entiende
        int at = diaryAt(day);
        if (sameDay(at, day)) { // cambiado despues; si es la linea a medias, vale la de antes
            diaryLoose = true;
            if (c.last && c.torn) c.copy = true; else diary[at] = d;
        } else ok = pushDiary(&d);
    }
    csvClose(&c, &diaryDirty);
    return ok;
}
Diary diaryGet(int day) {
    int i = diaryAt(day);
    return sameDay(i, day) ? diary[i] : emptyDiary(day);
}
// El peso de un dia es el ultimo apuntado hasta entonces; antes del primero, el primero. Se pregunta con dias cada vez mayores.
static int diaryWeights(void) { for (int i = 0; i < nDiary; i++) if (diary[i].weight > 0) return diary[i].weight; return 0; }
static int firstWeight(void) { for (int i = 0; i < nDiary; i++) if (diary[i].weight > 0) return diary[i].day; return INT_MAX; }
WeightAt weightStart(void) { return (WeightAt){0, diaryWeights()}; }
int weightOn(WeightAt *w, int day) {
    for (; w->i < nDiary && diary[w->i].day <= day; w->i++) if (diary[w->i].weight > 0) w->kg = diary[w->i].weight;
    return w->kg;
}
bool diaryLater(const Diary *in) {
    if (lateDay != in->day && !diaryFlush()) return false;
    Diary d = *in;
    copyText(d.notes, sizeof d.notes, in->notes);
    int i = diaryAt(d.day);
    bool old = sameDay(i, d.day);
    if (d.weight != (old ? diary[i].weight : -1)) dataTouched(firstWeight() < d.day ? d.day : 0); // el primer peso vale tambien para los dias de antes
    if (old) diary[i] = d;
    else if (!pushDiary(&d)) return false;
    if (lateDay != d.day) lateOld = old;
    lateDay = d.day;
    return true;
}
bool diaryPending(void) { return lateDay >= 0; }
bool diaryFlush(void) {
    if (lateDay < 0) return true;
    Diary d = diaryGet(lateDay);
    lateDay = -1; // si falla, diaryDirty hace que se guarde entero despues
    FILE *f = diaryDirty ? NULL : beginAppend("diario.csv");
    if (!f) return saveDiary();
    writeDiary(f, &d);
    if (!endAppend(f)) { diaryDirty = true; return false; }
    if (lateOld) diaryLoose = true;
    return true;
}
bool diaryPut(const Diary *d) { return diaryLater(d) && diaryFlush(); }
// ---------- Lo hecho durante el dia ----------
// Como el diario: cada cambio es una linea al final y vale la ultima. Con total 0, quitado.
static void writeExtra(FILE *f, const Extra *e) {
    char d[16];
    dateText(e->day, d, sizeof d);
    fprintf(f, "%s;%s;%d;%d\n", d, e->code, e->total, e->taps);
}
static bool saveExtras(void) {
    extrasDirty = true;
    if (!mayRewrite(EXTRAS)) return false;
    FILE *f = beginSave("extras.csv");
    if (!f) return false;
    fputs("fecha;codigo;total;toques\n", f);
    int n = 0;
    for (int i = 0; i < nExtras; i++) if (extras[i].total > 0) writeExtra(f, &extras[i]);
    if (!endSave(f, "extras.csv")) return false;
    for (int i = 0; i < nExtras; i++) if (extras[i].total > 0) { extras[n] = extras[i]; extras[n++].late = false; }
    nExtras = n;
    extrasDirty = extrasLoose = extrasLate = false;
    return true;
}
int extrasFrom(int day) {
    int a = 0, b = nExtras;
    while (a < b) { int m = (a + b) / 2; if (extras[m].day < day) a = m + 1; else b = m; }
    return a;
}
Extra extraGet(int day, const char *code) {
    for (int i = extrasFrom(day); i < nExtras && extras[i].day == day; i++) if (!strcmp(extras[i].code, code)) return extras[i];
    Extra e = {.day = day};
    snprintf(e.code, sizeof e.code, "%s", code);
    return e;
}
static int setExtra(const Extra *e, bool keep) { // 1, ya habia uno; -1, sin memoria. keep: no cambia de sitio
    int i = extrasFrom(e->day), old = 0;
    while (i < nExtras && extras[i].day == e->day && strcmp(extras[i].code, e->code)) i++;
    if (i < nExtras && extras[i].day == e->day) {
        old = 1;
        if (!keep) for (; i + 1 < nExtras && extras[i + 1].day == e->day; i++) extras[i] = extras[i + 1];
    } else {
        if (nExtras == capExtras) {
            int c = capExtras ? capExtras * 2 : 64;
            Extra *p = realloc(extras, c * sizeof *p);
            if (!p) return -1;
            extras = p;
            capExtras = c;
        }
        memmove(&extras[i + 1], &extras[i], (nExtras - i) * sizeof *extras);
        nExtras++;
    }
    extras[i] = *e;
    return old;
}
bool extraPut(const Extra *in, bool keep) {
    Extra e = *in;
    if (e.total <= 0) e.total = e.taps = 0;
    e.late = extrasLate = true;
    int r = setExtra(&e, keep);
    dataVer++;
    if (r > 0) extrasLoose = true;
    return r >= 0;
}
bool extrasPending(void) { return extrasLate; }
bool extrasFlush(void) {
    if (!extrasLate) return true;
    FILE *f = extrasDirty || !exists("extras.csv") ? NULL : beginAppend("extras.csv");
    if (!f) return saveExtras();
    extrasLate = false;
    for (int i = 0; i < nExtras; i++) if (extras[i].late) { writeExtra(f, &extras[i]); extras[i].late = false; }
    if (!endAppend(f)) { extrasDirty = true; return false; }
    return true;
}
static bool loadExtras(void) {
    Csv c;
    char *f[4];
    if (!csvOpen(&c, EXTRAS, 4)) return false;
    bool ok = true;
    for (int n; ok && (n = csvLine(&c, f, 4));) {
        Extra e = {0};
        if (n < 4 || !parseDate(f[0], &e.day) || !isCode(f[1]) || !parseWhole(f[2], &e.total) || !parseWhole(f[3], &e.taps) || !*f[2] || e.total < 0 || e.taps < 0) { csvBad(&c); continue; }
        strcpy(e.code, f[1]);
        if (c.last && c.torn && extraGet(e.day, e.code).total) { c.copy = true; continue; } // a medias: vale la de antes
        int r = setExtra(&e, false);
        if (r > 0 || !e.total) extrasLoose = true;
        ok = r >= 0;
    }
    csvClose(&c, &extrasDirty);
    return ok;
}
int diaryFirst(void) { return nDiary ? diary[0].day : -1; }
int diaryCount(const Diary *d) {
    return (d->weight >= 0) + (d->cardio >= 0) + (d->recovery >= 0) + (d->type >= 0) + (d->training[0] != 0) + (d->feel >= 0) +
           (d->steps >= 0) + (d->water >= 0) + (d->diet >= 0) + (d->freeMeal >= 0) + (d->supps >= 0);
}

// ---------- Maquinas ----------
static const char DEFAULT_MACHINES[] =
"# Cómo se carga cada máquina. Se puede cambiar en la app o aquí, con cualquier editor de texto.\n"
"# Ejercicio | tipo | pesos | extra | en vacío | kilos | barras | dibujo\n"
"# El nombre, igual que en rutina.txt. Tipos: placas, polea, discos\n"
"# Pesos: los que hay, separados por espacios (10 15 20), o cada cuánto suben (cada 2,5)\n"
"# Extra: pesa suelta que se suma, 0 si no hay. En vacío: solo se enseña, no se suma\n"
"# Kilos: total o lado, según lo que apuntes. Barras, con discos: 1, o 2 si hay una abajo y otra arriba\n"
"# Dibujo: declinado, triceps, prensa, cuadriceps, femoral, abductores, gluteos, jalon, remo, pajaros, crunch o -\n"
"\n"
"Press declinado en máquina | discos | cada 2,5 | 0 | 0 | total | 2 | declinado\n"
"Extensión de tríceps en polea | polea | cada 2,5 | 0 | 0 | total | 1 | triceps\n"
"Prensa de piernas | discos | cada 5 | 0 | 0 | total | 2 | prensa\n"
"Extensión de cuádriceps | placas | cada 5 | 0 | 0 | total | 1 | cuadriceps\n"
"Curl femoral sentado | placas | cada 5 | 0 | 0 | total | 1 | femoral\n"
"Abductores en máquina | placas | cada 5 | 0 | 0 | total | 1 | abductores\n"
"Glúteos | placas | cada 5 | 0 | 0 | total | 1 | gluteos\n"
"Jalón al pecho | polea | cada 5 | 0 | 0 | total | 1 | jalon\n"
"Remo sentado en polea | polea | cada 5 | 0 | 0 | total | 1 | remo\n"
"Pájaros en máquina | placas | cada 5 | 0 | 0 | total | 1 | pajaros\n"
"Crunch en máquina | placas | cada 5 | 0 | 0 | total | 1 | crunch\n";
static const char *const KINDS[] = {"placas", "polea", "discos"};
static const char *const ARTS[NMQ] = {"-", "declinado", "triceps", "prensa", "cuadriceps", "femoral", "abductores", "gluteos", "jalon", "remo", "pajaros", "crunch"};
static Machine machines[MAX_MACHINES];
static int nMachines;

const Machine *machineOf(const char *ex) {
    for (int i = 0; i < nMachines; i++) if (!strcmp(machines[i].ex, ex)) return &machines[i];
    return NULL;
}
Machine newMachine(const char *ex) {
    Machine m = {.step = cfg.step, .bars = 1};
    copyText(m.ex, NAME_LEN, ex);
    return m;
}
static char *weightsIn(Lang l, const Machine *m, char *b, size_t n) {
    char w[16];
    size_t len = 0;
    char dot = l == EN ? '.' : ',';
    if (!m->n) snprintf(b, n, "%s %s", l == EN ? "every" : "cada", decimal(m->step, dot, w));
    for (int i = 0; i < m->n && len < n; i++) len += snprintf(b + len, n - len, "%s%s", i ? " " : "", decimal(m->w[i], dot, w));
    return b;
}
char *weightsText(const Machine *m, char *b, size_t n) { return weightsIn(lang, m, b, n); }
bool parseWeights(const char *s, Machine *m) {
    Machine r = *m;
    char b[512], *save = NULL;
    if (strlen(s) >= sizeof b) return false;
    strcpy(b, s);
    char *t = strtok_r(b, " \t", &save);
    if (!t) return false;
    r.n = 0;
    if (!strcasecmp(t, "cada") || !strcasecmp(t, "every")) {
        t = strtok_r(NULL, " \t", &save);
        if (!t || !parseDec(t, &r.step) || r.step < 25 || r.step > 10000 || strtok_r(NULL, " \t", &save)) return false;
        *m = r;
        return true;
    }
    for (; t; t = strtok_r(NULL, " \t", &save)) { // en orden y sin repetir, los escriban como los escriban
        int c, i = r.n;
        if (!parseDec(t, &c) || c < 1 || c > 99900) return false;
        while (i && r.w[i - 1] > c) i--;
        if (i && r.w[i - 1] == c) continue;
        if (r.n == MAX_WEIGHTS) return false;
        memmove(&r.w[i + 1], &r.w[i], (r.n - i) * sizeof *r.w);
        r.w[i] = c;
        r.n++;
    }
    *m = r;
    return true;
}
static bool parseMachine(char *s, Machine *m) {
    char *f[8] = {"", "", "", "0", "0", "total", "1", "-"};
    int k = 0, kind = -1, art = -1;
    for (char *p = s; p && k < 8;) {
        f[k++] = p;
        if ((p = strchr(p, '|'))) *p++ = 0;
    }
    for (int i = 0; i < k; i++) f[i] = trim(f[i]);
    for (int i = 0; i < 3; i++) if (!strcasecmp(f[1], KINDS[i])) kind = i;
    for (int i = 0; i < NMQ; i++) if (!strcasecmp(f[7], ARTS[i])) art = i;
    *m = (Machine){.art = art, .kind = kind, .step = 500, .side = !strcasecmp(f[5], "lado"), .bars = atoi(f[6])};
    copyText(m->ex, NAME_LEN, f[0]);
    return k >= 3 && kind >= 0 && art >= 0 && m->ex[0] && parseWeights(f[2], m) && parseDec(f[3], &m->extra) && parseDec(f[4], &m->empty) &&
           m->extra <= 10000 && m->empty <= 99900 && (m->side || !strcasecmp(f[5], "total")) && (m->bars == 1 || m->bars == 2);
}
static void parseMachines(const char *text, char *err, size_t en) { // una linea que no se entiende se salta: las demas valen
    nMachines = 0;
    if (!strncmp(text, "\xEF\xBB\xBF", 3)) text += 3;
    for (int lineNo = 1; *text; lineNo++) {
        char line[640];
        size_t len = strcspn(text, "\n"), c = len < sizeof line - 1 ? len : sizeof line - 1;
        memcpy(line, text, c);
        line[c] = 0;
        text += len + (text[len] == '\n');
        char *s = trim(line);
        Machine m;
        if (!*s || *s == '#') continue;
        if (nMachines == MAX_MACHINES || !parseMachine(s, &m)) { if (!err[0]) snprintf(err, en, T(TX_MAQUINAS_TXT_LINEA_NO_SE), lineNo); continue; }
        if (!machineOf(m.ex)) machines[nMachines++] = m;
    }
}
static void writeMachine(FILE *f, const Machine *m) {
    char b[512], x[16], v[16];
    fprintf(f, "%s | %s | %s | %s | %s | %s | %d | %s\n", m->ex, KINDS[m->kind], weightsIn(ES, m, b, sizeof b), fileW(m->extra, x), fileW(m->empty, v), m->side ? "lado" : "total", m->bars, ARTS[m->art]);
}
// Solo se toca la linea de la ficha cambiada: las notas y lo que no se entiende se quedan como estaban. gone: la que se quita.
static bool saveMachines(const char *changed, const char *gone) {
    char cur[sizeof dataDir];
    strcpy(cur, dataDir);
    strcpy(dataDir, baseDir);
    char *old = readFile("maquinas.txt");
    bool ok = false;
    FILE *f = !old && exists("maquinas.txt") ? NULL : beginSave("maquinas.txt"); // si esta y no se puede leer, no se pisa
    if (f) {
        bool done = false;
        if (!old) { // la explicacion y las que vienen de serie
            const char *from = factoryGear ? factoryGear : DEFAULT_MACHINES, *end = strstr(from, "\n\n");
            fwrite(from, 1, end ? end + 2 - from : 0, f);
            for (int i = 0; i < nMachines; i++) writeMachine(f, &machines[i]);
            done = true;
        }
        for (const char *t = old ? old : ""; *t;) {
            char line[640];
            size_t len = strcspn(t, "\n"), c = len < sizeof line - 1 ? len : sizeof line - 1, bom = t == old && !strncmp(t, "\xEF\xBB\xBF", 3) ? 3 : 0;
            memcpy(line, t + bom, c - bom);
            line[c - bom] = 0;
            char *s = trim(line);
            Machine m;
            bool sheet = *s && *s != '#' && parseMachine(s, &m);
            if (sheet && changed && !strcmp(m.ex, changed)) { // repetida, solo cuenta la primera
                if (!done) writeMachine(f, machineOf(changed));
                done = true;
            } else if (!sheet || !gone || strcmp(m.ex, gone)) {
                fwrite(t, 1, len, f);
                fputc('\n', f);
            }
            t += len + (t[len] == '\n');
        }
        if (!done && changed) writeMachine(f, machineOf(changed));
        ok = endSave(f, "maquinas.txt");
    }
    free(old);
    strcpy(dataDir, cur);
    return ok;
}
static void loadMachines(char *err, size_t en) {
    char cur[sizeof dataDir];
    strcpy(cur, dataDir);
    strcpy(dataDir, baseDir);
    char *t = readFile("maquinas.txt");
    bool there = t || exists("maquinas.txt");
    strcpy(dataDir, cur);
    parseMachines(t ? t : factoryGear ? factoryGear : DEFAULT_MACHINES, err, en);
    free(t);
    if (!there && !saveMachines(NULL, NULL) && !err[0]) snprintf(err, en, T(TX_NO_SE_PUEDE_ESCRIBIR_EN_LA));
}
bool putMachine(const Machine *in) {
    Machine m = *in, was = {0};
    int i = 0;
    while (i < nMachines && strcmp(machines[i].ex, m.ex)) i++;
    if (i == MAX_MACHINES) return false;
    bool add = i == nMachines;
    if (add) nMachines++; else was = machines[i];
    machines[i] = m;
    if (saveMachines(m.ex, NULL)) return true;
    if (add) nMachines--; else machines[i] = was; // lo que se ve es lo que hay en la SD
    return false;
}
bool dropMachine(const char *ex) {
    const Machine *m = machineOf(ex);
    if (!m) return true;
    int i = m - machines;
    Machine was = *m;
    memmove(&machines[i], &machines[i + 1], (nMachines - i - 1) * sizeof *machines);
    nMachines--;
    if (saveMachines(NULL, was.ex)) return true;
    memmove(&machines[i + 1], &machines[i], (nMachines - i) * sizeof *machines);
    machines[i] = was;
    nMachines++;
    return false;
}
int stackPos(const Machine *m, int w, bool *extra) {
    int pos = 0;
    *extra = false;
    if (!m->n) {
        *extra = m->extra && w > m->extra && w % m->step && (w - m->extra) % m->step == 0;
        return (w - (*extra ? m->extra : 0)) / m->step;
    }
    for (int i = 0; i < m->n; i++) if (m->w[i] <= w) pos = i + 1;
    if (m->extra && (!pos || m->w[pos - 1] != w))
        for (int i = 0; i < m->n; i++) if (m->w[i] + m->extra == w) { *extra = true; pos = i + 1; }
    return pos;
}
int stackSize(const Machine *m, int w) {
    bool x;
    int pos = m->n ? m->n : stackPos(m, w, &x);
    return m->n ? m->n : pos > 20 ? pos : 20;
}
static int listStep(const int *v, int n, int w, int dir) {
    if (dir > 0) { for (int i = 0; i < n; i++) if (v[i] > w) return v[i]; return w; }
    for (int i = n - 1; i >= 0; i--) if (v[i] < w) return v[i];
    return 0;
}
static const int BELLS[] = {400, 600, 800, 1000, 1200, 1400, 1600, 2000, 2400, 2800, 3200, 3600, 4000, 4400, 4800}, PLATES[] = {125, 250, 500, 1000, 1500, 2000, 2500, 3000, 4000, 5000};
static int usualNext(const Exercise *e, int w, int dir) {
    if (e->eq == EQ_DUMBBELL) return 2 * dumbbellStep(w / 2, dir); // de mancuerna en mancuerna, en las dos manos
    if (e->eq == EQ_SINGLE) return dumbbellStep(w, dir);
    if (e->eq == EQ_KETTLE) return listStep(BELLS, sizeof BELLS / sizeof *BELLS, w, dir);
    if (e->eq == EQ_PLATE) return listStep(PLATES, sizeof PLATES / sizeof *PLATES, w, dir);
    const Machine *m = e->eq == EQ_MACHINE ? machineOf(e->name) : NULL;
    int least = barOf(e); // la barra sola
    if (!m) { w += dir * cfg.step; return w < least ? least : w > 99900 ? 99900 : w; }
    int best = -1;
    for (int k = 0; k < (m->extra ? 2 : 1); k++) { // sin y con la pesa extra
        int x = k * m->extra, v = -1;
        if (m->n) {
            for (int i = 0; i < m->n; i++) {
                int c = m->w[i] + x;
                if (dir > 0 ? c > w && (v < 0 || c < v) : c < w && c > v) v = c;
            }
        } else {
            int base = w - x, q = base < 0 ? 0 : base / m->step;
            if (dir > 0) v = (q + 1) * m->step + x;
            else { if (q * m->step == base) q--; v = q > 0 && base > 0 ? q * m->step + x : -1; }
        }
        if (v >= 0 && v <= 99900 && (best < 0 || (dir > 0 ? v < best : v > best))) best = v;
    }
    return best < 0 ? w : best;
}
// ---------- Pesos propios ----------
// pesos.txt: «mancuernas | 11,5 13», «kettlebells | …», «discos | …» y «ejercicio | BA01 | 41». En mancuernas, lo que pesa una.
typedef struct { char key[NAME_LEN]; int n, w[MAX_OWN]; } Own; // key vacia: es de todos los ejercicios de su tipo
enum { NOWN = 3 + MAX_MACHINES };
static const char *const OWN_KEY[3] = {"mancuernas", "kettlebells", "discos"};
static Own own[NOWN]; // las tres primeras, las de tipo
static int nOwn = 3;
OwnFor ownFor(const Exercise *e) {
    return e->eq == EQ_DUMBBELL || e->eq == EQ_SINGLE ? OWN_BELLS : e->eq == EQ_KETTLE ? OWN_KETTLE : e->eq == EQ_PLATE ? OWN_PLATE : e->eq == EQ_MACHINE || e->eq == EQ_PRIME ? OWN_MACHINE : OWN_ONE;
}
static Own *ownOf(const Exercise *e) {
    OwnFor f = ownFor(e);
    if (f <= OWN_PLATE) return &own[f];
    for (int i = 3; i < nOwn; i++) if (!strcmp(own[i].key, e->name) || (e->code[0] && !strcmp(own[i].key, e->code))) return &own[i];
    return NULL;
}
static int ownUnit(const Exercise *e) { return e->eq == EQ_DUMBBELL ? 2 : 1; } // se guarda lo de una
static bool ownAdd(Own *o, int w) { // en su sitio; false si ya estaba o no cabe
    int i = 0;
    while (i < o->n && o->w[i] < w) i++;
    if (o->n == MAX_OWN || (i < o->n && o->w[i] == w)) return false;
    memmove(&o->w[i + 1], &o->w[i], (o->n++ - i) * sizeof *o->w);
    o->w[i] = w;
    return true;
}
static bool parseOwn(char *s, Own *o, int *type) { // cambia s
    char *f[3];
    int k = 0;
    for (char *p = s; p && k < 3; k++) { f[k] = p; p = strchr(p, '|'); if (p) *p++ = 0; }
    *type = -1;
    for (int i = 0; i < 3 && k == 2; i++) if (!strcasecmp(trim(f[0]), OWN_KEY[i])) *type = i;
    if (*type < 0 && (k != 3 || strcasecmp(trim(f[0]), "ejercicio") || !*trim(f[1]))) return false;
    memset(o, 0, sizeof *o);
    if (*type < 0) copyText(o->key, NAME_LEN, trim(f[1]));
    char *save = NULL;
    for (char *t = strtok_r(f[k - 1], " \t\r", &save); t; t = strtok_r(NULL, " \t\r", &save)) {
        int w;
        if (!parseDec(t, &w) || w <= 0 || w > 99900) return false;
        ownAdd(o, w);
    }
    return true;
}
static bool saveOwn(void) { // lo que no se entiende se queda
    char cur[sizeof dataDir], x[16];
    strcpy(cur, dataDir);
    strcpy(dataDir, baseDir);
    char *old = readFile("pesos.txt");
    bool ok = false;
    FILE *f = !old && exists("pesos.txt") ? NULL : beginSave("pesos.txt"); // si esta y no se puede leer, no se pisa
    if (f) {
        if (!old) fputs("# Training Academy 3DS: tus pesos, los que salen con + y - ademas de los de siempre. En mancuernas, lo que pesa una.\n", f);
        for (const char *t = old ? old : ""; *t;) {
            char line[640];
            size_t len = strcspn(t, "\n"), c = len < sizeof line - 1 ? len : sizeof line - 1;
            memcpy(line, t, c);
            line[c] = 0;
            Own o;
            int type;
            char *s = trim(line);
            if (*s == '#' || (*s && !parseOwn(s, &o, &type))) { fwrite(t, 1, len, f); fputc('\n', f); }
            t += len + (t[len] == '\n');
        }
        for (int i = 0; i < nOwn; i++) {
            if (!own[i].n) continue;
            if (i < 3) fprintf(f, "%s |", OWN_KEY[i]); else fprintf(f, "ejercicio | %s |", own[i].key);
            for (int k = 0; k < own[i].n; k++) fprintf(f, " %s", fileW(own[i].w[k], x));
            fputc('\n', f);
        }
        ok = endSave(f, "pesos.txt");
    }
    free(old);
    strcpy(dataDir, cur);
    return ok;
}
static void loadOwn(void) {
    char cur[sizeof dataDir], *save = NULL;
    memset(own, 0, sizeof own);
    nOwn = 3;
    strcpy(cur, dataDir);
    strcpy(dataDir, baseDir);
    char *t = readFile("pesos.txt");
    strcpy(dataDir, cur);
    for (char *l = t ? strtok_r(t, "\n", &save) : NULL; l; l = strtok_r(NULL, "\n", &save)) {
        Own o;
        int type;
        char *s = trim(l);
        if (!strncmp(s, "\xEF\xBB\xBF", 3)) s += 3;
        if (*s == '#' || !*s || !parseOwn(s, &o, &type)) continue;
        Own *to = type >= 0 ? &own[type] : NULL;
        for (int i = 3; i < nOwn && !to; i++) if (!strcmp(own[i].key, o.key)) to = &own[i];
        if (!to) { if (nOwn == NOWN) continue; to = &own[nOwn++]; strcpy(to->key, o.key); }
        for (int i = 0; i < o.n; i++) ownAdd(to, o.w[i]);
    }
    free(t);
}
int ownList(const Exercise *e, int out[MAX_OWN]) {
    const Own *o = ownOf(e);
    for (int i = 0; o && i < o->n; i++) out[i] = o->w[i] * ownUnit(e);
    return o ? o->n : 0;
}
bool ownHas(const Exercise *e, int w) {
    const Own *o = ownOf(e);
    for (int i = 0; o && i < o->n; i++) if (o->w[i] * ownUnit(e) == w) return true;
    return false;
}
OwnResult ownPut(const Exercise *e, int w) {
    Own *o = ownOf(e), was;
    if (w <= 0 || w % ownUnit(e) || ownHas(e, w)) return OWN_OK; // nada que guardar
    if (!o) {
        for (int i = 3; i < nOwn && !o; i++) if (!own[i].n) o = &own[i]; // una que se quedo vacia
        if (!o) { if (nOwn == NOWN) return OWN_FULL; o = &own[nOwn++]; }
        memset(o, 0, sizeof *o);
        copyText(o->key, NAME_LEN, exKey(e));
    }
    was = *o;
    if (!ownAdd(o, w / ownUnit(e))) return OWN_FULL;
    if (saveOwn()) return OWN_OK;
    *o = was;
    return OWN_FAIL;
}
bool ownDrop(const Exercise *e, int w) {
    Own *o = ownOf(e), was;
    if (!o || !ownHas(e, w)) return true;
    was = *o;
    for (int i = 0; i < o->n; i++) if (o->w[i] * ownUnit(e) == w) { memmove(&o->w[i], &o->w[i + 1], (--o->n - i) * sizeof *o->w); break; }
    if (saveOwn()) return true;
    *o = was;
    return false;
}
static bool isIn(const int *v, int n, int w) { for (int i = 0; i < n; i++) if (v[i] == w) return true; return false; }
bool usualWeight(const Exercise *e, int w) {
    if (!w) return true;
    if (ownFor(e) == OWN_BELLS) { if (w % ownUnit(e)) return false; for (int i = 0; i < NDUMB; i++) if (dumbbellAt(i) * ownUnit(e) == w) return true; return false; }
    if (e->eq == EQ_KETTLE) return isIn(BELLS, sizeof BELLS / sizeof *BELLS, w);
    if (e->eq == EQ_PLATE) return isIn(PLATES, sizeof PLATES / sizeof *PLATES, w);
    const Machine *m = e->eq == EQ_MACHINE ? machineOf(e->name) : NULL;
    if (!m) return w >= barOf(e) && (w - barOf(e)) % cfg.step == 0;
    if (m->n) return isIn(m->w, m->n, w) || (m->extra && isIn(m->w, m->n, w - m->extra));
    return w % m->step == 0 || (m->extra && w > m->extra && (w - m->extra) % m->step == 0);
}
int nextWeight(const Exercise *e, int w, int dir) {
    int v, list[MAX_OWN], n = ownList(e, list);
    if (n && ownFor(e) >= OWN_ONE && !(e->eq == EQ_MACHINE && machineOf(e->name)) && isIn(list, n, w) && !usualWeight(e, w)) { // de uno propio se vuelve a los de siempre, no se arrastra su pico
        int least = barOf(e), q = w > least ? (w - least) / cfg.step : 0;
        v = w < least ? (dir > 0 ? least : w) : least + (dir > 0 ? q + 1 : q) * cfg.step;
        if (v > 99900) v = w;
    } else v = usualNext(e, w, dir);
    for (int i = 0; i < n; i++) if (dir > 0 ? list[i] > w && (v <= w || list[i] < v) : list[i] < w && (v >= w || list[i] > v)) v = list[i];
    return v;
}

// ---------- Discos de cada serie ----------
int loadBars(const Exercise *e) {
    if (e->eq == EQ_PRIME) return 3;
    if (e->eq == EQ_BAR) return 1;
    const Machine *m = e->eq == EQ_MACHINE ? machineOf(e->name) : NULL;
    return m && m->kind == LOAD_DISCS ? m->bars : 0;
}
static int perSide(const Exercise *e, int w) { // lo que hay que cargar en cada lado
    if (e->eq == EQ_BAR) return w > barOf(e) ? (w - barOf(e)) / 2 : 0;
    const Machine *m = machineOf(e->name);
    return e->eq == EQ_PRIME || (m && m->side) ? w : w / 2;
}
int loadWeight(const Exercise *e, const Pins *p) {
    int t = pinsTotal(p);
    if (e->eq == EQ_BAR) return barOf(e) + 2 * t;
    const Machine *m = machineOf(e->name);
    return e->eq == EQ_PRIME || (m && m->side) ? t : 2 * t;
}
bool loadFits(const Exercise *e, int w, const Pins *p) {
    int rest = perSide(e, w) - pinsTotal(p), bars = loadBars(e);
    for (int b = bars; b < 3; b++) if (pinTotal(p, b)) return false; // discos en una barra que ya no tiene
    return rest >= 0 && rest < DISC[NDISC - 1];
}
int barRoom(const Exercise *e, int bar) { return loadBars(e) == 2 && bar ? 7 : 8; } // la de arriba es mas corta
static int discsOn(const Pins *p, int bar) { int n = 0; for (int i = 0; i < NDISC; i++) n += p->n[bar][i]; return n; }
enum { STEPS = 7 }; // discos que se mueven como mucho, sin contar los de 25
typedef struct { int have[NDISC], d[NDISC], best[NDISC], bestN, max; } Moves;
// Prueba a poner o quitar 0, 1, 2... discos de cada clase, y deja una rama en cuanto ya no puede ganar a la mejor.
static void tryDiscs(Moves *m, int i, int rest, int n) { // max: los que caben en total
    if (n + 63 * ((abs(rest) + DISC[0] - 1) / DISC[0]) >= m->bestN) return;
    if (!i) {
        int d = m->d[0] = rest / DISC[0], cost = n + 64 * abs(d) + d, all = 0; // a igualdad, menos discos puestos
        for (int k = 0; k < NDISC; k++) all += m->have[k] + m->d[k];
        if (rest % DISC[0] || m->have[0] + d < 0 || all > m->max || cost >= m->bestN) return;
        m->bestN = cost;
        memcpy(m->best, m->d, sizeof m->d);
        return;
    }
    for (int k = 0; k <= m->max && n + 63 * k < m->bestN && n + 64 * k <= 64 * STEPS; k++)
        for (int s = -1; s <= (k ? 1 : -1); s += 2) {
            int d = m->d[i] = s * k;
            if (m->have[i] + d >= 0 && m->have[i] + d <= m->max) tryDiscs(m, i - 1, rest - d * DISC[i], n + 64 * k + d);
        }
}
void moveLoad(const Exercise *e, int w, Pins *p) {
    int bars = loadBars(e);
    if (!bars) return;
    Moves m = {.bestN = 1 << 30};
    for (int b = 0; b < bars; b++) m.max += barRoom(e, b);
    for (int b = bars; b < 3; b++) memset(p->n[b], 0, sizeof p->n[b]);
    for (int b = 0; b < bars; b++) for (int i = 0; i < NDISC; i++) m.have[i] += p->n[b][i];
    const int unit = DISC[NDISC - 1];
    int need = perSide(e, w) / unit - pinsTotal(p) / unit;
    if (!need) return;
    tryDiscs(&m, NDISC - 1, need * unit, 0);
    if (m.bestN == 1 << 30) { // no hay manera moviendo discos: se empieza de cero, y si ni asi cabe, lo que quepa
        memset(p, 0, sizeof *p);
        platesPerSide(perSide(e, w), m.best);
    }
    for (int i = 0; i < NDISC; i++) // primero se quita, para hacer sitio
        for (int b = bars - 1; b >= 0; b--) while (m.best[i] < 0 && p->n[b][i]) { p->n[b][i]--; m.best[i]++; }
    for (int i = 0; i < NDISC; i++)
        for (int b = 0; b < bars; b++) while (m.best[i] > 0 && discsOn(p, b) < barRoom(e, b)) { p->n[b][i]++; m.best[i]--; }
}
int barOf(const Exercise *e) { return e->eq != EQ_BAR ? 0 : e->bar ? e->barW : cfg.bar; }
Exercise withBar(const Exercise *e, int w) {
    Exercise x = *e;
    x.bar = BAR_OFF;
    x.barW = w;
    return x;
}
BarKind barGuess(const Exercise *e) {
    static const struct { const char *has; BarKind kind; } G[] = {{"hexagonal", BAR_HEX}, {"trap", BAR_HEX}, {"multipower", BAR_SMITH}, {"smith", BAR_SMITH}, {"guiad", BAR_SMITH}, {"predicador", BAR_EZ}, {"curl", BAR_EZ}, {"barra z", BAR_EZ}, {"francés", BAR_EZ}};
    char low[NAME_LEN];
    strcpy(low, e->name);
    for (char *p = low; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
    for (size_t i = 0; i < sizeof G / sizeof *G; i++) if (strstr(low, G[i].has)) return G[i].kind;
    return BAR_OLYMPIC;
}
const SetRec *barAsk(const Exercise *e) {
    if (e->eq != EQ_BAR || !strcmp(exKey(e), "Curl predicador con barra")) return NULL; // sus kilos ya la llevan
    int id = knownId(exKey(e), NULL);
    for (int i = id < 0 ? -1 : nSets - 1; i >= 0; i--) if (exId[i] == id && !sets[i].bar && sets[i].w) return &sets[i];
    return NULL;
}
bool barChoose(Exercise *in, BarKind kind, int w, bool had) {
    char key[NAME_LEN];
    strcpy(key, exKey(in));
    if (kind == BAR_OFF) w = 0;
    bool any = false, ok = true;
    int id = knownId(key, NULL);
    for (int i = 0; i < nSets && id >= 0 && w; i++) {
        if (exId[i] != id || sets[i].bar || !sets[i].w) continue;
        if (!had) sets[i].w += w;
        sets[i].bar = w;
        any = true;
    }
    if (any) { // primero las series: si se corta aqui, al volver a elegir ya no hay ninguna sin barra
        dataVer++;
        dataTouched(0);
        ok = rewriteSets();
    }
    for (int r = 0; r < nRoutines; r++)
        for (int i = 0; i < routines[r].n; i++) {
            Exercise *e = &routines[r].ex[i];
            if (strcmp(exKey(e), key)) continue;
            for (int k = 0; k < e->nPlan && !had; k++) e->planW[k] += w;
            e->bar = kind;
            e->barW = w;
        }
    bool plans = false;
    for (int d = 0; d < nPlans; d++) {
        int i = exIn(&dayPlan[d].r, key);
        if (i < 0) continue;
        Exercise *e = &dayPlan[d].r.ex[i];
        for (int k = 0; k < e->nPlan && !had; k++) e->planW[k] += w;
        e->bar = kind;
        e->barW = w;
        plans = true;
    }
    if (plans) ok &= savePlans();
    return saveRoutines(key) && ok;
}
void fixLoad(const Exercise *in, SetRec *r) {
    Exercise own = withBar(in, r->bar); // la que llevaba esa serie, aunque ahora se use otra
    const Exercise *e = in->eq == EQ_BAR ? &own : in;
    if (!loadBars(e) || e->eq == EQ_PRIME || loadFits(e, r->w, &r->pins)) return;
    memset(&r->pins, 0, sizeof r->pins);
    moveLoad(e, r->w, &r->pins);
}
void normalSplit(Pins *p) { // si 75/25 justo no cabe en los pines, el reparto mas parecido que quepa
    const int unit = DISC[NDISC - 1], room = 8;
    int all = pinsTotal(p) / unit, ideal = (3 * all + 2) / 4;
    for (int k = 0; k <= 2 * all; k++) {
        int mid = ideal + (k & 1 ? -(k + 1) / 2 : k / 2), n[2][NDISC];
        if (mid < 0 || mid > all) continue;
        platesPerSide((all - mid) * unit, n[0]);
        platesPerSide(mid * unit, n[1]);
        Pins q = {0};
        for (int b = 0; b < 2; b++) for (int i = 0; i < NDISC; i++) q.n[b][i] = n[b][i];
        if (discsOn(&q, 0) > room || discsOn(&q, 1) > room) continue;
        *p = q;
        return;
    }
}

// ---------- Inicio ----------
static void makeDirs(char *dir) {
    for (char *p = strchr(dir, '/'); p && (p = strchr(p + 1, '/'));) {
        *p = 0;
        mkdir(dir, 0777);
        *p = '/';
    }
    mkdir(dir, 0777);
}
bool saveSettings(void) {
    FILE *f = beginSave("ajustes.txt");
    if (!f) return false;
    fprintf(f, "paso=%d\nbarra=%d\nmusica=%d\nefectos=%d\ndescanso=%d\n", cfg.step, cfg.bar, cfg.music, cfg.sfx, cfg.rest);
    if (cfg.lang >= 0) fprintf(f, "idioma=%s\n", cfg.lang == EN ? "en" : "es");
    if (cfg.given) fputs("rutina ofrecida=1\n", f);
    if (cfg.tuned) fputs("bloques ofrecidos=1\n", f);
    if (cfg.theme[0]) fprintf(f, "tema=%s\n", cfg.theme);
    return endSave(f, "ajustes.txt");
}
// Si en rutina.txt se cambia el nombre de un entreno, lo guardado con el nombre viejo pasa al nuevo.
// Se reconoce por los ejercicios: al menos dos, y tres de cada cinco, tienen que estar en el nuevo.
// Un entreno sustituido por otro distinto se queda con su nombre. En series.csv no se cambia nada.
static void finishRenames(void) {
    if (!planMine || dataLost) return;
    for (int m = 0; m < moves.nWas; m++) {
        const char *was = moves.was[m][0], *now = moves.was[m][1];
        if (routineIndex(was) >= 0) continue;
        for (int i = 0; i < nSets; i++) if (!strcmp(sets[i].routine, was)) { strcpy(sets[i].routine, now); setsDirty = true; }
        for (int i = 0; i < nTimes; i++) if (!strcmp(times[i].routine, was)) { strcpy(times[i].routine, now); timesDirty = true; }
        if (renameDiary(was, now)) diaryDirty = true;
        for (int i = 0; i < nBlocks; i++) if (!strcmp(blocks[i].routine, was)) { strcpy(blocks[i].routine, now); blocksDirty = true; }
    }
}
static void adoptRenamed(void) {
    enum { OLD = 64 };
    static char seen[OLD][NAME_LEN], ex[OLD][NAME_LEN];
    int n = 0;
    for (int i = 0; i < nSets && n < OLD; i++) {
        bool known = routineIndex(sets[i].routine) >= 0 || isGone(&moves, sets[i].routine);
        for (int k = 0; k < n && !known; k++) known = !strcmp(seen[k], sets[i].routine);
        if (!known) strcpy(seen[n++], sets[i].routine);
    }
    for (int k = 0; k < n; k++) {
        int ne = 0, last = 0, best = -1, most = 0;
        for (int i = 0; i < nSets; i++) {
            if (strcmp(sets[i].routine, seen[k])) continue;
            last = sets[i].day;
            bool dup = false;
            for (int j = 0; j < ne && !dup; j++) dup = !strcmp(ex[j], sets[i].ex);
            if (!dup && ne < OLD) strcpy(ex[ne++], sets[i].ex);
        }
        for (int r = 0; r < nRoutines; r++) {
            int hits = 0;
            for (int j = 0; j < ne; j++) for (int e = 0; e < routines[r].n; e++) if (!strcmp(ex[j], exKey(&routines[r].ex[e]))) { hits++; break; }
            bool together = false; // si se hacian los dos a la vez, no es el mismo con otro nombre
            for (int i = 0; i < nSets && sets[i].day <= last && !together; i++) together = !strcmp(sets[i].routine, routines[r].name);
            if (together || hits < 2 || hits * 5 < ne * 3 || hits < most) continue;
            best = hits == most ? -1 : r; // empate: no se sabe cual es
            most = hits;
        }
        if (best < 0) continue;
        adopted = true;
        for (int i = 0; i < nSets; i++) if (!strcmp(sets[i].routine, seen[k])) strcpy(sets[i].routine, routines[best].name);
        for (int i = 0; i < nTimes; i++) if (!strcmp(times[i].routine, seen[k])) strcpy(times[i].routine, routines[best].name);
        renameDiary(seen[k], routines[best].name);
        for (int i = 0; i < nBlocks; i++) if (!strcmp(blocks[i].routine, seen[k])) strcpy(blocks[i].routine, routines[best].name);
    }
}
static bool saveFormat(void) {
    FILE *f = beginSave("datos.txt");
    if (!f) return false;
    fprintf(f, "formato=%d\n", FORMAT);
    if (!endSave(f, "datos.txt")) return false;
    dataFormat = FORMAT;
    return true;
}
// Pasa los datos de antes al formato de ahora, con una copia ya hecha. Cada archivo dice por si mismo si esta cambiado:
// si se corta en cualquier punto, al abrir se sigue y nada se dobla dos veces.
static void upgradeData(bool mine, char *err, size_t en) {
    char gone[NAME_LEN] = "";
    bool spanish = false, doubled = false, first = dataFormat < FORMAT, plan = planOld, changed = upgradeSets(gone, sizeof gone, &doubled);
    if (dataLost || !mine) return;
    if (first || plan) {
        const char *sub = strcmp(dataDir, baseDir) ? dataDir + strlen(baseDir) + 1 : "";
        bool any = exists("series.csv") || exists("diario.csv") || exists("tiempos.csv") || exists("extras.csv") || plan;
        if (first && any && cfg.lang < 0) { cfg.lang = lang = ES; spanish = true; } // quien ya la usaba la tenia en español, tenga la consola como la tenga
        if (any && !copyBefore(sub)) { // sin copia no se toca: en memoria ya vale, y al abrir se vuelve a intentar
            if (!err[0]) snprintf(err, en, "%s", T(TX_COPIA_SIN_SITIO));
            setsDirty = false; // y se puede abrir otro perfil: en la SD no falta nada
            return;
        }
        bool ok = !exists("series.csv") || rewriteSets();
        if (ok && plan) ok = saveRoutines(NULL);
        if (ok && spanish) ok = saveSettings();
        if (ok && first) saveFormat();
        if (!ok) {
            setsDirty = false;
            if (!err[0]) snprintf(err, en, "%s", T(TX_COPIA_SIN_SITIO));
            return;
        }
    } else if (changed) setsDirty = true;
    int n = 0;
    if (doubled) snprintf(loadNote[n++], sizeof *loadNote, "%s", T(TX_MANCUERNAS_AVISO_TOTAL));
    if (first && *gone) snprintf(loadNote[n], sizeof *loadNote, T(TX_MANCUERNAS_SIN_CAMBIAR), gone);
}
bool acceptLost(void) { // los kilos se dan por buenos tal como estan, y las columnas vuelven
    if (!rewriteSets()) return false;
    dataLost = false;
    return true;
}
bool loadAll(char *err, size_t en) {
    err[0] = 0;
    nSets = nDiary = nTimes = nKnown = 0;
    dataVer++;
    dataTouched(0);
    lateDay = -1;
    nBlocks = nExtras = 0;
    extrasDirty = extrasLoose = extrasLate = blocksDirty = blocksLoose = setsDirty = diaryDirty = timesDirty = setsLoose = diaryLoose = timesLoose = adopted = false;
    badLines = badFiles = 0;
    badCopy[0] = 0;
    memset(uncopied, 0, sizeof uncopied); // era del perfil anterior; si este no tiene archivo, nadie mas lo quita
    cfg = CFG0;
    dataLost = planOld = false;
    loadNote[0][0] = loadNote[1][0] = 0;
    char *t = readFile("datos.txt"), perr[96];
    dataFormat = 1;
    if (t) for (const char *p = t; *p;) { char line[64], *s = nextLine(&p, line, sizeof line); if (!strncmp(s, "formato=", 8)) dataFormat = atoi(s + 8); }
    free(t);
    if (dataFormat > FORMAT) { snprintf(err, en, "%s", T(TX_COPIA_MAS_NUEVA)); return false; }
    makeDirs(dataDir);
    loadModel();
    t = readFile("rutina.txt");
    bool fresh = !t && !exists("rutina.txt");
    if (fresh) { // un perfil nuevo empieza con la rutina del primero
        char *first = NULL, cur[sizeof dataDir];
        if (strcmp(dataDir, baseDir)) {
            strcpy(cur, dataDir);
            strcpy(dataDir, baseDir);
            first = readFile("rutina.txt");
            strcpy(dataDir, cur);
        }
        FILE *f = beginSave("rutina.txt");
        if (!f) snprintf(err, en, T(TX_NO_SE_PUEDE_ESCRIBIR_EN_LA));
        else {
            char *set = readFile("ajustes.txt"); // las de ejemplo, en el idioma que tenga elegido
            Lang was = lang;
            if (set && strstr(set, "idioma=es")) lang = ES; else if (set && strstr(set, "idioma=en")) lang = EN;
            fputs(first ? first : defaultRoutine(), f);
            lang = was;
            free(set);
            if (!endSave(f, "rutina.txt")) snprintf(err, en, T(TX_NO_SE_PUEDE_ESCRIBIR_EN_LA));
        }
        free(first);
    }
    if (!t) t = readFile("rutina.txt");
    bool mine = true; // si no se entiende la suya, no se sabe que ejercicios son de mancuernas: no se cambia nada en la SD
    if (!t || !parseRoutines(t, perr, sizeof perr)) {
        if (t) snprintf(err, en, T(TX_USO_LA_DE_SERIE), perr);
        parseRoutines(defaultRoutine(), perr, sizeof perr);
        mine = false;
    }
    planMine = mine;
    memset(&moves, 0, sizeof moves);
    if (t && mine) for (const char *p = t; *p;) { char line[640]; moveLine(nextLine(&p, line, sizeof line), &moves); }
    loadPlans();
    free(t);
    t = readFile("ajustes.txt");
    if (t) {
        Settings c = CFG0; // los archivos de antes no traen todo
        int *const v[] = {&c.step, &c.bar, &c.music, &c.sfx, &c.rest};
        static const char *const K[] = {"paso=", "barra=", "musica=", "efectos=", "descanso="};
        char line[64];
        for (const char *p = t; *p;) {
            char *s = nextLine(&p, line, sizeof line);
            for (int i = 0; i < 5; i++) if (!strncmp(s, K[i], strlen(K[i]))) *v[i] = atoi(s + strlen(K[i]));
            if (!strncmp(s, "rutina ofrecida=", 16)) c.given = atoi(s + 16) != 0;
            if (!strncmp(s, "bloques ofrecidos=", 18)) c.tuned = atoi(s + 18) != 0;
            if (!strncmp(s, "tema=", 5)) strncpy(c.theme, s + 5, sizeof c.theme - 1);
            if (!strncmp(s, "idioma=", 7)) c.lang = !strcmp(s + 7, "en") ? EN : !strcmp(s + 7, "es") ? ES : -1;
        }
        if (c.step < 50 || c.step > 2000) c.step = 250;
        if (c.bar < 0 || c.bar > 5000) c.bar = 0;
        if (c.music < 0 || c.music > 100) c.music = 75;
        if (c.sfx < 0 || c.sfx > 100) c.sfx = 75;
        if (c.rest < 15 || c.rest > 600) c.rest = 90;
        cfg = c;
        free(t);
    }
    if (fresh && strcmp(dataDir, baseDir)) { cfg.given = 1; saveSettings(); } // un perfil nuevo empieza con las que haya, sin preguntarle
    lang = cfg.lang < 0 ? systemLang : cfg.lang;
    // Un archivo que existe pero no se lee no se debe pisar luego: se avisa y se para.
    if (!loadSets() && exists("series.csv")) { snprintf(err, en, T(TX_NO_SE_PUEDE_LEER_SERIES_CSV)); return false; }
    if (!loadDiary() && exists("diario.csv")) { snprintf(err, en, T(TX_NO_SE_PUEDE_LEER_DIARIO_CSV)); return false; }
    if (!loadTimes() && exists("tiempos.csv")) { snprintf(err, en, T(TX_NO_SE_PUEDE_LEER_TIEMPOS_CSV)); return false; }
    if (!loadBlocks() && exists("bloques.csv")) { snprintf(err, en, T(TX_NO_SE_PUEDE_LEER_BLOQUES_CSV)); return false; }
    if (!loadExtras() && exists("extras.csv")) { snprintf(err, en, T(TX_NO_SE_PUEDE_LEER_EXTRAS_CSV)); return false; }
    if (badLines) { // manda sobre los demas avisos: este solo sale una vez
        char what[24];
        if (badFiles == 1) snprintf(what, sizeof what, "%s", badName); else snprintf(what, sizeof what, T(TX_ARCHIVOS), badFiles);
        if (*badCopy) snprintf(err, en, TN(TX_SIN_ENTENDER_COPIA, badLines), badLines, badCopy); // el nombre de la copia ya dice el archivo, y asi cabe
        else snprintf(err, en, TN(TX_SIN_ENTENDER, badLines), badLines, what);
    }
    upgradeData(mine, err, en);
    finishRenames();
    adoptRenamed();
    return true;
}

// ---------- Perfiles ----------
static void profileDir(int id, char *b, size_t n) {
    if (id == 1) snprintf(b, n, "%s", baseDir);
    else snprintf(b, n, "%s/perfil%d", baseDir, id);
}
char *profileText(int i, const char *name) {
    char mine[sizeof dataDir];
    strcpy(mine, dataDir);
    profileDir(profiles[i].id, dataDir, sizeof dataDir);
    char *t = readFile(name);
    strcpy(dataDir, mine);
    return t;
}
static void profilesText(char *b, size_t n) {
    int k = snprintf(b, n, "activo;%d\n", nProfiles ? profiles[active].id : 1);
    for (int i = 0; i < nProfiles; i++) k += snprintf(b + k, n - k, "%d;%s\n", profiles[i].id, profiles[i].name);
}
static bool saveProfiles(void) {
    char cur[sizeof dataDir];
    strcpy(cur, dataDir);
    strcpy(dataDir, baseDir);
    makeDirs(dataDir);
    FILE *f = beginSave("perfiles.txt");
    bool ok = f != NULL;
    if (f) {
        char b[1024];
        profilesText(b, sizeof b);
        fputs(b, f);
        ok = endSave(f, "perfiles.txt");
    }
    strcpy(dataDir, cur);
    return ok;
}
static void profileName(char *dst, const char *src) {
    char b[NAME_LEN];
    copyText(b, sizeof b, src);
    strcpy(dst, trim(b));
}
bool flushData(void) {
    bool ok = true;
    if (setsDirty) ok = rewriteSets();
    diaryFlush();
    if (diaryDirty) ok = saveDiary() && ok;
    if (timesDirty) ok = saveTimes() && ok;
    if (blocksDirty) ok = saveBlocks() && ok;
    extrasFlush();
    if (extrasDirty) ok = saveExtras() && ok;
    return ok;
}
bool tidyData(void) {
    bool ok = flushData();
    if (setsLoose) ok = rewriteSets() && ok;
    if (diaryLoose) ok = saveDiary() && ok;
    if (timesLoose) ok = saveTimes() && ok;
    if (blocksLoose) ok = saveBlocks() && ok;
    if (extrasLoose) ok = saveExtras() && ok;
    return ok;
}
void tidyProfiles(void) {
    if (!tidyData()) return;
    for (int i = 0; i < nProfiles; i++) {
        char err[160];
        if (i == active || !looseIn[profiles[i].id]) continue;
        profileDir(profiles[i].id, dataDir, sizeof dataDir);
        if (loadAll(err, sizeof err)) tidyData();
    }
}
bool loadProfiles(const char *first, char *err, size_t en) {
    nProfiles = active = 0;
    strcpy(dataDir, baseDir);
    char *t = readFile("perfiles.txt"), *save = NULL, was[1024] = "", b[1024];
    if (t) snprintf(was, sizeof was, "%.1023s", t);
    int want = 1;
    if (t)
        for (char *l = strtok_r(t, "\n", &save); l; l = strtok_r(NULL, "\n", &save)) {
            char *f[2];
            if (splitSemi(l, f, 2) < 2) continue;
            if (!strcmp(f[0], "activo")) { want = atoi(f[1]); continue; }
            int id = atoi(f[0]);
            bool dup = false;
            for (int i = 0; i < nProfiles; i++) dup |= profiles[i].id == id;
            if (id < 1 || id > 99 || dup || nProfiles == MAX_PROFILES || !*f[1]) continue;
            profiles[nProfiles].id = id;
            profileName(profiles[nProfiles++].name, f[1]);
        }
    free(t);
    if (!nProfiles) {
        profiles[0].id = 1;
        profileName(profiles[0].name, first && *first ? first : T(TX_PERFIL_1));
        nProfiles = 1;
    }
    for (int i = 0; i < nProfiles; i++) if (profiles[i].id == want) active = i;
    profileDir(profiles[active].id, dataDir, sizeof dataDir);
    if (!loadAll(err, en)) return false;
    loadMachines(err, en);
    loadOwn();
    profilesText(b, sizeof b); // al arrancar se escribe solo si ha cambiado algo: en la SD cuesta
    if (strcmp(b, was) && !saveProfiles() && !err[0]) snprintf(err, en, T(TX_NO_SE_PUEDE_ESCRIBIR_EN_LA));
    return true;
}
bool openProfile(int i, char *err, size_t en) {
    err[0] = 0;
    if (i == active) return true;
    if (!flushData()) { snprintf(err, en, T(TX_HAY_DATOS_SIN_GUARDAR_REVISA)); return false; }
    int old = active;
    looseIn[profiles[old].id] = setsLoose || diaryLoose || timesLoose || blocksLoose || extrasLoose;
    active = i;
    profileDir(profiles[i].id, dataDir, sizeof dataDir);
    if (!loadAll(err, en)) {
        char ignore[8];
        active = old;
        profileDir(profiles[old].id, dataDir, sizeof dataDir);
        loadAll(ignore, sizeof ignore);
        return false;
    }
    saveProfiles();
    return true;
}
bool addProfile(const char *name) {
    if (nProfiles == MAX_PROFILES) return false;
    Person p = {0};
    profileName(p.name, name);
    if (!p.name[0]) return false;
    for (int id = 1; id < 100 && !p.id; id++) { // no reutiliza la carpeta de un perfil quitado
        bool used = false;
        for (int i = 0; i < nProfiles; i++) used |= profiles[i].id == id;
        char d[sizeof dataDir];
        profileDir(id, d, sizeof d);
        if (!used && access(d, F_OK) != 0) p.id = id;
    }
    if (!p.id) return false;
    profiles[nProfiles++] = p;
    if (saveProfiles()) return true;
    nProfiles--;
    return false;
}
bool renameProfile(int i, const char *name) {
    char old[NAME_LEN], b[NAME_LEN];
    profileName(b, name);
    if (!b[0]) return false;
    strcpy(old, profiles[i].name);
    strcpy(profiles[i].name, b);
    if (saveProfiles()) return true;
    strcpy(profiles[i].name, old);
    return false;
}
bool removeProfile(int i) {
    if (nProfiles < 2 || i == active) return false;
    Person p[MAX_PROFILES];
    int n = nProfiles, a = active;
    memcpy(p, profiles, sizeof p);
    memmove(&profiles[i], &profiles[i + 1], (n - i - 1) * sizeof *profiles);
    nProfiles--;
    if (active > i) active--;
    if (saveProfiles()) return true;
    memcpy(profiles, p, sizeof p);
    nProfiles = n;
    active = a;
    return false;
}

// ---------- El historial que viene dentro ----------
#define HISTORY "historial.txt" // en la carpeta del perfil: ya ha entrado
int historyOwner(const char *t) {
    char who[NAME_LEN];
    if (strncmp(t, "perfil;", 7)) return 0;
    snprintf(who, sizeof who, "%.*s", (int)strcspn(t + 7, "\r\n"), t + 7);
    for (int i = 0; i < nProfiles; i++) if (!strcasecmp(profiles[i].name, who)) return i;
    return 0;
}
bool historyDue(int i) {
    char *t = profileText(i, HISTORY);
    free(t);
    return !t;
}
static bool insertTime(const Session *s) { // por orden; el que esta en marcha sigue el ultimo
    if (!pushTime(s)) return false;
    int i = nTimes - 1;
    for (; i > 0 && (times[i - 1].secs < 0 || times[i - 1].day > s->day || (times[i - 1].day == s->day && times[i - 1].start > s->start)); i--) times[i] = times[i - 1];
    times[i] = *s;
    return true;
}
int addHistory(const char *t) {
    enum { SEEN = 48 };
    static char seen[SEEN][NAME_LEN]; // lo que ya habia ese dia en la consola: eso manda
    if (dataFormat != FORMAT || dataLost || !planMine) return -1;
    char line[256], *f[9], b[64];
    int added = 0, nSeen = 0, day = -1;
    bool counted = false, ok = true;
    Session s = {0};
    while (*t && ok) {
        char *l = nextLine(&t, line, sizeof line);
        int n = splitSemi(l, f, 9);
        if (n == 5 && !strcmp(f[0], "T")) {
            s = (Session){0};
            ok = parseDate(f[1], &s.day) && copyText(s.routine, NAME_LEN, f[2]) && parseClock(f[3], &s.start) && parseWhole(f[4], &s.secs);
            if (!ok) break;
            s.last = s.secs;
            counted = false;
            if (s.day != day) {
                day = s.day;
                nSeen = 0;
                for (int i = firstOf(day); i < nSets && sets[i].day == day && nSeen < SEEN; i++) {
                    bool dup = false;
                    for (int k = 0; k < nSeen && !dup; k++) dup = !strcmp(seen[k], setKey(&sets[i]));
                    if (!dup) strcpy(seen[nSeen++], setKey(&sets[i]));
                }
            }
            bool had = false; // el mismo rato, apuntado tambien en la consola
            for (int i = 0; i < nTimes && !had; i++) {
                int end = times[i].start + (times[i].secs < 0 ? times[i].last : times[i].secs);
                had = times[i].day == day && (!strcmp(times[i].routine, s.routine) || (times[i].start < s.start + s.secs && s.start < end));
            }
            if (!had) ok = insertTime(&s);
        } else if (n == 9 && !strcmp(f[0], "S") && day >= 0) {
            SetRec r = {.day = day, .rir = 2};
            strcpy(r.routine, s.routine);
            ok = copyText(r.ex, NAME_LEN, f[1]) && parseWhole(f[4], &r.set) && parseDec(f[5], &r.w) && parseWhole(f[6], &r.reps) && parseWhole(f[7], &r.secs) && parseWhole(f[8], &r.hands);
            if (!ok) break;
            r.hands++;
            bool had = false;
            for (int k = 0; k < nSeen && !had; k++) had = !strcmp(seen[k], r.ex) || !strcmp(seen[k], f[2]) || !strcmp(seen[k], f[3]);
            if (had) continue;
            if (isCode(f[2])) strcpy(r.code, f[2]);
            else if (isCode(f[3]) && !findExercise(r.ex) && (findExercise(f[3]) || knownId(f[3], NULL) >= 0)) strcpy(r.code, f[3]); // en esta consola va con su codigo
            ok = pushSet(&r);
            if (!counted) { added++; counted = true; }
        }
    }
    // Primero los tiempos: si se corta aqui, la proxima vez las series aun faltan y entran, y los tiempos no se repiten.
    finishRenames();
    if (!ok || !saveTimes() || !rewriteSets()) return -1;
    adoptRenamed();
    dataVer++;
    dataTouched(0);
    snprintf(b, sizeof b, "entrenos=%d\n", added);
    return dataSave(HISTORY, b) ? added : -1;
}
