#include "musica.h"
#include <3ds.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Cada cancion es un romfs/*.adp con dos canales seguidos, izquierda y derecha, porque el chip no admite ADPCM
// estereo. Cada uno (lo escribe art/adpcm.c): cabecera, entrada que suena una vez y bucle.
typedef struct { char id[4]; u32 rate, intro, loop; u16 coef[16]; } Head;
// La memoria la pide y la suelta solo el hilo principal (linearAlloc no admite dos a la vez); el otro hilo solo lee.
typedef enum { EMPTY, ASKED, READING, READY, BAD } State;
typedef struct {
    Head h[2];
    u8 *data[2];
    ndspWaveBuf buf[2][2]; // [lado][entrada o bucle]
    ndspAdpcmData ctx[2][2];
    volatile State state;
    volatile bool cancel; // ya no hace falta: deja de leerla
    int idle;             // cuadros sin usarse
} Track;

enum { NFIXED = M_END + 1, NTRACK = NSONG + NJINGLE, NV = 3, JV = NV }; // tres voces de tema y una de melodias
static const char *FILES[NTRACK] = {
    "romfs:/titulo.adp", "romfs:/rutinas.adp", "romfs:/entreno.adp", "romfs:/final.adp",
    "romfs:/crear.adp", "romfs:/diario.adp", "romfs:/arcade.adp", "romfs:/accion.adp", "romfs:/cabeza.adp", "romfs:/flexiones.adp", "romfs:/logros.adp",
    "romfs:/presenta.adp", "romfs:/resultado.adp", "romfs:/record.adp", "romfs:/medalla.adp", "romfs:/logro.adp"};
static Track tracks[NTRACK];
static bool on;
static volatile bool stopLoad, held;
static LightEvent resume; // abierto salvo con la consola dormida o en HOME
static LightEvent work;   // hay algo que leer
static LightLock reading; // cerrado mientras se lee un trozo de la SD
static LightLock door;    // cerrado mientras se cambia el estado de una cancion
static Thread loader;

// La voz v usa los canales 2v (izquierda) y 2v + 1 (derecha). Suena una; otra se apaga, y la tercera guarda el tema del
// entreno en pausa mientras dura un juego.
typedef enum { DO_NOTHING, DO_START, DO_PAUSE, DO_RESUME } Order;
static Song playing[NV] = {M_NONE, M_NONE, M_NONE};
static float gain[NV];
static bool paused[NV];
static volatile Order order[NV + 1]; // lo que hara el hilo del sonido en el bloque siguiente
static volatile bool begun[NV];
static int jingle = -1, jingleLeft; // cual suena y cuadros que le quedan
enum { PRIZE_IN = 10, PRIZE_GAP = 24, PRIZE_OUT = 36 }; // cuadros de silencio antes de un premio, entre dos y despues
static int prizes[2], nPrizes;     // premios que esperan
static int quiet;                  // cuadros de silencio que quedan
static float prizeVol;
static Song want = M_NONE, soon = M_NONE, target = M_NONE; // lo pedido, lo que vendra y lo que toca oir ahora
static float master = 1;
static float top = 1;   // tope de la musica mientras suena un efecto fuerte
static int topWait;     // cuadros hasta que empieza a subir
static float under = 1; // la musica por debajo de una melodia

static u32 bytes(u32 samples) { return samples / 14 * 8; }

// ---------- Lectura ----------
// Espera si la consola duerme o esta en HOME. Al volver, la SD es nuestra hasta soltar reading.
static void takeSd(void) {
    for (;;) {
        LightEvent_Wait(&resume);
        LightLock_Lock(&reading);
        if (!held) return;
        LightLock_Unlock(&reading);
    }
}
// Lee en trozos cortos, para poder parar enseguida al dormir o al salir.
static bool grab(Track *t, FILE *f, void *to, u32 size) {
    for (u32 at = 0; at < size;) {
        u32 n = size - at < 0x10000 ? size - at : 0x10000;
        takeSd();
        bool ok = !stopLoad && !t->cancel && fread((u8 *)to + at, 1, n, f) == n;
        LightLock_Unlock(&reading);
        if (!ok) return false;
        at += n;
    }
    return true;
}
static bool load(int i) {
    Track *t = &tracks[i];
    takeSd();
    FILE *f = stopLoad ? NULL : fopen(FILES[i], "rb");
    LightLock_Unlock(&reading);
    if (!f) return false;
    bool ok = true;
    for (int c = 0; c < 2 && ok; c++) {
        Head *h = &t->h[c], was = t->h[0];
        u32 size = bytes(was.intro) + bytes(was.loop); // la memoria se pidio con esta medida
        ok = grab(t, f, h, sizeof *h) && !memcmp(h->id, "BTM1", 4) && h->intro == was.intro && h->loop == was.loop && grab(t, f, t->data[c], size);
        if (!ok) break;
        DSP_FlushDataCache(t->data[c], size);
        for (int k = 0; k < 2; k++) {
            u8 *p = t->data[c] + (k ? bytes(h->intro) : 0);
            memset(&t->buf[c][k], 0, sizeof t->buf[c][k]);
            memset(&t->ctx[c][k], 0, sizeof t->ctx[c][k]);
            t->ctx[c][k].index = *p;
            t->buf[c][k].data_adpcm = p;
            t->buf[c][k].nsamples = k ? h->loop : h->intro;
            t->buf[c][k].adpcm_data = &t->ctx[c][k];
            t->buf[c][k].looping = k && i < NSONG; // las melodias suenan una vez
        }
    }
    fclose(f);
    return ok;
}
static int pick(void) { // lo que se pide ahora va antes que lo que se carga al arrancar
    for (int k = 0; k < NTRACK; k++) {
        int i = (k + NFIXED) % NTRACK;
        if (i >= NFIXED && i < NSONG && tracks[i].state == ASKED) return i;
    }
    for (int i = 0; i < NTRACK; i++) if (tracks[i].state == ASKED) return i;
    return -1;
}
static void loadAll(void *arg) {
    while (!stopLoad) {
        LightLock_Lock(&door);
        int i = pick();
        if (i >= 0) tracks[i].state = READING;
        LightLock_Unlock(&door);
        if (i < 0) {
            if (arg) return; // sin hilo: solo lo del arranque
            LightEvent_Wait(&work);
            continue;
        }
        bool ok = load(i);
        LightLock_Lock(&door);
        tracks[i].state = ok && !tracks[i].cancel ? READY : BAD;
        LightLock_Unlock(&door);
    }
}

// ---------- Memoria (hilo principal) ----------
static bool room(int i) { // sitio para leerla; la medida ya se sabe
    Track *t = &tracks[i];
    u32 size = bytes(t->h[0].intro) + bytes(t->h[0].loop);
    if (!size) return false;
    for (int c = 0; c < 2; c++) if (!t->data[c]) t->data[c] = linearAlloc(size);
    if (t->data[0] && t->data[1]) return true;
    for (int c = 0; c < 2; c++) if (t->data[c]) { linearFree(t->data[c]); t->data[c] = NULL; }
    return false;
}
static void ask(int i) {
    Track *t = &tracks[i];
    t->idle = 0;
    if (t->state == READY || t->state == ASKED || (t->state == READING && !t->cancel)) return;
    if (t->state == BAD && !t->cancel) return; // el archivo falla: no insistir en cada cuadro
    if (t->state == READING) return;           // aun esta soltando la lectura anterior
    if (!room(i)) return;
    t->cancel = false;
    LightLock_Lock(&door);
    t->state = ASKED;
    LightLock_Unlock(&door);
    LightEvent_Signal(&work);
}
static void drop(int i) {
    Track *t = &tracks[i];
    if (t->state == EMPTY) return;
    LightLock_Lock(&door);
    t->cancel = true;
    bool busy = t->state == READING;
    if (!busy) t->state = EMPTY;
    LightLock_Unlock(&door);
    if (busy) return; // el cuadro siguiente
    for (int c = 0; c < 2; c++) { linearFree(t->data[c]); t->data[c] = NULL; }
}
static void tidy(void) { // suelta los temas que ya no hacen falta
    for (int i = NFIXED; i < NSONG; i++) {
        bool used = i == want || i == soon || i == target;
        for (int v = 0; v < NV; v++) used |= playing[v] == i;
        if (used) ask(i);
        else if (++tracks[i].idle > 6) drop(i); // unos cuadros de margen: el chip puede estar acabando su ultimo bloque
    }
}

// ---------- Sonido ----------
// Corre en el hilo del sonido, entre un bloque de 5 ms y el siguiente: asi los dos lados van siempre a la vez.
static void onBlock(void *arg) {
    for (int v = 0; v <= NV; v++) {
        Order o = order[v];
        if (o == DO_NOTHING) continue;
        order[v] = DO_NOTHING;
        if (o != DO_START) {
            for (int c = 0; c < 2; c++) ndspChnSetPaused(2 * v + c, o == DO_PAUSE);
            continue;
        }
        Track *t = &tracks[v == JV ? NSONG + jingle : playing[v]];
        for (int c = 0; c < 2; c++) for (int k = t->h[0].intro ? 0 : 1; k < 2; k++) ndspChnWaveBufAdd(2 * v + c, &t->buf[c][k]);
        if (v < NV) begun[v] = true;
    }
}
static void loadHeads(void) {
    for (int i = 0; i < NTRACK; i++) {
        Head *h = tracks[i].h;
        FILE *f = fopen(FILES[i], "rb");
        if (!f || fread(h, sizeof *h, 1, f) != 1 || memcmp(h->id, "BTM1", 4) || !h->loop) memset(h, 0, sizeof *h);
        if (f) fclose(f);
        h[1] = h[0];
    }
}

bool musicInit(void) {
    if (R_FAILED(ndspInit())) return false;
    on = true;
    LightEvent_Init(&resume, RESET_STICKY);
    LightEvent_Signal(&resume);
    LightEvent_Init(&work, RESET_ONESHOT);
    LightLock_Init(&reading);
    LightLock_Init(&door);
    ndspSetCallback(onBlock, NULL);
    loadHeads();
    // Se leen mientras se ve la pantalla de inicio; su tema, el primero.
    for (int i = 0; i < NTRACK; i++) if (i < NFIXED || i >= NSONG) ask(i);
    loader = threadCreate(loadAll, NULL, 16 * 1024, 0x3F, -2, false);
    if (!loader) loadAll(&loader);
    return true;
}
void musicHold(bool hold) {
    if (!on) return;
    held = hold;
    if (!hold) { LightEvent_Signal(&resume); return; }
    LightEvent_Clear(&resume);
    LightLock_Lock(&reading); // espera a que acabe el trozo que se este leyendo
    LightLock_Unlock(&reading);
}
static void silence(int v) {
    order[v] = DO_NOTHING;
    ndspChnWaveBufClear(2 * v);
    ndspChnWaveBufClear(2 * v + 1);
    if (v == JV) { jingle = -1; return; }
    playing[v] = M_NONE;
    paused[v] = begun[v] = false;
    gain[v] = 0;
}
void musicExit(void) {
    if (!on) return;
    stopLoad = true;
    LightEvent_Signal(&work);
    musicHold(false);
    if (loader) { threadJoin(loader, U64_MAX); threadFree(loader); }
    on = false;
    ndspSetCallback(NULL, NULL);
    for (int v = 0; v <= NV; v++) silence(v);
    ndspExit();
}
void musicFree(void) {
    for (int i = 0; i < NTRACK; i++) for (int c = 0; c < 2; c++) if (tracks[i].data[c]) { linearFree(tracks[i].data[c]); tracks[i].data[c] = NULL; }
}
void musicVolume(int pct) { master = pct * pct / 10000.0f; } // al cuadrado: asi se nota igual cada paso
void musicSoon(Song s) { soon = s; }
void musicPlay(Song s) {
    if (s != want) soon = M_NONE;
    want = s;
}
void musicStart(Song s) {
    if (!on) return;
    musicPlay(s);
    for (int v = 0; v < NV; v++) if (playing[v] == s) silence(v);
}
bool musicReady(Song s) { return on && s > M_NONE && s < NSONG && tracks[s].state == READY; }

static void mix(int v) {
    float g = v == JV && jingle >= J_MEDAL ? fminf(0.85f * prizeVol, top) : (v == JV ? 1 : gain[v] * under) * fminf(master, top), l[12] = {g, 0}, r[12] = {0, g};
    ndspChnSetMix(2 * v, l);
    ndspChnSetMix(2 * v + 1, r);
}
static void setup(int v, const Track *t) {
    for (int c = 0; c < 2; c++) {
        const Head *h = &t->h[c];
        ndspChnReset(2 * v + c);
        ndspChnSetInterp(2 * v + c, NDSP_INTERP_LINEAR);
        ndspChnSetRate(2 * v + c, h->rate);
        ndspChnSetFormat(2 * v + c, NDSP_FORMAT_MONO_ADPCM);
        ndspChnSetAdpcmCoefs(2 * v + c, (u16 *)h->coef);
    }
}
static void start(int v, Song s) {
    silence(v);
    setup(v, &tracks[s]);
    playing[v] = s;
    gain[v] = 1;
    mix(v);
    order[v] = DO_START;
}
void musicJingle(Jingle j) {
    if (!on || tracks[NSONG + j].state != READY) return;
    Track *t = &tracks[NSONG + j];
    silence(JV);
    setup(JV, t);
    jingle = j;
    jingleLeft = t->h[0].loop * 60 / t->h[0].rate;
    mix(JV);
    order[JV] = DO_START;
}
// Los premios son efectos: se oyen aunque la musica este a cero. La musica se calla del todo, antes y despues; un record y
// un logro en la misma serie suenan uno detras de otro, con un silencio en medio.
void musicPrize(Jingle j, float vol) {
    if (!on || vol <= 0) return;
    prizeVol = vol;
    if (jingle == (int)j || nPrizes == 2 || (nPrizes && prizes[0] == (int)j)) return; // pedido dos veces
    if (jingle < J_MEDAL && !nPrizes) quiet = PRIZE_IN;
    prizes[nPrizes++] = j;
}
static void lower(float to, int ms) {
    if (to < top) top = to;
    if (ms * 60 / 1000 + 1 > topWait) topWait = ms * 60 / 1000 + 1;
    for (int v = 0; v <= NV; v++) if (v == JV ? jingle >= 0 : playing[v] != M_NONE) mix(v); // ya, sin esperar al cuadro siguiente
}
// La musica y un efecto fuerte, los dos cerca del maximo, pasan del tope y suenan rotos. Baja lo justo, y nunca por debajo
// de como suena con el volumen de fabrica (75), que ya deja sitio.
void musicRoom(float peak, float vol, int ms) {
    if (on && peak >= 0.6f) lower(fmaxf(0.5625f, 1 - peak * vol), ms);
}
// Un aviso que hay que oir con cualquier tema: la musica se queda por debajo de la mitad del aviso.
void musicAlarm(float peak, float vol, int ms) {
    if (on) lower(peak * vol * 0.45f, ms);
}
int musicPos(void) {
    static u32 lastAt;
    static u64 when;
    if (!on || target == M_NONE) return -1;
    for (int v = 0; v < NV; v++) {
        if (playing[v] != target || !begun[v]) continue;
        const Track *t = &tracks[target];
        const Head *h = &t->h[0];
        u32 p = ndspChnGetSamplePos(2 * v), at;
        u16 seq = ndspChnGetWaveBufSeq(2 * v);
        if (seq == t->buf[0][1].sequence_id) {
            at = h->intro + p % h->loop;
            if (h->intro < h->loop && at >= h->loop) at -= h->loop; // la entrada repite el principio del bucle
        } else if (h->intro && seq == t->buf[0][0].sequence_id) at = p;
        else return -1; // en cola: suena en el bloque siguiente
        // El chip la cuenta por bloques de 5 ms; lo de en medio, con el reloj.
        u64 now = svcGetSystemTick();
        if (at != lastAt) { lastAt = at; when = now; }
        float extra = paused[v] ? 0 : fminf(5, (now - when) * 1000.0f / SYSCLOCK_ARM11);
        return (int)(at * 1000.0f / h->rate + extra);
    }
    return -1;
}
void musicTick(void) {
    if (!on) return;
    if (topWait) topWait--;
    else if (top < 1) top = fminf(1, top + 1 / 60.0f);
    if (jingleLeft && !--jingleLeft) {
        if (jingle >= J_MEDAL) quiet = nPrizes ? PRIZE_GAP : PRIZE_OUT;
        silence(JV);
    }
    if (quiet && !--quiet && nPrizes) {
        int j = prizes[0];
        prizes[0] = prizes[1];
        nPrizes--;
        musicJingle(j);
    }
    bool hush = quiet || jingle >= J_MEDAL;
    under = hush || jingleLeft ? fmaxf(hush ? 0 : 0.3f, under - 0.12f) : fminf(1, under + 0.02f);
    if (jingle >= 0) mix(JV);

    if (want == M_NONE || musicReady(want)) target = want; // si aun no ha llegado, sigue la de antes
    tidy();
    int v = 0, spare = -1;
    float loud = 0; // lo que se oye de las demas
    for (v = 0; v < NV; v++) if (playing[v] == M_NONE) spare = v;
    for (v = 0; v < NV; v++) if (playing[v] != M_NONE && playing[v] != target && !paused[v]) loud = fmaxf(loud, gain[v]);
    bool here = false;
    for (v = 0; v < NV; v++) here |= target != M_NONE && playing[v] == target;
    // La nueva entra cuando la anterior casi no se oye: dos canciones a la vez desafinan.
    if (!here && target != M_NONE && spare >= 0 && loud < 0.15f) start(spare, target);
    for (v = 0; v < NV; v++) {
        if (playing[v] == M_NONE) continue;
        if (playing[v] == target) {
            if (paused[v]) {
                if (loud >= 0.15f) continue;
                paused[v] = false;
                order[v] = DO_RESUME;
            }
            if (gain[v] < 1) gain[v] = fminf(1, gain[v] + 1 / 24.0f); // volvio antes de apagarse, o de una pausa
        } else {
            // El entreno espera en pausa mientras suena un tema de los que se piden, o el silencio de antes.
            bool keep = playing[v] == M_TRAIN && (target == M_NONE || (int)target >= NFIXED);
            if (paused[v]) { if (!keep) silence(v); continue; }
            gain[v] -= 1 / 24.0f;
            if (gain[v] <= 0) {
                gain[v] = 0;
                if (!keep) { silence(v); continue; }
                paused[v] = true;
                order[v] = DO_PAUSE;
            }
        }
        mix(v);
    }
}
