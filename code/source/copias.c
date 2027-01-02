#include "copias.h"
#include "core.h"
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

char copyDir[96] = "sdmc:/Training Academy", copyOld[96] = "sdmc:/Big Training Academy";
static int nowDay, nowMins;
static bool touched, checked;
enum { NAME = 96, FILES = 400, PATH = 320, BIG = 32 << 20 };

void copyClock(int day, int mins) { nowDay = day; nowMins = mins; }
void copyTouch(void) { touched = true; }

// ---------- Archivos ----------
static bool ends(const char *s, const char *e) { size_t n = strlen(s), k = strlen(e); return n >= k && !strcasecmp(s + n - k, e); }
static bool there(const char *p) { return access(p, F_OK) == 0; }
static uint8_t *slurp(const char *p, long *n) {
    FILE *f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    rewind(f);
    uint8_t *b = *n < 0 || *n > BIG ? NULL : malloc(*n + 1);
    if (b && fread(b, 1, *n, f) != (size_t)*n) { free(b); b = NULL; }
    if (b) b[*n] = 0;
    fclose(f);
    return b;
}
static bool closeOk(FILE *f) {
    bool ok = !fflush(f) && !ferror(f) && !fsync(fileno(f));
    return !fclose(f) && ok;
}
static bool put(const char *p, const void *b, size_t n) {
    FILE *f = fopen(p, "wb");
    if (!f) return false;
    bool ok = fwrite(b, 1, n, f) == n;
    return closeOk(f) && ok;
}
static bool swap(const char *from, const char *to) { // en la consola, rename no pisa
    if (there(to) && remove(to)) return false;
    return !rename(from, to);
}
// Los archivos de datos de todos los perfiles, con su ruta desde la carpeta de la app. Todo menos lo que no son datos,
// asi lo que se guarde en el futuro entra solo.
typedef struct { int n; bool all; char (*name)[NAME]; long *size; } List;
static bool isData(const char *n) {
    static const char *const NO[] = {".bak", ".tmp", ".zip", ".3dsx", ".cia", ".3ds", ".smdh"};
    if (*n == '.' || !strcasecmp(n, "copia.txt")) return false;
    for (size_t i = 0; i < sizeof NO / sizeof *NO; i++) if (ends(n, NO[i])) return false;
    return true;
}
static void walk(List *l, const char *sub) {
    char p[PATH];
    snprintf(p, sizeof p, "%s%s%s", baseDir, *sub ? "/" : "", sub);
    DIR *d = opendir(p);
    if (!d) { if (*sub || there(p)) l->all = false; return; }
    for (struct dirent *e; (e = readdir(d));) {
        struct stat st;
        char n[NAME];
        if (!isData(e->d_name)) continue;
        if (snprintf(n, sizeof n, "%s%s%s", sub, *sub ? "/" : "", e->d_name) >= (int)sizeof n) { l->all = false; continue; }
        snprintf(p, sizeof p, "%s/%s", baseDir, n);
        if (stat(p, &st)) { l->all = false; continue; }
        if (S_ISDIR(st.st_mode)) { if (!*sub && strcasecmp(n, "copias") && strcasecmp(n, "recuperar")) walk(l, n); continue; }
        if (l->n == FILES) { l->all = false; break; }
        strcpy(l->name[l->n], n);
        l->size[l->n++] = st.st_size;
    }
    closedir(d);
}
static bool listData(List *l) { // false: algo no se ha podido mirar, y la copia no estaria entera
    *l = (List){.all = true, .name = malloc(FILES * NAME), .size = malloc(FILES * sizeof(long))};
    if (!l->name || !l->size) return false;
    walk(l, "");
    return l->all;
}
static void dropList(List *l) { free(l->name); free(l->size); }

// ---------- .zip ----------
static uint32_t crcOf(const uint8_t *b, size_t n) {
    static uint32_t t[256];
    if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1; t[i] = c; }
    uint32_t c = ~0u;
    while (n--) c = c >> 8 ^ t[(c ^ *b++) & 255];
    return ~c;
}
static void w16(uint8_t **p, unsigned v) { *(*p)++ = v; *(*p)++ = v >> 8; }
static void w32(uint8_t **p, uint32_t v) { w16(p, v & 0xFFFF); w16(p, v >> 16); }
static unsigned r16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t r32(const uint8_t *p) { return r16(p) | (uint32_t)r16(p + 2) << 16; }
typedef struct { char name[NAME]; uint32_t crc, size, packed, at; int method; } Ent;
typedef struct { FILE *f; int n, info; char root[NAME]; Ent *e; } Zip; // root: carpeta en la que lo metio quien lo rehizo

static int zipHead(uint8_t *h, const Ent *e, bool central) {
    int y, m, d;
    uint8_t *p = h;
    civilFromDay(nowDay, &y, &m, &d);
    if (y < 1980) { y = 1980; m = d = 1; }
    w32(&p, central ? 0x02014B50 : 0x04034B50);
    if (central) w16(&p, 20);
    w16(&p, 20);
    w16(&p, 0x800); // los nombres van en UTF-8
    w16(&p, 0);     // sin comprimir
    w16(&p, (nowMins / 60) << 11 | (nowMins % 60) << 5);
    w16(&p, (y - 1980) << 9 | m << 5 | d);
    w32(&p, e->crc);
    w32(&p, e->size);
    w32(&p, e->size);
    w16(&p, strlen(e->name));
    w16(&p, 0);
    if (central) { w16(&p, 0); w16(&p, 0); w16(&p, 0); w32(&p, 0); w32(&p, e->at); }
    return p - h;
}
static bool zipAdd(FILE *f, Ent *e, const char *name, const uint8_t *b, long n) {
    uint8_t h[64];
    snprintf(e->name, NAME, "%s", name);
    e->crc = crcOf(b, n);
    e->size = n;
    e->at = ftell(f);
    int k = zipHead(h, e, false);
    return fwrite(h, 1, k, f) == (size_t)k && fwrite(e->name, 1, strlen(e->name), f) == strlen(e->name) && fwrite(b, 1, n, f) == (size_t)n;
}
static bool zipEnd(FILE *f, const Ent *e, int n) {
    uint8_t h[64], *p = h;
    long from = ftell(f);
    bool ok = from > 0;
    for (int i = 0; i < n && ok; i++) {
        int k = zipHead(h, &e[i], true);
        ok = fwrite(h, 1, k, f) == (size_t)k && fwrite(e[i].name, 1, strlen(e[i].name), f) == strlen(e[i].name);
    }
    long to = ftell(f);
    w32(&p, 0x06054B50); w16(&p, 0); w16(&p, 0); w16(&p, n); w16(&p, n); w32(&p, to - from); w32(&p, from); w16(&p, 0);
    return fwrite(h, 1, p - h, f) == (size_t)(p - h) && ok;
}
static void zipClose(Zip *z) { if (z->f) fclose(z->f); free(z->e); *z = (Zip){0}; }
static bool safeName(const char *n) { // nada fuera de la carpeta
    return *n && *n != '/' && !strchr(n, '\\') && !strchr(n, ':') && !strstr(n, "..");
}
static bool zipOpen(Zip *z, const char *path) {
    *z = (Zip){.f = fopen(path, "rb"), .info = -1};
    if (!z->f) return false;
    fseek(z->f, 0, SEEK_END);
    long size = ftell(z->f), tail = size < 65557 ? size : 65557;
    uint8_t *b = size < 22 ? NULL : malloc(tail), *c = NULL;
    bool ok = b && !fseek(z->f, size - tail, SEEK_SET) && fread(b, 1, tail, z->f) == (size_t)tail;
    long i = tail - 22;
    while (ok && i >= 0 && r32(b + i) != 0x06054B50) i--;
    if (ok && i >= 0) {
        int n = r16(b + i + 10);
        uint32_t len = r32(b + i + 12), at = r32(b + i + 16);
        ok = n > 0 && n <= FILES * 4 && len <= (uint32_t)size && at <= size - len;
        if (ok) { c = malloc(len + 1); z->e = calloc(n, sizeof *z->e); }
        ok = ok && c && z->e && !fseek(z->f, at, SEEK_SET) && fread(c, 1, len, z->f) == len;
        uint8_t *p = c;
        for (int k = 0; k < n && ok; k++) {
            if (p + 46 > c + len || r32(p) != 0x02014B50) { ok = false; break; }
            unsigned nl = r16(p + 28), skip = 46 + nl + r16(p + 30) + r16(p + 32);
            if (p + 46 + nl > c + len) { ok = false; break; }
            Ent *e = &z->e[z->n];
            if (nl && nl < NAME && !(r16(p + 8) & 1)) {
                memcpy(e->name, p + 46, nl);
                e->name[nl] = 0;
                e->method = r16(p + 10); e->crc = r32(p + 16); e->packed = r32(p + 20); e->size = r32(p + 24); e->at = r32(p + 42);
                bool use = safeName(e->name) && e->name[nl - 1] != '/' && strncmp(e->name, "__MACOSX/", 9) && e->size <= BIG && e->packed <= BIG;
                const char *last = strrchr(e->name, '/');
                last = last ? last + 1 : e->name;
                if (use && !strcmp(last, "copia.txt") && (z->info < 0 || strlen(e->name) < strlen(z->e[z->info].name))) z->info = z->n;
                if (use) z->n++;
            }
            p += skip;
        }
    } else ok = false;
    free(b);
    free(c);
    if (ok && z->info >= 0) { strcpy(z->root, z->e[z->info].name); z->root[strlen(z->root) - 9] = 0; return true; }
    zipClose(z);
    return false;
}
// Descomprimir (RFC 1951): solo hace falta si alguien ha rehecho el .zip en un ordenador.
typedef struct { const uint8_t *in, *end; uint8_t *out; size_t n, max; uint32_t bits; int have; bool bad; } Inf;
typedef struct { uint16_t count[16], sym[288]; } Huff;
static int need(Inf *s, int n) {
    while (s->have < n) { if (s->in >= s->end) { s->bad = true; return 0; } s->bits |= (uint32_t)*s->in++ << s->have; s->have += 8; }
    int v = s->bits & ((1u << n) - 1);
    s->bits >>= n;
    s->have -= n;
    return v;
}
static void build(Huff *h, const uint8_t *len, int n) {
    uint16_t at[16] = {0};
    memset(h->count, 0, sizeof h->count);
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    h->count[0] = 0;
    for (int i = 1; i < 16; i++) at[i] = at[i - 1] + h->count[i - 1];
    for (int i = 0; i < n; i++) if (len[i]) h->sym[at[len[i]]++] = i;
}
static int symbol(Inf *s, const Huff *h) {
    int code = 0, first = 0, at = 0;
    for (int l = 1; l < 16 && !s->bad; l++) {
        code |= need(s, 1);
        int c = h->count[l];
        if (code - c < first) return h->sym[at + code - first];
        at += c;
        first = (first + c) << 1;
        code <<= 1;
    }
    s->bad = true;
    return 0;
}
static bool inflate(const uint8_t *in, size_t n, uint8_t *out, size_t max) {
    static const uint16_t LB[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258},
                          DB[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const uint8_t ORDER[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    static Huff lit, dist;
    Inf s = {.in = in, .end = in + n, .out = out, .max = max};
    for (bool last = false; !last && !s.bad;) {
        last = need(&s, 1);
        int kind = need(&s, 2);
        uint8_t len[320] = {0};
        if (kind == 0) {
            s.bits = s.have = 0;
            if (s.end - s.in < 4) return false;
            unsigned k = r16(s.in);
            s.in += 4;
            if (k > (size_t)(s.end - s.in) || k > s.max - s.n) return false;
            memcpy(s.out + s.n, s.in, k);
            s.n += k;
            s.in += k;
            continue;
        }
        if (kind == 1) {
            for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            build(&lit, len, 288);
            memset(len, 5, 30);
            build(&dist, len, 30);
        } else if (kind == 2) {
            int nl = need(&s, 5) + 257, nd = need(&s, 5) + 1, nc = need(&s, 4) + 4, i = 0;
            if (nl > 286 || nd > 30) return false;
            for (int k = 0; k < nc; k++) len[ORDER[k]] = need(&s, 3);
            build(&lit, len, 19);
            memset(len, 0, sizeof len);
            while (i < nl + nd && !s.bad) {
                int c = symbol(&s, &lit), prev = 0, rep;
                if (c < 16) { len[i++] = c; continue; }
                if (c == 16) { if (!i) return false; prev = len[i - 1]; rep = 3 + need(&s, 2); }
                else rep = c == 17 ? 3 + need(&s, 3) : 11 + need(&s, 7);
                if (i + rep > nl + nd) return false;
                while (rep--) len[i++] = prev;
            }
            build(&lit, len, nl);
            build(&dist, len + nl, nd);
        } else return false;
        while (!s.bad) {
            int c = symbol(&s, &lit);
            if (s.bad || c == 256) break;
            if (c < 256) { if (s.n == s.max) return false; s.out[s.n++] = c; continue; }
            if ((c -= 257) > 28) return false;
            int l = LB[c] + need(&s, c < 8 || c == 28 ? 0 : (c - 4) / 4), d = symbol(&s, &dist);
            if (d > 29) return false;
            size_t back = DB[d] + need(&s, d < 4 ? 0 : (d - 2) / 2);
            if (back > s.n || (size_t)l > s.max - s.n) return false;
            for (; l--; s.n++) s.out[s.n] = s.out[s.n - back];
        }
    }
    return !s.bad && s.n == max;
}
static uint8_t *zipRead(Zip *z, const Ent *e) { // NULL si no esta entero
    uint8_t h[30], *b = NULL, *out = NULL;
    if (fseek(z->f, e->at, SEEK_SET) || fread(h, 1, 30, z->f) != 30 || r32(h) != 0x04034B50) return NULL;
    char name[NAME]; // el nombre esta dos veces; si no es el mismo, uno esta estropeado y la suma no lo ve
    unsigned nl = strlen(e->name);
    if (r16(h + 26) != nl || fread(name, 1, nl, z->f) != nl || memcmp(name, e->name, nl)) return NULL;
    if (fseek(z->f, r16(h + 28), SEEK_CUR) || !(b = malloc(e->packed + 1))) return NULL;
    bool ok = fread(b, 1, e->packed, z->f) == e->packed;
    if (ok && e->method == 0 && e->packed == e->size) { out = b; b = NULL; }
    else if (ok && e->method == 8 && (out = malloc(e->size + 1))) ok = inflate(b, e->packed, out, e->size);
    else ok = false;
    free(b);
    if (ok && crcOf(out, e->size) == e->crc) { out[e->size] = 0; return out; }
    free(out);
    return NULL;
}
static const char *dataName(const Zip *z, const Ent *e) { // su sitio en la carpeta de la app; NULL si no es de los datos
    size_t k = strlen(z->root);
    if (strncmp(e->name, z->root, k)) return NULL;
    const char *n = e->name + k, *s = strchr(n, '/');
    if (s && strchr(s + 1, '/')) return NULL;
    return isData(s ? s + 1 : n) && *n != '.' && strncasecmp(n, "copias/", 7) && strncasecmp(n, "recuperar/", 10) ? n : NULL;
}

// ---------- Hacer copias ----------
static int setsIn(const char *t) { // lineas con fecha
    int n = 0;
    for (; *t; t += strcspn(t, "\n"), t += *t != 0) n += (*t >= '0' && *t <= '9') || (*t == '"' && t[1] >= '0' && t[1] <= '9');
    return n;
}
static int seriesIn(const char *t) { // sin contar dos veces las corregidas: su linea nueva va al final
    int rows = setsIn(t), n = 0;
    uint32_t size = 16;
    while (size < 2 * (uint32_t)rows) size *= 2;
    uint32_t *seen = calloc(size, sizeof *seen);
    if (!seen) return rows;
    for (; *t; t += strcspn(t, "\n"), t += *t != 0) {
        if (*t < '0' || *t > '9') { if (*t == '"') n++; continue; }
        const char *q = t;
        for (int k = 0; k < 4 && *q && *q != '\n'; q++) k += *q == ';'; // fecha, entreno, ejercicio y serie
        uint32_t h = crcOf((const uint8_t *)t, q - t), i = h & (size - 1);
        h += !h;
        while (seen[i] && seen[i] != h) i = (i + 1) & (size - 1);
        n += !seen[i];
        seen[i] = h;
    }
    free(seen);
    return n;
}
static int profilesIn(const char *t) { int n = setsIn(t); return n ? n : 1; }
static bool readInfo(const char *path, CopyInfo *c) {
    Zip z;
    int y = 0, m = 0, d = 0, hh = 0, mm = 0;
    *c = (CopyInfo){0};
    if (!zipOpen(&z, path)) return false;
    char *t = z.e[z.info].size < 4096 ? (char *)zipRead(&z, &z.e[z.info]) : NULL;
    bool ok = t != NULL;
    for (char *l = t, *next; ok && l && *l; l = next) {
        next = strchr(l, '\n');
        if (next) *next++ = 0;
        sscanf(l, "formato=%d", &c->format);
        sscanf(l, "perfiles=%d", &c->profiles);
        sscanf(l, "series=%d", &c->sets);
        sscanf(l, "fecha=%d-%d-%d %d:%d", &y, &m, &d, &hh, &mm);
    }
    free(t);
    zipClose(&z);
    if (!ok || c->format < 1 || m < 1 || m > 12 || d < 1 || d > 31) return false;
    snprintf(c->path, sizeof c->path, "%s", path);
    c->day = dayFromCivil(y, m, d);
    c->mins = hh * 60 + mm;
    return true;
}
static bool zipGood(const char *path) { // todo entero y con su suma
    Zip z;
    if (!zipOpen(&z, path)) return false;
    bool ok = true;
    for (int i = 0; i < z.n && ok; i++) { uint8_t *b = zipRead(&z, &z.e[i]); ok = b != NULL; free(b); }
    zipClose(&z);
    return ok;
}
// Escribe la copia y la vuelve a leer. Si algo falla no deja nada.
static CopyResult writeZip(const char *path, int *sets) {
    static char block[32 * 1024] __attribute__((aligned(4)));
    List l;
    CopyResult r = CP_BAD;
    int profiles = 1, y, m, d;
    bool full = listData(&l);
    Ent *e = calloc(FILES + 1, sizeof *e);
    FILE *f = full && e && l.n ? fopen(path, "wb") : NULL;
    *sets = 0;
    if (f) {
        setvbuf(f, block, _IOFBF, sizeof block);
        bool ok = true;
        for (int i = 0; i < l.n && ok; i++) {
            char p[PATH];
            long n;
            snprintf(p, sizeof p, "%s/%s", baseDir, l.name[i]);
            uint8_t *b = slurp(p, &n);
            if (!b) { ok = false; break; }
            if (ends(l.name[i], "series.csv")) *sets += seriesIn((char *)b);
            if (!strcmp(l.name[i], "perfiles.txt")) profiles = profilesIn((char *)b);
            ok = zipAdd(f, &e[i], l.name[i], b, n);
            r = ok ? r : CP_FULL;
            free(b);
        }
        char info[256];
        civilFromDay(nowDay, &y, &m, &d);
        int k = snprintf(info, sizeof info, "Training Academy\nformato=%d\nfecha=%04d-%02d-%02d %02d:%02d\nperfiles=%d\nseries=%d\narchivos=%d\n", dataFormat ? dataFormat : 1, y, m, d, nowMins / 60, nowMins % 60, profiles, *sets, l.n);
        bool wrote = ok && zipAdd(f, &e[l.n], "copia.txt", (uint8_t *)info, k) && zipEnd(f, e, l.n + 1);
        wrote = closeOk(f) && wrote;
        if (ok) r = wrote ? zipGood(path) ? CP_OK : CP_BAD : CP_FULL;
        if (r != CP_OK) remove(path);
    } else if (full && l.n) r = CP_FULL;
    free(e);
    dropList(&l);
    return r;
}
static void mainPath(char *b, const char *name) { snprintf(b, PATH, "%s/%s", copyDir, name); }
static bool lastIn(const char *dir, CopyInfo *c) {
    static const char *const N[] = {"datos.zip", "datos-nuevo.zip", "datos-anterior.zip"};
    char p[PATH];
    for (int i = 0; i < 3; i++) { snprintf(p, sizeof p, "%s/%s", dir, N[i]); if (there(p) && readInfo(p, c)) return true; }
    return false;
}
static bool sideCopy(void) {
    char from[PATH], to[PATH], n[48];
    CopyInfo c;
    mainPath(from, "datos.zip");
    if (!there(from)) mainPath(from, "datos-nuevo.zip");
    if (!there(from)) mainPath(from, "datos-anterior.zip");
    if (!there(from)) return true;
    int y, m, d;
    civilFromDay(readInfo(from, &c) ? c.day : nowDay, &y, &m, &d);
    for (int i = 1; i < 1000; i++) {
        snprintf(n, sizeof n, i > 1 ? "datos-%04d-%02d-%02d-%d.zip" : "datos-%04d-%02d-%02d.zip", y, m, d, i);
        mainPath(to, n);
        if (!there(to)) return !rename(from, to);
    }
    return false;
}
bool copySetAside(void) {
    bool ok = sideCopy();
    char p[PATH]; // las otras dos son de antes que esa: si se quedaran, volveria a ofrecerse
    CopyInfo c;
    for (int i = 0; i < 2 && ok && lastIn(copyDir, &c); i++) ok = sideCopy();
    mainPath(p, "datos-nuevo.zip");
    if (ok && there(p)) remove(p); // no vale: a medio escribir
    if (ok && lastIn(copyOld, &c)) { // la de antes no se toca: se apunta cual era, para no ofrecerla. Sigue en la lista
        char t[24];
        mkdir(copyDir, 0777);
        mainPath(p, "antigua-vista.txt");
        ok = put(p, t, snprintf(t, sizeof t, "%d\n", c.day * 1440 + c.mins));
    }
    return ok;
}
// ¿Hay algo que perder? Una app recien instalada no hace copias, para no pisar la buena.
static bool hasRows(const char *name, int least) {
    char p[PATH], b[2048];
    snprintf(p, sizeof p, "%s/%s", baseDir, name);
    FILE *f = fopen(p, "rb");
    if (!f) return there(p);
    size_t n = fread(b, 1, sizeof b - 1, f);
    b[n] = 0;
    fclose(f);
    if (n >= 2 && ((uint8_t)b[0] >= 0xFE)) return true; // guardado como Unicode: no es nuestro, luego hay algo
    return setsIn(b) >= least;
}
static bool dataEmpty(void) {
    List l;
    bool empty = listData(&l);
    for (int i = 0; i < l.n && empty; i++) {
        const char *n = l.name[i];
        if (!strcmp(n, "perfiles.txt")) empty = !hasRows(n, 2);
        else if (ends(n, ".csv")) empty = !hasRows(n, 1);
    }
    dropList(&l);
    const char *const BAK[] = {"series.csv.bak", "diario.csv.bak"}; // a medio guardar
    for (int i = 0; i < 2 && empty; i++) {
        char p[PATH];
        snprintf(p, sizeof p, "%s/%.10s", baseDir, BAK[i]);
        if (!there(p)) empty = !hasRows(BAK[i], 1);
    }
    return empty;
}
CopyResult copyMake(void) {
    char cur[PATH], fresh[PATH], old[PATH];
    CopyInfo last;
    int sets;
    if (dataEmpty()) return CP_OK;
    bool had = lastIn(copyDir, &last);
    if (had && last.format > FORMAT) return CP_NEWER;
    mkdir(copyDir, 0777);
    mainPath(cur, "datos.zip");
    mainPath(fresh, "datos-nuevo.zip");
    mainPath(old, "datos-anterior.zip");
    if (!there(cur) && there(fresh) && zipGood(fresh) && rename(fresh, cur)) return CP_FULL; // la dejo a medias un apagon
    CopyResult r = writeZip(fresh, &sets);
    if (r != CP_OK) return r;
    if (had && last.sets >= 5 && sets < last.sets - last.sets / 10 && there(cur) && !sideCopy()) return CP_FULL; // lleva muchas menos: la de antes no se pierde
    if (there(cur) && !swap(cur, old)) return CP_FULL;
    if (rename(fresh, cur)) return CP_FULL;
    touched = false;
    checked = true;
    return CP_OK;
}
bool copyStale(void) {
    if (touched || checked) return touched;
    checked = true;
    char p[PATH];
    Zip z;
    List l;
    mainPath(p, "datos.zip");
    if (dataEmpty()) return false;
    touched = true;
    if (!zipOpen(&z, p)) return true;
    if (listData(&l)) { // por el tamaño de cada archivo: leerlos todos al abrir tardaria
        int same = 0, in = 0;
        for (int k = 0; k < z.n; k++) {
            const char *n = dataName(&z, &z.e[k]);
            if (!n) continue;
            in++;
            for (int i = 0; i < l.n; i++) if (!strcmp(l.name[i], n) && l.size[i] == (long)z.e[k].size) { same++; break; }
        }
        touched = same != l.n || in != l.n;
    }
    dropList(&l);
    zipClose(&z);
    return touched;
}
static void keptPath(char *b, const char *name) { snprintf(b, PATH, "%s/copias%s%s", baseDir, *name ? "/" : "", name); }
CopyResult copyKeep(const char *name) {
    char dir[PATH], tmp[PATH], to[PATH], n[80];
    int sets;
    keptPath(dir, "");
    mkdir(dir, 0777);
    keptPath(tmp, "copia.tmp");
    snprintf(n, sizeof n, "%s.zip", name);
    keptPath(to, n);
    CopyResult r = writeZip(tmp, &sets);
    if (r == CP_OK && !swap(tmp, to)) r = CP_FULL;
    return r;
}
CopyResult copyDated(const char *name) {
    char n[72], p[PATH], f[80];
    int y, m, d;
    civilFromDay(nowDay, &y, &m, &d);
    for (int i = 1; i < 100; i++) { // dos en el mismo minuto: no se pisa la primera
        int k = snprintf(n, sizeof n, "%s-%04d-%02d-%02d-%02d%02d", name, y, m, d, nowMins / 60, nowMins % 60);
        if (i > 1) snprintf(n + k, sizeof n - k, "-%d", i);
        snprintf(f, sizeof f, "%s.zip", n);
        keptPath(p, f);
        if (!there(p)) return copyKeep(n);
    }
    return CP_FULL;
}
bool copyBefore(const char *profile) {
    char p[PATH], n[80], data[PATH];
    long len;
    for (int i = 1; i < 100; i++) {
        snprintf(n, sizeof n, i > 1 ? "antes-de-la-0.9-%d.zip" : "antes-de-la-0.9.zip", i);
        keptPath(p, n);
        if (!there(p)) { n[strlen(n) - 4] = 0; return copyKeep(n) == CP_OK; }
        Zip z;
        if (!zipOpen(&z, p)) continue;
        bool same = true;
        for (int k = 0; k < 2 && same; k++) { // si ya lleva estos mismos archivos, no hace falta otra
            snprintf(n, sizeof n, "%s%s%s", profile, *profile ? "/" : "", k ? "rutina.txt" : "series.csv");
            snprintf(data, sizeof data, "%s/%s", baseDir, n);
            uint8_t *b = slurp(data, &len);
            const Ent *e = NULL;
            for (int j = 0; j < z.n; j++) if (!strcmp(z.e[j].name, n)) e = &z.e[j];
            same = b ? e && e->size == (uint32_t)len && e->crc == crcOf(b, len) : !e;
            free(b);
        }
        zipClose(&z);
        if (same && zipGood(p)) return true;
    }
    return false;
}
static bool isMonth(const char *n) {
    int y, m, k = 0;
    return strlen(n) == 11 && sscanf(n, "%4d-%2d.zip%n", &y, &m, &k) == 2 && k == 11;
}
bool copyMonthly(void) {
    char n[24], p[PATH], old[16][16];
    int y, m, d, k = 0;
    civilFromDay(nowDay, &y, &m, &d);
    snprintf(n, sizeof n, "%04d-%02d.zip", y, m);
    keptPath(p, n);
    if (there(p) || dataEmpty()) return true;
    n[7] = 0;
    if (copyKeep(n) != CP_OK) return false;
    keptPath(p, "");
    DIR *dir = opendir(p);
    for (struct dirent *e; dir && k < 16 && (e = readdir(dir));) if (isMonth(e->d_name)) strcpy(old[k++], e->d_name);
    if (dir) closedir(dir);
    for (; k > 3; k--) { // fuera la mas antigua
        int a = 0;
        for (int i = 1; i < k; i++) if (strcmp(old[i], old[a]) < 0) a = i;
        keptPath(p, old[a]);
        remove(p);
        if (a != k - 1) strcpy(old[a], old[k - 1]);
    }
    return true;
}
bool copyLast(CopyInfo *c) {
    CopyInfo old;
    char p[PATH];
    long n;
    bool ok = lastIn(copyDir, c);
    if (!lastIn(copyOld, &old)) return ok;
    mainPath(p, "antigua-vista.txt");
    uint8_t *b = slurp(p, &n);
    bool seen = b && old.day * 1440 + old.mins <= atoi((char *)b);
    free(b);
    if (seen || (ok && old.day * 1440 + old.mins <= c->day * 1440 + c->mins)) return ok;
    *c = old;
    return true;
}
static int addCopies(const char *dir, CopyInfo *c, int n, int max) {
    char p[PATH];
    DIR *d = opendir(dir);
    for (struct dirent *e; d && (e = readdir(d));) {
        CopyInfo x;
        if (!ends(e->d_name, ".zip") || e->d_name[0] == '.' || !strcmp(e->d_name, "datos-nuevo.zip")) continue;
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        if (!readInfo(p, &x)) continue;
        x.monthly = isMonth(e->d_name);
        x.before = !strncmp(e->d_name, "antes-de", 8);
        x.wiped = !strncmp(e->d_name, "antes-de-borrar", 15);
        int i = n < max ? n++ : max; // en orden, la mas nueva primero
        while (i && (c[i - 1].day < x.day || (c[i - 1].day == x.day && c[i - 1].mins < x.mins))) { if (i < max) c[i] = c[i - 1]; i--; }
        if (i < max) c[i] = x;
    }
    if (d) closedir(d);
    return n;
}
int copyList(CopyInfo *c, int max) {
    char p[PATH];
    keptPath(p, "");
    return addCopies(p, c, addCopies(copyOld, c, addCopies(copyDir, c, 0, max), max), max);
}

// ---------- Recuperar ----------
// Primero sale todo a recuperar/, con numeros por nombre, y se escribe la lista. Desde ahi, si se corta, al abrir se acaba.
static void tempPath(char *b, const char *name) { snprintf(b, PATH, "%s/recuperar%s%s", baseDir, *name ? "/" : "", name); }
static void clearTemp(void) {
    char p[PATH];
    tempPath(p, "lista.txt"); // lo primero: sin ella no se sigue
    if (there(p)) remove(p);
    tempPath(p, "");
    DIR *d = opendir(p);
    if (!d) return;
    for (struct dirent *e; (e = readdir(d));) {
        if (e->d_name[0] == '.') continue;
        tempPath(p, e->d_name);
        remove(p);
    }
    closedir(d);
    tempPath(p, "");
    rmdir(p);
}
static bool listWhole(void) { // false: se corto al escribirla, y los datos siguen como estaban
    char p[PATH];
    long n;
    tempPath(p, "lista.txt");
    char *t = (char *)slurp(p, &n);
    bool ok = t && n > 4 && !strcmp(t + n - 4, "fin\n");
    if (!t) return there(p); // si no se deja leer, tampoco se tira
    free(t);
    return ok;
}
static bool putBack(void) { // coloca lo que dice la lista y quita lo demas. Se puede repetir
    char p[PATH], q[PATH], num[16];
    long n;
    tempPath(p, "lista.txt");
    char *t = (char *)slurp(p, &n);
    List l;
    bool ok = t && n > 4 && !strcmp(t + n - 4, "fin\n") && listData(&l);
    if (!ok) { free(t); return false; }
    for (int i = 0; i < l.n; i++) {
        char line[NAME + 2];
        snprintf(line, sizeof line, "\n%s\n", l.name[i]);
        snprintf(p, sizeof p, "%s/%s", baseDir, l.name[i]);
        snprintf(q, sizeof q, "%s.bak", p); // o al abrir se tomarian por un guardado a medias. Antes que el suyo: si se corta, este aun sale en la lista
        if (there(q)) remove(q);
        snprintf(q, sizeof q, "%s.tmp", p);
        if (there(q)) remove(q);
        if (!strstr(t, line)) remove(p);
    }
    dropList(&l);
    int i = 0;
    for (char *s = strchr(t, '\n') + 1, *e; ok && (e = strchr(s, '\n')); s = e + 1, i++) {
        *e = 0;
        if (!strcmp(s, "fin")) break;
        snprintf(num, sizeof num, "%d", i);
        tempPath(p, num);
        if (!there(p)) continue; // ya esta en su sitio
        snprintf(q, sizeof q, "%s/%s", baseDir, s);
        char *sl = strrchr(q, '/');
        *sl = 0;
        mkdir(q, 0777);
        *sl = '/';
        ok = swap(p, q);
    }
    free(t);
    if (ok) clearTemp();
    touched = true;
    return ok;
}
bool copyResume(void) {
    char p[PATH];
    tempPath(p, "lista.txt");
    if (there(p) && listWhole() && putBack()) return true;
    tempPath(p, "");
    if (there(p) && !listWhole()) clearTemp();
    return false;
}
CopyResult copyRestore(const char *path) {
    static const char *const N[] = {"datos.zip", "datos-nuevo.zip", "datos-anterior.zip"};
    char p[PATH];
    CopyInfo c;
    if (!readInfo(path, &c)) return CP_BAD;
    if (c.format > FORMAT) return CP_NEWER;
    if (!zipGood(path)) { // la principal estropeada: vale la anterior
        const char *dir = !strncmp(path, copyOld, strlen(copyOld)) && path[strlen(copyOld)] == '/' ? copyOld : copyDir;
        snprintf(p, sizeof p, "%s/%s", dir, N[0]);
        if (strcmp(p, path)) return CP_BAD;
        bool found = false;
        for (int i = 1; i < 3 && !found; i++) { snprintf(p, sizeof p, "%s/%s", dir, N[i]); found = readInfo(p, &c) && c.format <= FORMAT && zipGood(p); }
        if (!found) return CP_BAD;
        path = c.path;
    }
    if (!dataEmpty()) {
        CopyResult r = copyDated("antes-de-recuperar");
        if (r != CP_OK) return r;
    }
    char dir[sizeof baseDir];
    strcpy(dir, baseDir);
    for (char *s = strchr(dir, '/'); s && (s = strchr(s + 1, '/'));) { *s = 0; mkdir(dir, 0777); *s = '/'; }
    mkdir(baseDir, 0777);
    clearTemp();
    tempPath(p, "");
    mkdir(p, 0777);
    Zip z;
    if (!zipOpen(&z, path)) return CP_BAD;
    size_t cap = (size_t)z.n * (NAME + 1) + 16, len = 0;
    char *list = malloc(cap);
    int k = 0;
    CopyResult r = list ? CP_OK : CP_BAD;
    if (list) len = snprintf(list, cap, "recuperar\n");
    for (int i = 0; i < z.n && r == CP_OK; i++) {
        const char *n = dataName(&z, &z.e[i]);
        if (!n) continue;
        uint8_t *b = zipRead(&z, &z.e[i]);
        char num[16];
        snprintf(num, sizeof num, "%d", k++);
        tempPath(p, num);
        if (!b) r = CP_BAD; else if (!put(p, b, z.e[i].size)) r = CP_FULL;
        free(b);
        len += snprintf(list + len, cap - len, "%s\n", n);
    }
    zipClose(&z);
    if (r == CP_OK && !k) r = CP_BAD;
    if (r == CP_OK) {
        len += snprintf(list + len, cap - len, "fin\n");
        tempPath(p, "lista.txt");
        if (!put(p, list, len)) r = CP_FULL;
    }
    free(list);
    if (r != CP_OK) { clearTemp(); return r; }
    return putBack() ? CP_OK : CP_FULL;
}
CopyResult copyWipe(const char *profile) {
    char p[PATH], gone[5][NAME];
    static const char *const WORK[] = {"series.csv", "tiempos.csv", "bloques.csv", "hoy.txt", "logros.txt"};
    CopyResult r = copyDated("antes-de-borrar");
    if (r != CP_OK) return r;
    if (!copySetAside()) return CP_FULL;
    for (int i = 0; profile && i < 5; i++) snprintf(gone[i], NAME, "%s%s%s", profile, *profile ? "/" : "", WORK[i]);
    clearTemp();
    tempPath(p, "");
    mkdir(p, 0777);
    List l;
    bool ok = listData(&l);
    size_t cap = (size_t)l.n * (NAME + 1) + 16, len = 0;
    char *list = ok ? malloc(cap) : NULL;
    if (list) { // la lista de lo que se queda; putBack quita lo demas
        len = snprintf(list, cap, "recuperar\n");
        for (int i = 0; i < l.n && profile; i++) if (strcmp(l.name[i], gone[0]) && strcmp(l.name[i], gone[1]) && strcmp(l.name[i], gone[2]) && strcmp(l.name[i], gone[3]) && strcmp(l.name[i], gone[4])) len += snprintf(list + len, cap - len, "%s\n", l.name[i]);
        len += snprintf(list + len, cap - len, "fin\n");
        tempPath(p, "lista.txt");
        ok = put(p, list, len);
    } else ok = false;
    free(list);
    dropList(&l);
    if (!ok) { clearTemp(); return CP_FULL; }
    return putBack() ? CP_OK : CP_FULL;
}
bool copyOffer(CopyInfo *c) { return dataEmpty() && copyLast(c); }
