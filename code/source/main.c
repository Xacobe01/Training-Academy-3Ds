#include "isocapa.h"
#include "rutinas.h"
#include "extras.h"
#include "exporta.h"
#include "core.h"
#include "musica.h"
#include "net.h"
#include "sfx.h"
#include "ajustes.h"
#include "dib_ejercicios.h"
#include "fuerza.h"
#include "juego.h"
#include "personaje.h"
#include "p_barra.h"
#include "p_menu.h"
#include "bloques.h"
#include "logros.h"
#include "p_logros.h"
#include "pesos.h"
#include "ui.h"
#include <dirent.h>
#include <sys/stat.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Escribir en la SD para el bucle mas de lo que dura un toque corto. Mientras, este hilo mira los botones y el lapiz
// cada 5 ms y el bucle recoge luego lo pulsado. Lee la memoria del sistema: hidScanInput es solo del hilo principal.
static struct { Thread t; LightEvent go; volatile bool on, quit; u32 held, down; int x, y; } spy;
static void spyLoop(void *p) {
    (void)p;
    while (LightEvent_Wait(&spy.go), !spy.quit)
        for (; spy.on; svcSleepThread(5000000)) {
            u32 a = hidSharedMem[4], b = hidSharedMem[46]; // lo ultimo leido de los botones y del lapiz
            u32 k = hidSharedMem[10 + (a > 7 ? 7 : a) * 4] & ~KEY_TOUCH;
            vu32 *pen = &hidSharedMem[50 + (b > 7 ? 7 : b) * 2];
            if (pen[1]) k |= KEY_TOUCH;
            u32 fresh = k & ~spy.held;
            if (fresh & KEY_TOUCH) { u32 xy = pen[0]; spy.x = xy & 0xFFFF; spy.y = xy >> 16; }
            spy.down |= fresh;
            spy.held = k;
        }
}
static void spyStart(void) {
    LightEvent_Init(&spy.go, RESET_ONESHOT);
    spy.t = threadCreate(spyLoop, NULL, 4096, 0x2F, -2, false); // por delante del principal: cuando este corre, aquel duerme
}
static void spyOn(void) { if (!spy.t) return; spy.held = hidKeysHeld(); spy.on = true; LightEvent_Signal(&spy.go); }
static void spyOff(void) { spy.on = false; }
static void spyStop(void) {
    if (!spy.t) return;
    spy.on = false;
    spy.quit = true;
    LightEvent_Signal(&spy.go);
    threadJoin(spy.t, U64_MAX);
    threadFree(spy.t);
}
static void spyTake(void) { // suma lo pulsado durante el paron, como si llegara ahora
    static bool lift;
    if (lift) in.release = true; // un toque entero: al cuadro siguiente se levanta
    lift = false;
    u32 k = spy.down;
    spy.down = 0;
    if (!k) return;
    in.down |= k;
    in.rep |= k;
    if (!(k & KEY_TOUCH)) return;
    in.tap = true;
    in.x = spy.x; // donde empezo el toque, aunque ya se este arrastrando
    in.y = spy.y;
    if (in.touching) return;
    in.touching = lift = true;
    in.release = false;
    in.frames = 1;
}
// ---------- Estado ----------
typedef enum { PROF, HOME, PICK, MAP, SETS, PINS, DIARY, WEEK, PROG, SYNC, CONF, SPLASH, DONE, BRIEF, COUNT, REST, MACH, RESTORE, BARS, ROUTS, EDIT, ITEM, CATAL, GUIDE, TIMED, FORCE, ARCADE, GAME, EXAM, WARD, PARTY, ERASE, BLOCK, FORMATO, NUMS, VUELTA, TRY, SKIN, PAD, AWARDS, NEWS } Screen;
static Screen scr = SPLASH;
static int sf;                 // cuadro de la pantalla de inicio
static int cf;                 // cuadro de la cuenta atras
static int wipe;               // cortina: 1..WIPE cierra, WIPE+1..2*WIPE abre
enum { WIPE = 24, TN = 20, STAMP = 84, CHEER = 136 }; // cuadros, a 60 por segundo: cortina, cambio de pantalla, sello y celebracion
enum { KICK = 26 }; // cuadros que se balancea el brazo
enum { HIT = 11, HOLD = 10, HOP = CHEER * 3 / 4, LAST = 28, DUCK = 100 }; // el sello toca el papel; lo que espera al cambio de pantalla; salto por un record entre series; espera del sello de la semana; musica baja
static bool quit;
static int today, day;          // day: fecha que se esta apuntando
static int trainDay(void) { // el dia que se apunta: si el entreno pasa de medianoche, sigue siendo el que empezo
    Session *s = runningSession();
    return s ? s->day : today;
}
static int homeSel, rt, exi, setNo, row;
static SetRec cur;
static bool curSaved;
static Pins baseLoad; // los discos con los que se abrio la serie o los ultimos puestos a mano: + y - parten siempre de ellos
static int pinSel, discSel, dragDisc = -1, dragFrom = -1;
static int dDay, dTab, dRow, wStart, wSel, pSel, pTop;
static char exNames[256][NAME_LEN];
static int nNames;
static char toast[160];
static int toastFrames;
static int toastAge;
static bool toastBad, netOk;
static int prSel;
static bool prAsk; // pregunta antes de quitar un perfil
// Descanso en marcha: end en milisegundos de reloj (0 = no hay), y la serie que toca despues.
typedef struct { long long end; int len, day, rt, exi, set; } Rest;
static Rest rest;
static Machine mach, machWas;   // la ficha que se esta cambiando y como estaba
static bool machOn, machHad;     // con ficha o sin ella, ahora y antes
static int mSel;
static bool touchLater;         // el tiempo de la ultima serie aun no esta en la SD
static bool restDirty;          // el descanso elegido aun no esta guardado en la SD
static int calm;                // cuadros sin aceptar otra confirmacion: un doble toque no cuenta dos veces
static bool restOver;           // se acabo mirando la pantalla de descanso: pasa solo a la serie
// Donde se quedo cada persona, para turnarse en el mismo entreno.
static struct { int id, day; Screen scr; int rt, exi, setNo, row; SetRec cur; Pins base; bool curSaved; Rest rest; } seat[MAX_PROFILES];
static int slide;               // la misma pantalla con otro contenido: 1 entra por la derecha, -1 por la izquierda
static int repPage = -1;        // pagina del teclado de repeticiones; -1 = la de las repeticiones puestas
static int popW, popNode = -1, popT, stamp, cheer; // cuadros que quedan de cada celebracion
static bool stampRec;
static int duck;                // cuadros que le quedan a la musica por debajo de la fanfarria de un record
static bool pinStill = true;    // los discos ya estan en su sitio: al entrar en la pantalla de discos no se mueven
static int kickT, kickPin;      // el brazo de la maquina acusa el golpe del disco
static float kickA;
static Screen dBack = HOME;     // a donde vuelve el diario
static struct { int sets, reps, recs, secs, points, before, page, at; bool all, cali; BlockDone blk[MAX_EX]; int mins[2], rungs[2], laps; float vol, volBefore; char name[NAME_LEN]; Perf ex[MAX_EX]; } done_; // resumen del entreno
static Work wk;                 // el bloque de calistenia en marcha
static long long clockMs(void) { return osGetTime(); }
static bool sound; // hay chip de sonido disponible
static volatile bool woke;

static const Text DAYS[] = {TX_LUNES, TX_MARTES, TX_MIERCOLES, TX_JUEVES, TX_VIERNES, TX_SABADO, TX_DOMINGO};
static const Text DAYS3[] = {TX_LUN, TX_MAR, TX_MIE, TX_JUE, TX_VIE, TX_SAB, TX_DOM};
static const Text MONTHS[] = {TX_ENE, TX_FEB, TX_MAR_MES, TX_ABR, TX_MAY, TX_JUN, TX_JUL, TX_AGO, TX_SEP, TX_OCT, TX_NOV, TX_DIC};
static const Text LONG_MONTHS[] = {TX_ENERO, TX_FEBRERO, TX_MARZO, TX_ABRIL, TX_MAYO, TX_JUNIO, TX_JULIO, TX_AGOSTO, TX_SEPTIEMBRE, TX_OCTUBRE, TX_NOVIEMBRE, TX_DICIEMBRE};
static int monthOf(int dd) { int y, m, d; civilFromDay(dd, &y, &m, &d); return dd - d + 1; } // dia 1 de su mes
static int monthAfter(int first, int n) { // dia 1 del mes siguiente (1) o del anterior (-1)
    return monthOf(n > 0 ? first + 31 : first - 1);
}

static int toastN;             // avisos dados
static bool toastFull;         // el de que no caben mas discos
static void say(bool bad, const char *s) {
    toastN++;
    snprintf(toast, sizeof toast, "%s", s);
    toastFrames = bad ? 240 : 150;
    toastBad = bad;
    toastFull = false;
    toastAge = 0;
}
static char later[2][160];  // avisos largos al abrir: salen de uno en uno, ya en la app
static int laterN;
static void sayLater(const char *m) { if (laterN < 2) snprintf(later[laterN++], sizeof *later, "%s", m); }
static void saved(bool ok) { if (!ok) { say(true, T(TX_NO_SE_HA_GUARDADO_REVISA_LA)); toastFrames = 540; } }
static void dateStr(int d, char *b, size_t n) {
    int y, m, dd;
    civilFromDay(d, &y, &m, &dd);
    if (d == today) snprintf(b, n, T(TX_HOY));
    else if (d == today - 1) snprintf(b, n, T(TX_AYER));
    else snprintf(b, n, "%s %d %s", T(DAYS3[weekday(d)]), dd, T(MONTHS[m - 1]));
}
static Routine *R_(void) { return planOf(day, rt); }
static Exercise *E_(void) { return &R_()->ex[exi]; }
static const Exercise *load_(void) { // el mismo, con la barra que lleva la serie en pantalla
    static Exercise x;
    if (E_()->eq != EQ_BAR) return E_();
    x = withBar(E_(), cur.bar);
    return &x;
}

// ---------- Entrenador: lo que dice ----------
enum { SAYW = 226, SAYN = N_FRASE_CONSEJO + N_FRASE_DATO + N_FRASE_CHISTE, RESTN = N_DESCANSO_CONSEJO + N_DESCANSO_DATO + N_DESCANSO_CHISTE, DECKN = SAYN > RESTN ? SAYN : RESTN };
static const struct { Text first; int n, kind; } SAY[] = {{TX_FRASE_CONSEJO_01, N_FRASE_CONSEJO, SAY_TIP}, {TX_FRASE_DATO_01, N_FRASE_DATO, SAY_FACT}, {TX_FRASE_CHISTE_01, N_FRASE_CHISTE, SAY_QUOTE}},
    REST_SAY[] = {{TX_DESCANSO_CONSEJO_01, N_DESCANSO_CONSEJO, SAY_TIP}, {TX_DESCANSO_DATO_01, N_DESCANSO_DATO, SAY_FACT}, {TX_DESCANSO_CHISTE_01, N_DESCANSO_CHISTE, SAY_QUOTE}};
static struct { char s[3][96]; int lines, len, n, wait, kind; } talk; // n: letras ya escritas
typedef struct { int at, n; u8 order[DECKN]; } Deck; // baraja de frases
static Deck sayDeck = {-1, SAYN}, restDeck = {-1, RESTN};
static int catN;
static int pickTab;            // 0, normal; 1, calistenia; 2, cardio: solo un aviso, no guarda nada
static bool coachHere(void) { return scr == RESTORE ? false : scr == PROF || scr == ROUTS || (scr == CATAL && !catN) || scr == HOME || scr == MAP || (scr == SYNC && pExportCoach(netOk)) || scr == DONE || scr == NEWS || scr == REST || scr == FORMATO || (scr == PICK && pickTab == 2) || (scr == BLOCK && wk.state == WK_DONE) || (scr == GAME && gameView().step == GS_RESULT); }
static int letters(const char *s) { int n = 0; for (; *s; s++) n += ((unsigned char)*s & 0xC0) != 0x80; return n; }
void speak(int kind, const char *fmt, ...) {
    char b[200], line[200] = "";
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    memset(&talk, 0, sizeof talk);
    talk.kind = kind;
    for (char *save, *w = strtok_r(b, " ", &save); w; w = strtok_r(NULL, " ", &save)) { // reparte en lineas
        char t[200];
        snprintf(t, sizeof t, "%.120s%s%.60s", line, *line ? " " : "", w);
        if (*line && textW(F16, t) > (talk.lines ? SAYW - 24 : SAYW) && talk.lines < 2) {
            snprintf(talk.s[talk.lines++], 96, "%.95s", line);
            snprintf(line, sizeof line, "%.60s", w);
        } else strcpy(line, t);
    }
    snprintf(talk.s[talk.lines++], 96, "%.95s", line);
    for (int i = 0; i < talk.lines; i++) talk.len += letters(talk.s[i]);
}
// Va sacando todas las frases en orden al azar, sin repetir hasta que se acaban.
static int draw1(Deck *d) {
    if (d->at < 0 || d->at >= d->n) {
        u32 r = (u32)time(NULL) * 2654435761u + tick;
        int last = d->at < 0 ? -1 : d->order[d->n - 1];
        for (int i = 0; i < d->n; i++) d->order[i] = i;
        for (int i = d->n - 1; i > 0; i--) {
            r = r * 1664525u + 1013904223u;
            int k = (r >> 16) % (i + 1), t = d->order[i];
            d->order[i] = d->order[k];
            d->order[k] = t;
        }
        if (d->order[0] == last) { d->order[0] = d->order[1]; d->order[1] = last; }
        d->at = 0;
    }
    return d->order[d->at++];
}
static void speakNext(void) {
    int i = draw1(scr == REST ? &restDeck : &sayDeck), g = 0;
    for (; g < 2 && i >= (scr == REST ? REST_SAY : SAY)[g].n; g++) i -= (scr == REST ? REST_SAY : SAY)[g].n;
    speak((scr == REST ? REST_SAY : SAY)[g].kind, "%s", T((scr == REST ? REST_SAY : SAY)[g].first + i));
}
// Las de cada momento: una al azar, sin repetir la ultima.
static const char *oneOf(Text first, int n) {
    static int last = -1;
    int i = (((u32)time(NULL) * 2654435761u + tick * 40503u) >> 8) % n;
    if ((int)first + i == last) i = (i + 1) % n;
    last = first + i;
    return T(first + i);
}
#define ONE(g) oneOf(TX_##g##_01, N_##g)
static int halfDone(int r) { return leftHalf(trainDay(), r); }
static void greet(Screen from) {
    static int hello = -1; // perfil al que ya se ha saludado
    if (scr == PROF) speak(SAY_QUOTE, nProfiles > 1 ? T(TX_DICE_DECID_QUIEN_VA_PRIMERO_LOS) : T(TX_DICE_VIENES_CON_ALGUIEN_ANADE_SU));
    else if (scr == SYNC) pExportSay(true);
    else if (scr == ROUTS) speak(SAY_QUOTE, "%s", T(nRoutines >= MAX_ROUTINES ? TX_RU_COACH_LLENO : nRoutines == 1 ? TX_RU_COACH_UNA : TX_RU_COACH_VARIAS));
    else if (scr == CATAL || scr == FORMATO || scr == BLOCK) ; // ya lo han dicho ellas
    else if (scr == DONE) {
        if (done_.recs > 1) speak(SAY_QUOTE, T(TX_DICE_RECORDS_EN_UN_DIA_CASI_SE_ME), done_.recs);
        else if (done_.recs) speak(SAY_QUOTE, "%s", ONE(FRASE_DONE_REC));
        else if (done_.cali && done_.mins[1] - done_.mins[0] + done_.rungs[1] - done_.rungs[0] == 1) speak(SAY_QUOTE, "%s", T(TX_RE_FALLO_1));
        else speak(SAY_QUOTE, "%s", ONE(FRASE_DONE));
    } else if (scr == REST) {
        if (stampRec && popOn()) speak(SAY_QUOTE, "%s", ONE(FRASE_REC));
        else speakNext();
    } else if (scr == MAP) {
        if (cheer) {
            speak(SAY_QUOTE, "%s", ONE(FRASE_EXERCISE));
        } else if (from == BRIEF || from == COUNT) speak(SAY_QUOTE, routineSetsDone(day, R_()) ? T(TX_DICE_POR_AQUI_LO_DEJASTE_SIGUE) : R_()->n == 1 ? T(TX_DICE_UN_SOLO_EJERCICIO_HOY_NO_HAY) : R_()->cali && blkCount(R_()) > 1 ? T(TX_BK_DICE_BLOQUES) : R_()->cali ? T(TX_BK_DICE_BLOQUE) : T(TX_DICE_EJERCICIOS_EMPIEZA_POR_EL), R_()->cali ? blkCount(R_()) : R_()->n);
        else speakNext();
    } else if (scr == HOME) {
        if (hello == profiles[active].id && from != DONE) { speakNext(); return; }
        hello = profiles[active].id;
        const char *who = profiles[active].name;
        int r = nextRoutine(today), did = halfDone(r), last = lastTrainDay(today);
        const Routine *q = planOf(trainDay(), r);
        time_t now = time(NULL);
        int h = localtime(&now)->tm_hour;
        if (!nSets) speak(SAY_QUOTE, T(TX_DICE_TE_DOY_LA_BIENVENIDA_A_LA), who);
        else if (did && plannedSets(q) - did == 1) speak(SAY_QUOTE, T(TX_DICE_TE_QUEDA_UNA_SERIE_UNA_NO_ME), who);
        else if (did && q->cali) { int n = blkCount(q) - blocksDone(trainDay(), q); speak(SAY_QUOTE, TN(TX_BK_DICE_QUEDAN, n), n, who); }
        else if (did) speak(SAY_QUOTE, T(TX_DICE_TE_QUEDAN_SERIES_NO_SE_VAN_A), plannedSets(q) - did, who);
        else if (trained(today, NULL)) speak(SAY_QUOTE, T(TX_DICE_POR_HOY_HAS_CUMPLIDO), who);
        else if (last >= 0 && today - last > 3) {
            if (tick % 5 == 0) speak(SAY_QUOTE, T(TX_DICE_DIAS_SIN_VERTE_LAS_PESAS), today - last, who);
            else speak(SAY_QUOTE, ONE(FRASE_BACK), who);
        }
        else if (last == today - 1) speak(SAY_QUOTE, T(TX_DICE_AYER_CUMPLISTE_HOY_NO_LO), who);
        else if (tick % 3) speak(SAY_QUOTE, h >= 5 && h < 9 && tick % 3 == 1 ? T(TX_FRASE_EARLY_01) : (h >= 20 || h < 5) && tick % 3 == 1 ? T(TX_FRASE_NIGHT_01) : ONE(FRASE_HELLO), who);
        else speak(SAY_QUOTE, h < 13 ? T(TX_DICE_BUENOS_DIAS_EL_CAFE_ANTES_LAS) : h < 20 ? T(TX_DICE_BUENAS_TARDES_A_VER_QUE_TRAES) : T(TX_DICE_BUENAS_NOCHES_UNA_SESION), who);
    }
}
static void talkTick(void) { // una vez por cuadro
    if (scr == NEWS || (scr == DONE && done_.page == 2)) return; // ahi no hay bocadillo
    if (talk.n < talk.len) { if (tick % 3 == 0 && ++talk.n % 3 == 1) sfxPlay(SFX_TALK, 0.88f + talk.n * 7 % 11 * 0.025f); }
    else if (++talk.wait > 780) speakNext();
}

// ---------- Teclado (se abre fuera del dibujado) ----------
enum { KB_NONE, KB_ADD, KB_RENAME, KB_BODY, KB_STEPS, KB_WATER, KB_NOTES, KB_LIST, KB_EXTRA, KB_EMPTY, KB_RNEW, KB_RNAME, KB_FIND, KB_NOTE, KB_SECS };
static int kbAt; // la serie o el lado que se escribe
static int kb;
// Los signos que las letras de la app no tienen saldrian como "?": el teclado lo dice y deja corregirlos.
static SwkbdCallbackResult checkSigns(void *user, const char **msg, const char *b, size_t n) {
    static char out[96];
    (void)user; (void)n;
    int none = C2D_FontGetInfo(font[F16])->alterCharIndex;
    for (const u8 *p = (const u8 *)b; *p;) {
        u32 code;
        ssize_t k = decode_utf8(&code, p);
        if (k <= 0) break;
        if (code != '?' && C2D_FontGlyphIndexFromCodePoint(font[F16], code) == none) {
            snprintf(out, sizeof out, T(TX_NO_TENGO_EL_SIGNO_BORRALO), (int)k, (const char *)p);
            *msg = out;
            return SWKBD_CALLBACK_CONTINUE;
        }
        p += k;
    }
    return SWKBD_CALLBACK_OK;
}
static void setWeight(int w) {
    cur.w = w;
    cur.pins = baseLoad;
    moveLoad(load_(), w, &cur.pins);
}
static void ruKeyboard(int k);
static void holdTyped(int v);
static void runKeyboard(void) {
    SwkbdState s;
    char b[320] = "";
    int k = kb;
    kb = KB_NONE;
    if (k == KB_LIST) {
        swkbdInit(&s, SWKBD_TYPE_NORMAL, 2, 300);
        swkbdSetHintText(&s, T(TX_PESOS_O_CADA));
        swkbdSetInitialText(&s, weightsText(&mach, b, sizeof b));
        swkbdSetButton(&s, SWKBD_BUTTON_LEFT, T(TX_CANCELAR), false);
        swkbdSetButton(&s, SWKBD_BUTTON_RIGHT, T(TX_GUARDAR), true);
        swkbdSetValidation(&s, SWKBD_NOTEMPTY_NOTBLANK, 0, 0);
        if (swkbdInputText(&s, b, sizeof b) == SWKBD_BUTTON_RIGHT && !parseWeights(b, &mach)) say(true, T(TX_NO_ENTIENDO_ESOS_PESOS));
        return;
    }
    if (k == KB_ADD || k == KB_RENAME) {
        swkbdInit(&s, SWKBD_TYPE_NORMAL, 2, 12);
        swkbdSetHintText(&s, T(TX_NOMBRE));
        if (k == KB_RENAME) swkbdSetInitialText(&s, profiles[prSel].name);
        swkbdSetButton(&s, SWKBD_BUTTON_LEFT, T(TX_CANCELAR), false);
        swkbdSetButton(&s, SWKBD_BUTTON_RIGHT, T(TX_GUARDAR), true);
        swkbdSetValidation(&s, SWKBD_NOTEMPTY_NOTBLANK, SWKBD_FILTER_CALLBACK, 0);
        swkbdSetFilterCallback(&s, checkSigns, NULL);
        if (swkbdInputText(&s, b, sizeof b) != SWKBD_BUTTON_RIGHT) return;
        bool ok = k == KB_ADD ? addProfile(b) : renameProfile(prSel, b);
        if (ok && k == KB_ADD) prSel = nProfiles - 1;
        saved(ok);
        return;
    }
    if (k == KB_RNEW || k == KB_RNAME || k == KB_FIND || k == KB_NOTE) { ruKeyboard(k); return; }
    Diary d = diaryGet(dDay);
    if (k == KB_NOTES) {
        swkbdInit(&s, SWKBD_TYPE_NORMAL, 2, 60);
        swkbdSetHintText(&s, T(TX_NOTAS_DEL_DIA));
        swkbdSetInitialText(&s, d.notes);
        swkbdSetValidation(&s, SWKBD_ANYTHING, SWKBD_FILTER_CALLBACK, 0);
        swkbdSetFilterCallback(&s, checkSigns, NULL);
    } else {
        swkbdInit(&s, SWKBD_TYPE_NUMPAD, 2, 6);
        if (k != KB_STEPS && k != KB_SECS) swkbdSetNumpadKeys(&s, lang == EN ? '.' : ',', 0);
        swkbdSetHintText(&s, k == KB_WATER ? T(TX_LITROS) : k == KB_STEPS ? T(TX_PASOS) : k == KB_SECS ? T(TX_CA_SEGUNDOS) : T(TX_KILOS));
    }
    swkbdSetButton(&s, SWKBD_BUTTON_LEFT, T(TX_CANCELAR), false);
    swkbdSetButton(&s, SWKBD_BUTTON_RIGHT, T(TX_GUARDAR), true);
    if (swkbdInputText(&s, b, sizeof b) != SWKBD_BUTTON_RIGHT) return;
    if (k == KB_NOTES) snprintf(d.notes, sizeof d.notes, "%s", b);
    else {
        int v = -1;
        if (*b && (!parseDec(b, &v) || (k != KB_STEPS && v > 99900))) { say(true, T(TX_NO_ENTIENDO_ESE_NUMERO)); return; }
        if (k == KB_EXTRA) { mach.extra = v < 0 ? 0 : v > 10000 ? 10000 : v; return; }
        if (k == KB_EMPTY) { mach.empty = v < 0 ? 0 : v > 99900 ? 99900 : v; return; }
        if (k == KB_SECS) { if (v >= 100) holdTyped(v / 100); return; }
        if (k == KB_BODY) d.weight = v;
        if (k == KB_WATER) d.water = v;
        if (k == KB_STEPS) d.steps = v < 0 ? -1 : v / 100;
    }
    saved(diaryPut(&d));
}

// ---------- Cambios de pantalla ----------
// ---------- Cronometro ----------
static void startNow(void) { // la hora se mira una vez: a medianoche, las series y el entreno quedan en el mismo dia
    long long t = now();
    day = (int)(t / 86400);
    saved(startSession(R_()->name, t));
}
static bool running(void) { // este entreno, con el cronometro en marcha
    Session *s = runningSession();
    return s && day == s->day && !strcmp(s->routine, R_()->name);
}
static bool resting(void) { return rest.end && rest.day == day && rest.rt == rt && rest.exi == exi && running(); }
static int restLeft(void) { // segundos que quedan, hacia arriba
    long long ms = rest.end - (long long)osGetTime();
    return ms <= 0 ? 0 : (ms + 999) / 1000;
}

static bool hasRir(const Exercise *e) { return e->rirMin > 0 || e->rirMax < 4; }
static void goalReps(const Exercise *e, int set, int *lo, int *hi) {
    bool p = set <= e->nPlan;
    *lo = p ? e->planR[set - 1] : e->repMin;
    *hi = p ? e->planR[set - 1] : e->repMax;
}
// Marca de partida que viene en la rutina, para quien aun no tiene historial.
// «8-10 reps», «30-45 s», «8 reps por lado». per: tambien si es por lados.
static const char *goalText(const Exercise *e, int set, bool per, char *b, size_t n) {
    int lo, hi;
    char x[16], y[16];
    goalReps(e, set, &lo, &hi);
    if (!e->timed) {
        if (lo == hi) snprintf(b, n, lo == 1 ? T(TX_REP) : T(TX_REPS), lo);
        else snprintf(b, n, T(TX_REPS_V2), lo, hi);
    } else if (lo == hi) snprintf(b, n, "%s", fmtSecs(lo, x));
    else if (hi < 60) snprintf(b, n, "%d-%d s", lo, hi);
    else snprintf(b, n, "%s - %s", fmtSecs(lo, x), fmtSecs(hi, y));
    if (per && e->sides) { size_t k = strlen(b); snprintf(b + k, n - k, " %s", T(TX_IT_POR_LADO)); }
    return b;
}
static bool planMark(const Exercise *e, int set, SetRec *out) {
    if (set > e->sets) set = e->sets; // una de mas pide lo de la ultima
    if (set > e->nPlan) return false;
    memset(out, 0, sizeof *out);
    strcpy(out->ex, e->name);
    strcpy(out->code, e->code);
    out->set = set;
    out->w = e->planW[set - 1];
    out->bar = barOf(e);
    *(e->timed ? &out->secs : &out->reps) = e->planR[set - 1];
    out->rir = hasRir(e) ? e->rirMin : 2;
    return true;
}
// De que parte cada serie: de la ultima vez, aunque fuera en otra rutina. Pero la primera vez en esta manda
// lo que pone la rutina, si pide otro peso. Los kilos a cero cuentan como sin escribir, salvo con el peso del cuerpo.
static SetRec *startMark(const Routine *q, const Exercise *e, int set, int before, SetRec *plan) {
    SetRec *p = previousMark(before, exKey(e), set);
    if (!planMark(e, set, plan)) return p;
    if (!p) return plan;
    if (e->eq == EQ_PRIME || p->w == plan->w || (!plan->w && e->eq != EQ_BODY) || doneIn(before, q->name, exKey(e))) return p;
    return plan;
}
static bool sideB;              // en un ejercicio por lados: las repeticiones que se tocan son las del segundo
static void holdReset(void);
// Lo que se ha puesto en una serie sin apuntarla: al volver al mapa y entrar otra vez, sigue ahi. Solo la ultima.
static struct { int id, day, set; char routine[NAME_LEN], ex[NAME_LEN]; SetRec cur; } draft;
static void keepDraft(void) {
    if (curSaved || E_()->timed || !nRoutines) return;
    draft.id = profiles[active].id; draft.day = day; draft.set = setNo;
    strcpy(draft.routine, R_()->name); strcpy(draft.ex, exKey(E_()));
    draft.cur = cur;
}
static void loadSet(void) {
    Exercise *e = E_();
    sideB = false;
    SetRec *s = findSet(day, R_()->name, exKey(e), setNo);
    curSaved = s != NULL;
    repPage = -1;
    if (s) { cur = *s; fixLoad(e, &cur); baseLoad = cur.pins; holdReset(); return; }
    if (draft.id == profiles[active].id && draft.day == day && draft.set == setNo && !strcmp(draft.routine, R_()->name) && !strcmp(draft.ex, exKey(e))) {
        draft.id = 0;
        if (draft.cur.bar == barOf(e)) { cur = draft.cur; fixLoad(e, &cur); baseLoad = cur.pins; holdReset(); return; }
    }
    memset(&cur, 0, sizeof cur);
    cur.day = day;
    cur.set = setNo;
    strcpy(cur.routine, R_()->name);
    strcpy(cur.ex, e->name);
    strcpy(cur.code, e->code);
    cur.bar = barOf(e);
    int hi;
    goalReps(e, setNo, &cur.reps, &hi);
    cur.rir = hasRir(e) ? e->rirMin : 2;
    SetRec plan, *from = setNo > e->sets ? NULL : startMark(R_(), e, setNo, day, &plan); // una de mas, como la anterior
    if (!from && setNo > 1) from = findSet(day, R_()->name, exKey(e), setNo - 1);
    if (from) { cur.w = from->w + (from->bar ? cur.bar - from->bar : 0); cur.pins = from->pins; cur.reps = from->reps; cur.rir = from->rir; }
    if (e->timed) cur.reps = 0; // los segundos, cuando se hagan
    fixLoad(e, &cur);
    baseLoad = cur.pins;
    holdReset();
}
// La pantalla donde se hace la serie que toca.
static Screen setScreen(void) { return E_()->fmt ? BLOCK : E_()->timed ? TIMED : E_()->eq == EQ_PRIME && !curSaved && !cur.w ? PINS : SETS; }
static void openBlock(void);
static int tryNo = -1, tryReps; // el dia que ha dicho que no, y las que lleva puestas
static const SetRec *trySet(void) { for (int i = 0; i < R_()->n; i++) { const SetRec *s = findSet(day, R_()->name, exKey(&R_()->ex[i]), TRY_SET); if (s) return s; } return NULL; }
static const Exercise *tryEx(void) { const Exercise *e = tryDue(day, R_()); const SetRec *s = trySet(); for (int i = 0; s && i < R_()->n; i++) if (!strcmp(exKey(&R_()->ex[i]), setKey(s))) return &R_()->ex[i]; return e; }
static void openTry(void) {
    const SetRec *s = trySet(), *best = bestSet(exKey(tryEx()), -1);
    tryReps = s ? s->reps : best && !best->w ? best->reps : 5;
    calm = 30;
    scr = TRY;
}
// ---------- Cambiar el entreno en marcha, solo para hoy ----------
static bool liveAdd;            // se añade desde el mapa, sin pasar por la lista
static bool mapAdd;             // en el mapa, elegido el circulo de añadir
static void ruSaid(int r);
static bool moreSets(void) { const Exercise *e = E_(); return running() && !e->fmt && e->sets < MAX_SETS && lastDone(day, R_()->name, exKey(e)) >= e->sets && setsDone(day, R_(), e) >= e->sets; } // ya estan todas: cabe una mas
static void extraSet(void) { // aun no cuenta: solo si se apunta
    setNo = E_()->sets + 1;
    row = 0;
    calm = TN + 30;
    loadSet();
    scr = setScreen();
}
static bool growSet(void) { // se va a apuntar la de mas: el entreno de hoy tiene una serie mas
    static Routine q;
    q = *R_();
    Exercise *e = &q.ex[exi];
    if (e->nPlan == e->sets && e->nPlan) { e->planW[e->nPlan] = e->planW[e->nPlan - 1]; e->planR[e->nPlan] = e->planR[e->nPlan - 1]; e->nPlan++; }
    e->sets++;
    return planPut(day, rt, &q);
}
static int exOf(const Routine *r, const char *key) { for (int i = 0; i < r->n; i++) if (!strcmp(exKey(&r->ex[i]), key)) return i; return -1; }
static void openExercise(int i) {
    Screen was = scr;
    if (day == today && tryNo != day && running() && tryDue(day, R_())) { exi = i; openTry(); return; }
    exi = blockFirst(R_(), i);
    setNo = 1;
    if (E_()->fmt) {
        loadSet();
        if (resting() && rest.set == 1) scr = REST; else openBlock();
        return;
    }
    while (setNo < E_()->sets && findSet(day, R_()->name, exKey(E_()), setNo)) setNo++;
    row = 0;
    loadSet();
    if (resting() && rest.set == setNo) { scr = REST; return; } // el descanso seguia corriendo
    scr = setScreen();
    if (scr == SETS && was != SETS) calm = TN + 30; // un toque de mas al entrar no la apunta
}
static void openMap(void) {
    exi = 0;
    while (exi < R_()->n - 1 && setsDone(day, R_(), E_()) >= E_()->sets) exi++;
    scr = MAP;
}
static void addName(const char *s) {
    for (int i = 0; i < nNames; i++) if (!strcmp(exNames[i], s)) return;
    if (nNames < 256) strcpy(exNames[nNames++], s);
}
static void addExtras(int from) { // con la clave con la que se entrena, si se entrena
    for (int i = nExtras - 1; i >= 0 && extras[i].day >= from; i--) {
        if (extras[i].total <= 0) continue;
        const Card *c = cardFor(extras[i].code);
        const char *key = extras[i].code;
        for (int r = 0; c && r < nRoutines; r++) for (int k = 0; k < routines[r].n; k++) if (cardOf(&routines[r].ex[k]) == c) key = exKey(&routines[r].ex[k]);
        for (int k = 0, n = exerciseCount(); c && key == extras[i].code && k < n; k++) if (cardFor(exerciseKey(k)) == c) key = exerciseKey(k);
        addName(key);
    }
}
static void buildNames(void) {
    nNames = 0;
    addExtras(today - 6); // lo de esta semana, delante
    for (int r = 0; r < nRoutines; r++) for (int i = 0; i < routines[r].n; i++) addName(exKey(&routines[r].ex[i]));
    static const char *old[256]; // ejercicios de rutinas anteriores
    for (int i = 0, n = exerciseNames(old, 256); i < n; i++) addName(old[i]);
    addExtras(0);
}
static bool saveMach(void) { // la ficha se guarda al salir de su pantalla, o si se duerme o se va a HOME
    if (machOn == machHad && (!machOn || !memcmp(&mach, &machWas, sizeof mach))) return true;
    bool ok = machOn ? putMachine(&mach) : dropMachine(mach.ex);
    if (ok) { machHad = machOn; machWas = mach; }
    return ok;
}
static void ruKeep(void);
static void blockKeep(void);
static bool gamesHere;  // los de memoria son los del perfil abierto
static void otherGames(void) { gamesForget(); whoForget(); gamesHere = false; }
static void useGames(void);
static bool firstOwed;         // falta la pantalla que enseña de una vez lo ganado antes de la 1.1
static void goldNow(void) {
    useGames();
    bool all = nGames > 0;
    for (int i = 0; i < nGames; i++) all &= gameBest(games[i]->id).medal == 3;
    logroGold(all);
}
static void levelReady(void) { // la cuenta entera son 0,2 s: al cargar o al cambiar de persona
    goldNow();
    logroSync();
    firstOwed = logroFirst();
}
static bool gamesStuck; // no se pudo guardar un record: no insiste a cada cuadro
static void saveRest(void) {
    if ((gamesDirty() && !gamesSave()) || (whoDirty() && !dataLost && !whoSave())) { if (!gamesStuck) say(true, T(TX_NO_SE_PUEDE_ESCRIBIR_EN_LA)); gamesStuck = true; } else gamesStuck = false; // lo que se deja para luego: diario, segundos de descanso y tiempo del entreno
    if (scr == MACH) saved(saveMach());
    ruKeep();
    saved(diaryFlush());
    saved(extrasFlush());
    if (scr == BLOCK) blockKeep();
    if (touchLater && runningSession()) saved(touchSession(now()));
    touchLater = false;
    if (restDirty) saved(saveSettings());
    restDirty = false;
    if (logroOwes()) saved(logroKeep());
}
// Abre otro perfil. Devuelve false (y avisa) si no se puede.
static bool useProfile(int i) {
    int was = profiles[active].id;
    saveRest(); // antes de cambiar de ajustes
    char err[160];
    if (!openProfile(i, err, sizeof err)) { say(true, err); return false; }
    ruDirty = liveAdd = false;
    ruDay = -1;
    extraForget();
    buildNames();
    if (err[0]) { say(true, err); toastFrames = 540; }
    closeForgotten(time(NULL));
    if (profiles[active].id == was) return true;
    otherGames();
    levelReady();
    rest.end = 0; // cada persona lleva su descanso, guardado en su sitio
    for (int k = 0; k < MAX_PROFILES; k++) if (seat[k].id == profiles[active].id) rest = seat[k].rest;
    return true;
}
static void leaveSeat(void) {
    int f = -1;
    for (int i = 0; i < MAX_PROFILES; i++) if (seat[i].id == profiles[active].id) f = i;
    for (int i = 0; i < MAX_PROFILES && f < 0; i++) { // sitio libre o de un perfil que ya no esta
        bool live = false;
        for (int p = 0; p < nProfiles; p++) live |= profiles[p].id == seat[i].id;
        if (!live) f = i;
    }
    if (f < 0) return;
    seat[f].id = profiles[active].id;
    seat[f].day = day;
    seat[f].scr = scr == DONE ? MAP : scr == PROF ? HOME : scr;
    seat[f].rt = rt;
    seat[f].exi = exi;
    seat[f].setNo = setNo;
    seat[f].row = row;
    seat[f].cur = cur;
    seat[f].base = baseLoad;
    seat[f].curSaved = curSaved;
    seat[f].rest = rest;
}
// Pasa el turno a la siguiente persona sin salir del entreno.
static void dropDisc(void) { // si se suelta sin querer, el disco vuelve a su pin
    if (dragDisc >= 0 && dragFrom >= 0) { cur.pins.n[dragFrom][dragDisc]++; cur.w = loadWeight(load_(), &cur.pins); baseLoad = cur.pins; }
    dragDisc = -1;
    if (toastFull && toastFrames > 11) toastFrames = 11; // ese aviso es de los discos: se va con ellos
}
static void nextPerson(void) {
    if (nProfiles < 2) { say(false, T(TX_ANADE_OTRO_PERFIL_EN_EL)); return; }
    char exName[NAME_LEN], rtName[NAME_LEN], msg[96];
    strcpy(exName, exKey(E_()));
    strcpy(rtName, R_()->name);
    Screen was = scr;
    bool timed = running(), live = day == trainDay(); // o apuntando de memoria otra fecha
    dropDisc();
    leaveSeat();
    if (!useProfile((active + 1) % nProfiles)) return;
    slide = 1;
    repPage = -1;
    cheer = stamp = 0;
    popStop();
    if (!toastBad || toastFrames <= 0) {
        snprintf(msg, sizeof msg, T(TX_TURNO_DE), profiles[active].name);
        say(false, msg);
    }
    if (live) day = trainDay();
    for (int i = 0; i < MAX_PROFILES; i++) // si ya estaba entrenando, sigue donde lo dejo; HOME: salio por Perfiles, sin sitio
        if (seat[i].id == profiles[active].id && seat[i].day == day && seat[i].rt < nRoutines && seat[i].exi < planOf(day, seat[i].rt)->n && seat[i].scr != PICK && seat[i].scr != HOME) {
            rt = seat[i].rt;
            exi = seat[i].exi;
            setNo = seat[i].setNo;
            row = seat[i].row;
            cur = seat[i].cur;
            baseLoad = seat[i].base;
            curSaved = seat[i].curSaved;
            scr = seat[i].scr;
            if ((findSet(day, cur.routine, setKey(&cur), cur.set) != NULL) != curSaved) openExercise(exi); // lo guardado manda
            return;
        }
    if (live && runningSession() && was != PICK) { // tiene su propio entreno en marcha: a la serie que le toca
        rt = nextRoutine(day);
        openMap();
        if (rest.end && rest.day == day && rest.rt == rt) exi = rest.exi;
        if (was != MAP) openExercise(exi);
        return;
    }
    rt = -1; // si no, el mismo ejercicio que la otra persona, si esta en su rutina
    for (int i = 0; i < nRoutines; i++) if (!strcmp(routines[i].name, rtName)) rt = i;
    if (rt < 0 || was == PICK) { rt = rt < 0 ? nextRoutine(day) : rt; exi = 0; scr = PICK; return; }
    openMap();
    if (timed && !running() && routineSetsDone(day, R_()) < plannedSets(R_())) startNow();
    if (was == MAP) return;
    for (int i = 0; i < R_()->n; i++) if (!strcmp(exKey(&R_()->ex[i]), exName)) { openExercise(i); return; }
}
static void go(Screen s) {
    if (s == PROF) { prSel = active; prAsk = false; }
    if (s == PICK) { day = trainDay(); rt = nextRoutine(day); }
    if (s == DIARY) { dDay = today; dTab = dRow = 0; dBack = HOME; }
    if (s == WEEK) { wStart = monthOf(today); wSel = today; }
    if (s == PROG) { buildNames(); pSel = pTop = 0; }
    if (s == CONF) pSettingsEnter();
    scr = s;
}
static long long finAt;         // se finalizo solo: a que hora; 0, ahora
static void finish(void) { // resultado del entreno que se acaba de completar
    long long at = finAt ? finAt : now();
    finAt = 0;
    rest.end = 0;
    saved(diaryFlush());
    logroSync();
    memset(&done_, 0, sizeof done_);
    snprintf(done_.name, sizeof done_.name, "%s", R_()->name);
    done_.before = lastDay(R_()->name, day);
    done_.sets = routineSetsDone(day, R_());
    done_.points = perfPoints(day, done_.before, R_());
    done_.cali = R_()->cali;
    if (done_.cali) done_.points = dayPoints(day, R_()); // no se compara con las series normales de antes
    done_.vol = routineVolume(day, R_());
    for (int i = firstOf(day); i < nSets && sets[i].day == day; i++) if (!strcmp(sets[i].routine, R_()->name)) done_.reps += sets[i].reps + (sets[i].other && !sets[i].secs ? sets[i].other : 0);
    if (done_.before >= 0) done_.volBefore = routineVolume(done_.before, planOf(done_.before, rt));
    for (int i = 0; i < R_()->n; i++) {
        done_.ex[i] = perfOf(day, done_.before, R_()->name, &R_()->ex[i]);
        done_.recs += done_.ex[i].record = exMedal(exKey(&R_()->ex[i])) != NULL; // las medallas de hoy: la misma cuenta que «Lo que has ganado»
    }
    for (int i = 0, k = 0; done_.cali && i < R_()->n; i += blockLen(R_(), i), k++) {
        const Exercise *e = &R_()->ex[i];
        BlockDone d = done_.blk[k] = blkDone(day, R_(), i);
        if (e->fmt == FM_EMOM) { done_.mins[0] += d.done * e->every; done_.mins[1] += d.of * e->every; }
        if (e->fmt == FM_LADDER) { done_.rungs[0] += d.done; done_.rungs[1] += d.of; }
        if (e->fmt == FM_CIRC) done_.laps += d.done;
    }
    pTop = 0;
    if (running()) {
        bool empty = !done_.sets || !runningSession()->last; // nada apuntado desde que empezo: ese rato no cuenta
        if (!empty) done_.secs = elapsed(runningSession(), at);
        saved(empty ? dropSession() : endSession(at));
    }
    if (!done_.sets) {
        if (!toastBad || toastFrames <= 0) say(false, T(TX_SIN_SERIES_NO_SE_HA_GUARDADO));
        homeSel = 0;
        scr = HOME;
        return;
    }
    done_.all = done_.sets >= plannedSets(R_());
    if (done_.all) saved(logroFull(day));
    if (!toastBad) toastFrames = 0;
    scr = DONE;
}
static void doneRows(void) { // el resumen de un dia de calistenia: cifras de una en una
    const char *l[4];
    char v[4][24], t[16];
    int n = 0;
    float up[4];
#define ROW_(name, ...) do { up[n] = ease(clamp01((sa - 20 - n * 31) / 34.0f)); l[n] = T(name); snprintf(v[n], sizeof *v, __VA_ARGS__); n++; } while (0)
    if (done_.reps) ROW_(TX_FIN_REPS, "%d", (int)(done_.reps * up[n] + 0.5f));
    if (done_.mins[1]) ROW_(TX_RE_MINUTOS, T(TX_RE_DE), (int)(done_.mins[0] * up[n] + 0.5f), done_.mins[1]);
    if (done_.laps) ROW_(TX_RE_VUELTAS, "%d", (int)(done_.laps * up[n] + 0.5f));
    if (done_.rungs[1] && n < 3) ROW_(TX_RE_PELDANOS, T(TX_RE_DE), (int)(done_.rungs[0] * up[n] + 0.5f), done_.rungs[1]);
    if (done_.secs) ROW_(TX_TIEMPO, "%s", fmtTime(done_.secs * up[n], t));
#undef ROW_
    for (int i = 0; i < n; i++) {
        float y = n > 3 ? 61 + i * 18.5f : 70 + i * 22;
        if (sa < 20 + i * 31) continue;
        textFit(F16, 24, y + 1, L, SOFT, l[i], 90);
        textFit(F20, 187, y - 3, R, INK, v[i], 80);
    }
}
static void trainedToday(void) {
    Diary d = diaryGet(day);
    if (d.type >= 0 && d.training[0]) return;
    d.type = 0;
    strcpy(d.training, R_()->name);
    saved(diaryLater(&d)); // la serie ya esta en la SD; esto, con la pantalla quieta
}
static void openEnd(bool all);
static bool endWait;           // primero la medalla y el logro; cuando acaben, la ventana
static void allDone(void) { // la ultima que tocaba: antes de cerrar, por si se quiere algo mas
    if (!running()) { finish(); return; }
    popNode = exi;
    popT = 0;
    scr = MAP;
    if (popOn()) endWait = true; else openEnd(true);
}
// Lo que toca al acabar un ejercicio o un bloque. En los dias de calistenia, con descanso en medio.
static void nextUp(bool fresh) {
    popNode = exi;
    popT = 0;
    int from = exi;
    bool more = false;
    for (int k = 1; k <= R_()->n && !more; k++) {
        int i = (from + k) % R_()->n;
        if (setsDone(day, R_(), &R_()->ex[i]) < R_()->ex[i].sets) { exi = i; more = true; }
    }
    scr = MAP;
    if (!R_()->cali || !more || !fresh || !running()) return;
    exi = blockFirst(R_(), exi);
    setNo = 1;
    while (!E_()->fmt && setNo < E_()->sets && findSet(day, R_()->name, exKey(E_()), setNo)) setNo++;
    row = 0;
    loadSet();
    rest = (Rest){(long long)osGetTime() + cfg.rest * 1000, cfg.rest, day, rt, exi, setNo};
    scr = REST;
}
// ¿Seguro que pesaba tanto? Solo si sube mas de un 30 % sobre el tope de otros dias y no es el salto siguiente de esa maquina o mancuerna.
static struct { bool on, ok; u64 t; int was; } jump;
static bool jumped(void) {
    logroSync();
    int was = bigJump(&cur);
    if (!was || nextWeight(load_(), was, 1) >= cur.w) return false;
    for (int k = 1; k <= E_()->sets; k++) { SetRec *q = findSet(day, cur.routine, setKey(&cur), k); if (q && q->w >= cur.w) return false; } // hoy ya se ha dicho que si
    jump.was = was;
    return true;
}
static void recordSet(void) {
    if (!cur.w && E_()->eq != EQ_BAR && E_()->eq != EQ_BODY) { say(true, T(TX_FALTA_EL_PESO)); return; }
    if (!cur.reps && !E_()->timed) { say(true, T(TX_FALTAN_LAS_REPETICIONES)); return; }
    if (E_()->sides && cur.other == (E_()->timed ? cur.secs : cur.reps)) cur.other = 0; // iguales: no se apunta aparte
    if (!jump.ok && jumped()) { jump.on = true; jump.t = osGetTime(); return; }
    jump.ok = false;
    bool fresh = !curSaved;
    if (setNo > E_()->sets && !growSet()) { saved(false); return; }
    sfxPlay(SFX_PICK, 1); // antes de escribir en la SD, que puede tardar
    if (!putSet(&cur)) { saved(false); return; }
    calm = TN + 40; // un segundo: cambio de pantalla y margen
    if (fresh) rest.end = 0; // apuntar una serie, de este ejercicio o de otro, acaba el descanso anterior
    if (running()) { runningSession()->last = elapsed(runningSession(), now()); touchLater = true; }
    bool all = routineSetsDone(day, R_()) >= plannedSets(R_());
    if (all && fresh && running()) saved(logroFull(day)); // por si se cierra la app sin contestar, y cuenta ya para su logro
    const SetRec *it = findSet(day, cur.routine, setKey(&cur), setNo);
    bool pop = popFire(&it, 1, AV_SETS, !firstOwed), rec = popMedal();
    stampRec = rec;
    trainedToday();
    if (setNo < E_()->sets) {
        setNo++;
        loadSet();
        row = 0;
        stamp = pop ? 0 : STAMP; // la medalla o el logro, en vez del sello
        if (fresh && !curSaved && running()) { // serie, descanso, serie
            rest = (Rest){(long long)osGetTime() + cfg.rest * 1000, cfg.rest, day, rt, exi, setNo};
            toastFrames = toastBad ? toastFrames : 0;
        } else say(false, rec ? T(TX_RECORD_PERSONAL) : fresh ? T(TX_SERIE_GUARDADA) : T(TX_SERIE_CORREGIDA));
        if (resting() && rest.set == setNo) { scr = REST; if (rec) cheer = HOP; }
        else { popStop(); calm = 30; } // en la pantalla de la serie no sale: el logro espera al descanso siguiente
        if (scr == REST) return;
        stamp = STAMP;
        return;
    }
    cheer = CHEER;
    if (all && fresh) { allDone(); return; }
    if (!pop) say(false, fresh ? T(TX_EJERCICIO_GUARDADO) : T(TX_SERIE_CORREGIDA));
    nextUp(fresh);
}

// ---------- Bloques de calistenia ----------
static bool wkEdit;            // es uno ya acabado, que se corrige
static bool wkBack;            // se ha abierto ya acabado
static int wkSaved;            // turnos que ya estan en series.csv
static SetRec *roundSet(int q) { return findSet(day, R_()->name, exKey(&wk.ex[wkEx(&wk, q)]), wkSet(&wk, q)); }
static void saveRound(int q) { // cada turno, una serie. Sin repeticiones no se apunta
    const Exercise *e = &wk.ex[wkEx(&wk, q)];
    SetRec *old = roundSet(q), s = {.day = day, .set = wkSet(&wk, q), .w = wk.w[wkEx(&wk, q)], .rir = hasRir(e) ? e->rirMin : 2, .bar = barOf(e)};
    *(e->timed ? &s.secs : &s.reps) = wk.reps[q];
    if (!wk.reps[q]) { if (old) saved(deleteSet(old)); return; }
    if (old && old->w == s.w && old->reps == s.reps && old->secs == s.secs) return;
    strcpy(s.routine, R_()->name);
    strcpy(s.ex, e->name);
    strcpy(s.code, e->code);
    saved(putSet(&s));
}
static void blockKeep(void) { // los turnos acabados que aun no estan en la SD
    if (wkEdit || wkSaved >= wk.round) return;
    while (wkSaved < wk.round) saveRound(wkSaved++);
    if (running()) { runningSession()->last = elapsed(runningSession(), now()); touchLater = true; }
    trainedToday();
}
static bool blockQuiet(void) { // se puede escribir sin que se note en un pitido
    if (wk.state == WK_DONE || wk.stop || (wk.fmt == FM_LADDER && wk.state == WK_RUN)) return true;
    int left = wkLeft(&wk, clockMs());
    return wk.state == WK_PLACE ? left > 5000 : left > 6000;
}
static void blockSay(void) { // al acabar
    int miss = 0, at = 0, reps, full;
    for (int q = wk.round - 1; q >= 0; q--) if (wk.miss[q]) { miss++; at = q; }
    wkDone(&wk, &reps, &full);
    wk.sel = at;
    bool less = false;
    for (int q = 0; q < wk.round; q++) less |= wk.reps[q] < wk.goal[q];
    if (wk.fmt == FM_CIRC) { wk.sel = 1; speak(SAY_QUOTE, "%s", T(wkBack ? TX_BK_DICE_REPASO : wk.ms < wk.ex[0].every * 60000 ? TX_BK_DICE_PARADO : TX_BK_DICE_VUELTA)); return; }
    if (wkBack && less) { speak(SAY_QUOTE, "%s", T(TX_BK_DICE_REPASO)); return; } // al volver a abrirlo no son todas
    if (wk.fmt == FM_LADDER && miss == 1) { speak(SAY_QUOTE, "%s", T(TX_BK_DICE_PELDANO)); return; }
    if (miss == 1) speak(SAY_QUOTE, T(TX_BK_DICE_FALLO), at + 1);
    else if (miss) speak(SAY_QUOTE, T(TX_BK_DICE_FALLOS), miss);
    else speak(SAY_QUOTE, "%s", T(wk.round < wk.rounds ? TX_BK_DICE_CORTO : TX_BK_DICE_BIEN));
}
static void openBlock(void) {
    exi = blockFirst(R_(), exi);
    setNo = 1;
    wkOpen(&wk, R_(), exi);
    const BlockRec *was = findBlock(day, R_()->name, exKey(E_()));
    wkEdit = was != NULL;
    wkBack = false;
    for (int i = 0; i < wk.n; i++) {
        SetRec plan, *p = findSet(day, R_()->name, exKey(&wk.ex[i]), 1);
        if (!p) p = startMark(R_(), &wk.ex[i], 1, day, &plan);
        wk.w[i] = p ? p->w : barOf(&wk.ex[i]);
    }
    bool circ = wk.fmt == FM_CIRC;
    for (int q = 0; q < wk.rounds && (!circ || q < wk.round + 2 * wk.n); q++) if (roundSet(q)) wk.round = q + 1; // se corto a medias: se sigue
    int kept = wk.round;
    if (circ && (was || kept)) { // un circuito cortado no se sigue: no se sabe cuanto quedaba. Se da por bueno lo apuntado
        wk.laps = was ? was->full : kept / wk.n;
        if ((wk.laps + 1) * wk.n > wk.rounds) wk.laps = wk.rounds / wk.n - 1;
        wk.round = (wk.laps + 1) * wk.n;
    }
    for (int q = 0; q < wk.round; q++) { SetRec *s = roundSet(q); wk.reps[q] = !s ? 0 : s->secs ? s->secs : s->reps; }
    wkSaved = wk.round;
    for (int q = 0; q < wk.round && wk.fmt != FM_CIRC; q++) wk.miss[q] = wk.reps[q] < wk.goal[q];
    if (was) { wk.paused = was->paused; wk.ms = was->secs * 1000; }
    else if (kept) { wk.paused = true; if (wk.fmt == FM_EMOM) wk.ms = kept * wkLen(&wk); } // la app se cerro a mitad
    pWorkEnter();
    calm = TN + 30;
    scr = BLOCK;
    if (wkEdit || wk.round >= wk.rounds || (circ && wk.round)) { wk.state = WK_DONE; wkBack = true; blockSay(); }
    else wkPlace(&wk, clockMs());
}
static void blockOver(void) { // dado por bueno
    int reps, full;
    bool fresh = !wkEdit;
    for (int q = 0; q < wk.round; q++) saveRound(q);
    for (int q = wk.round; q < wk.rounds && wk.fmt == FM_CIRC && q < wkSaved; q++) { SetRec *old = roundSet(q); if (old) saved(deleteSet(old)); } // vueltas quitadas al corregir
    wkSaved = wk.round;
    wkDone(&wk, &reps, &full);
    if (!reps && fresh) { say(false, T(TX_BK_NADA)); scr = MAP; return; }
    BlockRec b;
    memset(&b, 0, sizeof b);
    b.day = day; b.fmt = wk.fmt; b.every = wk.ex[0].every; b.plan = wk.plan; b.reps = reps; b.full = full; b.of = wk.fmt == FM_CIRC ? 0 : wk.rounds;
    if (wk.fmt == FM_CIRC && full == wk.laps) for (int q = wk.laps * wk.n; q < wk.round; q++) if (wk.ex[wkEx(&wk, q)].timed == wk.ex[0].timed) b.extra += wk.reps[q];
    b.secs = wk.ms / 1000; b.paused = wk.paused;
    strcpy(b.routine, R_()->name);
    strcpy(b.ex, wk.ex[0].name);
    strcpy(b.code, wk.ex[0].code);
    for (int i = 1; i < wk.n; i++) strcpy(b.with[i - 1], exKey(&wk.ex[i]));
    saved(putBlock(&b));
    for (int i = 0; i < wk.n && wk.wSet; i++) if (usesKg(&wk.ex[i])) saved(planWeight(R_()->name, exKey(&wk.ex[i]), wk.w[i])); // la proxima vez, con estos kilos
    if (running()) { runningSession()->last = elapsed(runningSession(), now()); touchLater = true; }
    trainedToday();
    calm = TN + 40;
    cheer = CHEER;
    rest.end = 0;
    bool all = fresh && routineSetsDone(day, R_()) >= plannedSets(R_());
    if (all && running()) saved(logroFull(day));
    logroSync();
    const SetRec *won[MAX_EX];
    for (int i = 0; i < wk.n; i++) won[i] = exMedal(exKey(&wk.ex[i]));
    bool pop = popFire(won, wk.n, wk.fmt == FM_EMOM ? AV_EMOM : wk.fmt == FM_CIRC ? AV_CIRC : AV_LADDER, !firstOwed);
    stampRec = popMedal();
    if (all) { allDone(); return; }
    if (!pop) say(false, T(TX_BK_GUARDADO));
    nextUp(fresh);
}

static void bTry(void) { // antes de los bloques, una serie al maximo. Es una serie normal: cuenta para records y para la fuerza
    const Exercise *e = tryEx();
    if (!e) { scr = MAP; return; }
    Act a = pTryBottom(tryReps, calm > 0);
    if (a.what == BK_REPS) { tryReps += a.v; tryReps = tryReps < 1 ? 1 : tryReps > 99 ? 99 : tryReps; }
    else if (a.what == BK_ATRAS) { tryNo = day; if (trySet() && resting()) scr = REST; else openExercise(exi); }
    else if (a.what == BK_BIEN) {
        SetRec s = {.day = day, .set = TRY_SET, .reps = tryReps, .rir = 2};
        strcpy(s.routine, R_()->name);
        strcpy(s.ex, e->name);
        strcpy(s.code, e->code);
        bool fresh = !trySet();
        if (!putSet(&s)) { saved(false); return; }
        runningSession()->last = elapsed(runningSession(), now());
        touchLater = true;
        trainedToday();
        calm = TN + 40;
        exi = blockFirst(R_(), exi);
        setNo = 1;
        row = 0;
        loadSet();
        if (fresh) rest = (Rest){(long long)osGetTime() + cfg.rest * 1000, cfg.rest, day, rt, exi, 1};
        const SetRec *it = trySet();
        if (!resting() || !popFire(&it, 1, AV_SETS, !firstOwed)) say(false, T(TX_SERIE_GUARDADA));
        if (resting()) scr = REST; else openExercise(exi);
    }
}

// ---------- Dibujos ----------
static const Text PIN_HARD[] = {TX_PIN_3_DURO_AL_INICIO, TX_PIN_1_DURO_EN_MEDIO, TX_PIN_2_DURO_AL_FINAL};
static void drawPrime(void) {
    char a[80], w[16];
    static const float RAD[NDISC] = {24, 22, 20, 18, 16, 14, 12};
    static float bar[3];
    float hx = 112, hy = 134, px[3] = {92, 40, 112}, py[3] = {92, 134, 178};
    float turn = kickA * sinf((KICK - kickT) * 0.55f) * kickT / KICK * (kickPin == 1 ? -1 : 1);
    for (int i = 0; kickT && i < 3; i++) { // gira alrededor del eje
        float x = px[i] - hx, y = py[i] - hy;
        px[i] = hx + x * cosf(turn) - y * sinf(turn);
        py[i] = hy + x * sinf(turn) + y * cosf(turn);
    }
    card(10, 64, 154, 142, 8, 3, BOARD, CARD_E);
    for (int i = 0; i < 3; i++) line(hx, hy, px[i], py[i], 11, INK);
    for (int i = 0; i < 3; i++) line(hx, hy, px[i], py[i], 7, CORAL);
    disc(hx, hy, 9, INK);
    disc(hx, hy, 6, CORAL);
    int max = 1, t[3];
    for (int i = 0; i < 3; i++) if ((t[i] = pinTotal(&cur.pins, i)) > max) max = t[i];
    for (int i = 0; i < 3; i++) {
        disc(px[i], py[i], 8, INK);
        disc(px[i], py[i], 6, CARD);
        float r = 0;
        for (int d = 0; d < NDISC; d++) if (cur.pins.n[i][d]) { // de frente: del grande asoma el borde; un solo contorno, el de fuera
            if (!r) disc(px[i], py[i], RAD[d], INK);
            r = r ? fminf(r - 2.8f, RAD[d]) : RAD[d] - 1.5f;
            disc(px[i], py[i], r, discColor(d));
        }
        disc(px[i], py[i], 4, INK);
        disc(px[i], py[i], 2.5f, STEEL);
    }
    Pins q = cur.pins;
    normalSplit(&q);
    if (pinsTotal(&q) && !memcmp(&q, &cur.pins, sizeof q)) {
        outline(17, 71, 50, 18, 9, 1.5f, LEAF_E, LEAF);
        text(F13, 42, 71, C, WHITE, "75/25");
    }
    for (int i = 0; i < 3; i++) {
        float y = 64 + i * 49;
        card(174, y, 212, 44, 6, 3, CARD, CARD_E);
        text(F13, 184, y + 4, L, SOFT, T(PIN_HARD[i]));
        discsText(&cur.pins, i, a, sizeof a);
        char *cut = NULL;
        if (t[i] && textW(F13, a) > 122) // muchos discos distintos: dos renglones, partidos por un +
            for (char *q = a; (q = strchr(q + 1, '+'));) { *q = 0; if (textW(F13, a) <= 116) cut = q; *q = '+'; }
        if (cut) {
            text(F13, 184, y + 28, L, INK, cut);
            *cut = 0;
            text(F13, 184, y + 17, L, INK, a);
        } else textFit(t[i] && textW(F16, a) > 118 ? F13 : F16, 184, y + 20, L, t[i] ? INK : SOFT, t[i] ? a : T(TX_VACIO), 123);
        if (t[i]) textf(F20, 378, y + 3, R, HOT, "%s kg", fmtW(t[i], w));
        rrect(308, y + 32, 70, 6, 3, TRACK);     // en que parte del recorrido aprieta
        float to = t[i] ? fmaxf(6, 70.0f * t[i] / max) : 0;
        if (scr != PINS || tT || fabsf(to - bar[i]) < 0.6f) bar[i] = to; else { bar[i] += (to - bar[i]) * 0.25f; moving = true; }
        if (bar[i] >= 1) rrect(308, y + 32, bar[i], 6, 3, SUN_E);
    }
}
static void header(const char *left, const char *mid, const char *right) {
    bool timer = (scr == MAP || scr == SETS || scr == PINS || scr == REST || scr == TIMED) && running();
    bool tag = scr == HOME || (nProfiles > 1 && (scr == PICK || scr == BRIEF || scr == MAP || scr == DIARY || scr == WEEK || scr == PROG || scr == DONE));
    headBar(left, mid, right, (timer ? HB_TIMER : 0) | (tag ? HB_NAME : 0) | (scr == HOME ? HB_BATTERY : 0));
}
// Un curl entero: brazo estirado, a medias, arriba y vuelta. u: cuadros desde que empieza; 0 si no toca.
enum { CURL = 150 };
static int curlPose(int u) { return u < 0 || u >= CURL ? M_A : u < 34 || u >= 124 ? M_DOWN : u < 42 || u >= 110 ? M_A : M_CURL; }
static int idleT; // cuadros sin tocar nada
enum { NAP = 60 * 240 };
void mascot(float x, float y) {
    bool talking = talk.n < talk.len, open = talking && tick / 7 % 2;
    bool pointing = talk.kind != SAY_QUOTE && (talking || talk.wait < 130);
    bool nap = idleT > NAP;
    int m = cheer ? M_GOOD : nap ? M_BLINK : pointing ? (open ? M_POINTT : M_POINT) : open ? M_TALK
          : tick % 223 < 7 || tick % 349 < 6 ? M_BLINK : !talking ? curlPose(tick % 480 - 300) : M_A;
    float hop = 0, k = 1 + 0.012f * sinf(tick * (nap ? 0.03f : 0.05f)); // respira
    if (cheer) {
        float t = (CHEER - cheer) % (CHEER / 4) / (CHEER / 4.0f);
        hop = cheer > CHEER / 4 ? 40 * t * (1 - t) : 0;
        k = 1 + (cheer > CHEER / 4 ? 0.05f * cosf(t * 6.2832f) * -1 : 0);
    }
    rrect(x + 27 + hop, y + 132, 78 - 2 * hop, 8, 4, SHADOW);
    float kx = 2 - k;
    C2D_DrawImageAt(C2D_SpriteSheetGetImage(sheet, m), x + 66 - 66 * kx, y + 138 - 138 * k - hop, 0, NULL, kx, k);
    if (nap) for (int i = 0; i < 3; i++) text(i ? F20 : F16, x + 96 + i * 11, y + 14 - i * 13 + 2 * sinf(tick * 0.05f + i), L, SOFT, "z");
    if (cheer > 54 && !stamp) { // con el sello delante, solo salta
        C2D_Image st = C2D_SpriteSheetGetImage(sheet, STAR);
        for (int i = 0; i < 6; i++) {
            float a = i * 1.047f + 0.4f, d = 58 + (CHEER - cheer) * 0.44f, z = 0.9f * (cheer - 54) / (CHEER - 54.0f);
            C2D_DrawImageAtRotated(st, x + 66 + d * cosf(a), y + 62 + d * sinf(a), 0, tick * 0.055f + i, NULL, z, z);
        }
    }
}
// Bocadillo: el texto se escribe letra a letra. Con Y se pasa a otra frase.
void bubble(void) {
    const char *lab[] = {NULL, T(TX_CONSEJO), T(TX_SABIAS_QUE)};
    float x = 12, y = 150, w = 246, h = 60;
    rrect(x + 3, y + 3, w, h, 9, SHADOW);
    tri(x + w - 2, y + 9, x + w - 2, y + 27, x + w + 15, y + 9, CARD_E);
    outline(x, y, w, h, 9, 2, CARD_E, CARD);
    tri(x + w - 3, y + 11, x + w - 3, y + 23, x + w + 10, y + 11, CARD);
    bool tip = lab[talk.kind] != NULL;
    int left = talk.n;
    for (int i = 0; i < talk.lines && left > 0; i++) {
        char b[96];
        int n = 0;
        const char *q = talk.s[i];
        for (; *q; q++) if (((unsigned char)*q & 0xC0) != 0x80 && ++n > left) break;
        snprintf(b, sizeof b, "%.*s", (int)(q - talk.s[i]), talk.s[i]);
        text(F16, x + 11, y + (talk.lines == 3 ? 5 : 13) + (tip ? 2 : 0) + i * 16.5f, L, INK, b);
        left -= n > left ? left : n;
    }
    if (tip) {
        float lw = textW(F13, lab[talk.kind]) + 16;
        rrect(x + 10, y - 9, lw, 16, 8, talk.kind == SAY_TIP ? LEAF : RGB(76, 58, 176));
        text(F13, x + 18, y - 9, L, WHITE, lab[talk.kind]);
    }
    if ((scr == HOME || (scr == MAP && !running()) || scr == REST) && talk.n >= talk.len) { // con el entreno en marcha, en el mapa Y es editar
        float d = tick / 24 % 2;
        disc(x + w - 15, y + h - 12 + d, 8, INK);
        text(F13, x + w - 15, y + h - 20 + d, C, WHITE, "Y");
    }
}
// Sello de "hecho" al guardar una serie.
static void drawStamp(float cx, float cy) {
    if (!stamp) return;
    int e = STAMP - stamp;
    if (!e) return; // aun no ha empezado a caer
    float up = 1 - drop(e / (float)HIT), k = e < HIT ? 1 + 0.8f * up : e < HIT + 6 ? 0.9f + (e - HIT) / 60.0f : stamp < 11 ? stamp / 11.0f : 1, r = 26 * k, sy = cy + 3 + 12 * up;
    cy -= 22 * up;
    u32 c = LEAF, d = LEAF_E;
    disc(cx + 2 + 10 * up, sy, r, SHADOW); // la sombra se junta con el sello al tocar el papel
    disc(cx, cy, r, d);
    disc(cx, cy, r * 0.88f, WHITE);
    disc(cx, cy, r * 0.78f, c);
    line(cx - r * 0.38f, cy + r * 0.02f, cx - r * 0.1f, cy + r * 0.32f, r * 0.2f, WHITE);
    line(cx - r * 0.1f, cy + r * 0.32f, cx + r * 0.4f, cy - r * 0.28f, r * 0.2f, WHITE);
    disc(cx - r * 0.38f, cy + r * 0.02f, r * 0.1f, WHITE); disc(cx - r * 0.1f, cy + r * 0.32f, r * 0.1f, WHITE); disc(cx + r * 0.4f, cy - r * 0.28f, r * 0.1f, WHITE); // puntas redondas: sin mella en la esquina
    if (e >= HIT && e < 56) {
        C2D_Image st = C2D_SpriteSheetGetImage(sheet, STAR);
        for (int i = 0; i < 5; i++) {
            float a = i * 6.2832f / 5 - 1.2f, q = 26 + (e - HIT) * 0.93f, z = (56 - e) / 46.0f * 0.8f;
            C2D_DrawImageAtRotated(st, cx + q * cosf(a), cy + q * sinf(a) * 0.8f, 0, e * 0.085f, NULL, z, z);
        }
    }
}
// Contador de series: un circulo por serie y, entre medias, los puntos del descanso.
static void setTrack(void) {
    Exercise *e = E_();
    int n = setNo > e->sets ? setNo : e->sets;
    bool pause = scr == REST;
    float gap = n > 1 ? fminf(58, 360.0f / (n - 1)) : 0, x0 = 200 - gap * (n - 1) / 2, y = 224;
    float part = pause && rest.len ? 1 - clamp01((rest.end - (long long)osGetTime()) / (rest.len * 1000.0f)) : 0;
    for (int i = 1; i <= n; i++) {
        float x = x0 + gap * (i - 1), r = i == setNo ? 12 : 10;
        bool done = findSet(day, R_()->name, exKey(e), i) != NULL, here = i == setNo;
        if (i < n && gap > 36) for (int k = 0; k < 3; k++) { // con muchas series no hay sitio entre medias
            bool on = done && (i + 1 != setNo || !pause || part * 3 >= k + 1);
            disc(x + gap * (0.36f + 0.14f * k), y, 2.5f, on ? LEAF : PEND);
        }
        if (pause && here) r += 1.5f * sinf(tick * 0.067f);
        if (stamp && stamp <= STAMP - HIT && stamp > STAMP - HIT - 23 && i == setNo - 1) r += (stamp - STAMP + HIT + 23) * 0.21f; // la que se acaba de apuntar bota
        disc(x + 1.5f, y + 1.5f, r, SHADOW);
        disc(x, y, r, here ? HOT : done ? LEAF_E : CARD_E);
        disc(x, y, r - 2, done ? LEAF : here ? SUN : CARD);
        if (done && !here) {
            line(x - 4.5f, y + 0.5f, x - 1, y + 4, 2.6f, WHITE);
            line(x - 1, y + 4, x + 5, y - 3.5f, 2.6f, WHITE);
            disc(x - 1, y + 4, 1.3f, WHITE);
        } else textf(F16, x, y - 11, C, done ? WHITE : here ? HOT : SOFT, "%d", i);
    }
}
// Una nota de varios renglones se reparte por el ejercicio: «5 de rodillas» sale en la primera mitad y «5 completas», en la segunda.
static const char *noteLine(const Exercise *e, int done) { // done: series que van antes
    static char b[NOTE_LEN];
    int lines = 1, at;
    strcpy(b, e->note);
    for (const char *p = b; *p; p++) lines += *p == '\n';
    at = done * lines / e->sets;
    char *s = b;
    for (at = at < lines ? at : lines - 1; at; at--) s = strchr(s, '\n') + 1;
    s[strcspn(s, "\n")] = 0;
    return s;
}
// La nota, en uno o dos renglones. Dice cuantos ha usado. Con draw a false solo cuenta.
static int drawNote(const Exercise *e, int done, float x, float y, float w, bool draw) {
    char b[NOTE_LEN + 4];
    snprintf(b, sizeof b, "%s", noteLine(e, done));
    int n = textW(F13, b) <= w ? 1 : 2;
    if (!draw) return n;
    if (n == 1) { text(F13, x, y, L, SOFT, b); return n; }
    while (textLines(F13, b, w) > 2) { // ni en dos: se quitan palabras del final
        char *p = strrchr(b, ' ');
        if (!p) break;
        strcpy(p, "...");
    }
    textWrap(F13, x, y, L, SOFT, b, w, 12);
    return n;
}
static void restTop(void) {
    Exercise *e = E_();
    char b[64];
    snprintf(b, sizeof b, "%d/%d", R_()->cali ? blkOf(R_(), exi) + 1 : exi + 1, R_()->cali ? blkCount(R_()) : R_()->n);
    header(b, NULL, NULL);
    C2D_ViewReset();
    C2D_ViewTranslate(0, hy);
    textFit(F16, 178, 2, C, WHITE, exName(e), 214);
    bodyView();
    card(12, 32, 246, 104, 10, 4, BOARD, CARD_E);
    if (e->fmt || (setNo == 1 && R_()->cali)) { // entre bloque y bloque
        text(F16, 26, 36, L, HOT, T(TX_BK_LUEGO));
        int more = e->fmt ? blockLen(R_(), exi) - 1 : 0;
        char name[NAME_LEN + 8];
        if (more) snprintf(name, sizeof name, "%s +%d", exName(e), more); else snprintf(name, sizeof name, "%s", exName(e));
        int wide = popBegun() ? 164 : 222; // sin pisar la medalla y el logro que se quedan en la esquina
        if (textW(F20, name) <= wide) text(textW(F28, name) <= wide ? F28 : F20, 26, 55, L, INK, name); else text2(F16, 26, 54, L, INK, name, wide, 17);
        if (e->fmt) blkText(e, blockLen(R_(), exi), b, sizeof b); else snprintf(b, sizeof b, "%d × %s", e->sets, goalText(e, 1, true, (char[40]){0}, 40));
        textFit(F20, 26, 92, L, INK, b, 222);
        mascot(264, 62);
        bubble();
        return;
    }
    text(F16, 26, 36, L, HOT, T(TX_DESCANSA_LUEGO_TOCA));
    textf(F28, 26, 55, L, INK, T(TX_SERIE_DE), setNo, e->sets);
    char w[16], reps[40];
    goalText(e, setNo, true, reps, sizeof reps);
    if (!cur.w) snprintf(b, sizeof b, "%s", reps);
    else snprintf(b, sizeof b, "%s%s kg × %s", e->eq == EQ_ASSIST ? "-" : e->eq == EQ_BODY ? "+" : "", fmtW(cur.w, w), reps);
    textFit(F20, 26, 92, L, INK, b, 222);
    mascot(264, 62);
    bubble();
    setTrack();
    drawStamp(222, 76);
}
static void machTop(void) {
    char w[16], b[96];
    header(NULL, exName(E_()), NULL);
    card(10, 34, 380, 172, 10, 4, WHITE, CARD_E);
    text(F20, 24, 38, L, HOT, T(TX_COMO_ES_TU_MAQUINA));
    if (!machOn) { text(F16, 24, 70, L, SOFT, T(TX_AUN_NO_TIENE_FICHA)); return; }
    text(F13, 376, 43, R, SOFT, T(TX_VALE_PARA_TODOS_LOS_PERFILES));
    text(F16, 24, 66, L, INK, mach.n ? T(TX_LOS_PESOS_QUE_TIENE) : T(TX_PESOS_CERCANOS_AL_QUE_LLEVAS));
    int n = mach.n ? mach.n : 20, first = mach.n || cur.w / mach.step < 10 ? 0 : (cur.w / mach.step - 5) / 10 * 10, sel = 0;
    for (int i = 0; i < n; i++) if ((mach.n ? mach.w[i] : (first + i + 1) * mach.step) <= cur.w) sel = i + 1;
    for (int i = 0; i < n; i++) {
        int v = mach.n ? mach.w[i] : (first + i + 1) * mach.step;
        float x = 24 + i % 10 * 35.4f, y = 90 + i / 10 * 21;
        if (i + 1 == sel) rrect(x, y, 33, 18, 5, SUN);
        else rrect(x, y, 33, 18, 5, BOARD);
        text(F13, x + 16.5f, y + 1, C, i + 1 == sel ? HOT : INK, fmtW(v, w));
    }
    b[0] = 0;
    if (mach.extra) snprintf(b, sizeof b, T(TX_TAMBIEN_CADA_UNO_MAS_KG), fmtW(mach.extra, w));
    if (mach.empty) snprintf(b + strlen(b), sizeof b - strlen(b), T(TX_VACIA_PESA_KG), fmtW(mach.empty, w));
    text(F13, 24, 182, L, SOFT, b);
}
static const char *const MACHINE_ART[NMQ] = {[MQ_NONE] = "", [MQ_DECLINE] = "MD07", [MQ_PUSHDOWN] = "PO13", [MQ_LEGPRESS] = "MD01", [MQ_LEGEXT] = "MP08", [MQ_LEGCURL] = "MP09", [MQ_ABDUCT] = "MP12", [MQ_GLUTE] = "MP22", [MQ_PULLDOWN] = "PO01", [MQ_ROW] = "PO06", [MQ_REARFLY] = "MP03", [MQ_CRUNCH] = "MP20"};
// El ejercicio, haciendo la repeticion. Al llegar, dos; al cambiar el peso, una. Luego se para.
static void drawExRep(const char *art, const ArtLoad *l, int kind) { // kind: LoadKind de la maquina, o -1
    static int f, shown = -1, who = -1, seen;
    const int len = artFrames(art);
    if (!artMoves(art)) { artDraw(art, 10, 38, l, 0); return; }
    if (who != exi || tick - seen > 90) { who = exi; shown = cur.w; f = -20; }
    else if (shown != cur.w) { shown = cur.w; if (f >= 2 * len || f < 0) f = len; }
    seen = tick;
    artDraw(art, 10, 38, l, f >= 0 && f < 2 * len ? f % len : len - 1);
    if (f >= 2 * len) return;
    moving = true;
    if (tT) return;
    if (kind >= 0 && kind != LOAD_DISCS && cur.w && f < len) { // suena solo la primera
        if (f == 6) sfxPlay(kind == LOAD_CABLE ? SFX_CABLE : SFX_LIFT, 1);
        if (f == len - 38) sfxPlay(SFX_STACK, 1);
    }
    f++;
}
static void drawMachineRep(const char *art, const Machine *m) {
    bool extra;
    ArtLoad l = {.down = 2 * pinTotal(&cur.pins, 0), .up = m->bars == 2 ? 2 * pinTotal(&cur.pins, 1) : 0};
    for (int i = NDISC - 1; i >= 0; i--) { if (cur.pins.n[0][i]) l.cDown = discColor(i); if (cur.pins.n[1][i]) l.cUp = discColor(i); }
    if (m->kind != LOAD_DISCS) { l.n = stackSize(m, cur.w); l.sel = stackPos(m, cur.w, &extra); l.extra = extra; }
    drawExRep(art, &l, m->kind);
}
static int inAir(Pins *p); // quita de p los discos que aun no han llegado; devuelve cuantos eran
static void setTop(void) {
    Exercise *e = E_();
    char b[96], w[16], q[48], reps[40], rir[24];
    snprintf(q, sizeof q, "%d/%d", R_()->cali ? blkOf(R_(), exi) + 1 : exi + 1, R_()->cali ? blkCount(R_()) : R_()->n);
    char when[24];
    dateStr(day, when, sizeof when);
    header(q, NULL, when);
    C2D_ViewReset();
    C2D_ViewTranslate(0, hy);
    textFit(F16, 178, 2, C, WHITE, exName(e), 214);
    bodyView();
    goalText(e, setNo, true, reps, sizeof reps);
    if (e->rirMin == e->rirMax) snprintf(rir, sizeof rir, "RIR %d", e->rirMin);
    else snprintf(rir, sizeof rir, "RIR %d-%d", e->rirMin, e->rirMax);
    SetRec *p = previousMark(day, exKey(e), setNo);
    if (e->eq == EQ_PRIME) {
        textf(F16, 12, 36, L, INK, nProfiles > 1 ? "%d/%d · %s" : T(TX_SERIE_DE_V2), setNo, setNo > e->sets ? setNo : e->sets, reps);
        if (p) textf(F16, 388, 36, R, HOT, T(TX_ULTIMA), fmtMark(p, b, sizeof b));
        else text(F16, 388, 36, R, SOFT, T(TX_PRIMERA_VEZ));
        if (nProfiles > 1) nameTag(196, 34, 70);
        drawPrime();
        setTrack();
        drawStamp(87, 135);
        return;
    }
    // izquierda: con que se hace; derecha: la marca que hay que superar
    card(10, 34, 220, 116, 9, 3, BOARD, CARD_E);
    fmtW(cur.w, w);
    b[0] = 0;
    if (e->eq == EQ_BAR) {
        int n[NDISC], rest = (cur.w - cur.bar) / 2 - pinTotal(&cur.pins, 0);
        for (int i = 0; i < NDISC; i++) n[i] = cur.pins.n[0][i];
        drawBar(120, 84, 104, n);
        char s[16], q[16];
        if (cur.w < cur.bar) snprintf(b, sizeof b, T(TX_LA_BARRA_YA_PESA_KG), fmtW(cur.bar, s));
        else if (cur.w == cur.bar) snprintf(b, sizeof b, T(TX_BARRA_SIN_DISCOS));
        else {
            char list[64];
            size_t len = snprintf(b, sizeof b, T(TX_POR_LADO), discsText(&cur.pins, 0, list, sizeof list));
            if (rest && len < sizeof b) snprintf(b + len, sizeof b - len, T(TX_FALTAN), fmtW(rest, q));
        }
    } else if (e->eq == EQ_DUMBBELL) {
        drawBalance(10, 34, cur.w / 2, p ? p->w / 2 : 0); // lo de cada mano; el total, abajo
    } else if (e->eq == EQ_MACHINE) {
        const Machine *mc = machineOf(e->name);
        const char *art = mc && mc->art != MQ_NONE ? MACHINE_ART[mc->art] : artOf(e);
        Machine own;
        if (*art && !mc) { own = newMachine(e->name); mc = &own; }
        if (*art) drawMachineRep(art, mc);
        else if (mc && mc->kind == LOAD_DISCS) { // sin dibujo propio, pero con discos: se ven sus barras
            for (int k = 0; k < mc->bars; k++) {
                C2D_ViewTranslate(120, mc->bars == 2 ? 104 - 42 * k : 84);
                C2D_ViewScale(0.62f, 0.62f);
                int n[NDISC];
                for (int i = 0; i < NDISC; i++) n[i] = cur.pins.n[k][i];
                drawBar(0, 0, k ? 130 : 150, n);
                bodyView();
            }
        } else {
            C2D_ViewTranslate(118, 83);
            C2D_ViewScale(0.88f, 0.88f);
            drawStack(0, 0, cur.w);
            bodyView();
        }
        if (mc && mc->kind == LOAD_DISCS && cur.w) {
            char lo[16], up[16];
            fmtW(pinTotal(&cur.pins, 0), lo);
            if (mc->bars == 2) snprintf(b, sizeof b, T(TX_POR_LADO_ABAJO_Y_ARRIBA), lo, fmtW(pinTotal(&cur.pins, 1), up));
            else snprintf(b, sizeof b, T(TX_POR_LADO_KG), lo);
        } else snprintf(b, sizeof b, cur.w ? T(TX_KG_EN_LA_MAQUINA) : T(TX_PON_EL_PESO), w);
    } else if (*artOf(e)) { // cuerpo, goma y una sola pesa: el ejercicio, con los kilos debajo
        ArtLoad l = {.down = cur.w, .other = sideB};
        drawExRep(artOf(e), &l, -1);
        if (e->eq == EQ_BODY && !cur.w) snprintf(b, sizeof b, "%s", T(TX_PESO_CORPORAL));
        else snprintf(b, sizeof b, "%s%s kg", e->eq == EQ_ASSIST ? "-" : e->eq == EQ_BODY ? "+" : "", w);
    } else if (e->eq == EQ_ASSIST) {
        textf(F46, 120, 56, C, INK, "-%s kg", w);
        snprintf(b, sizeof b, T(TX_LO_QUE_TE_QUITA_LA_GOMA));
    } else textf(F28, 120, 74, C, INK, e->eq != EQ_BODY ? "%s kg" : cur.w ? "+%s kg" : T(TX_PESO_CORPORAL), w);
    textFit(textW(F16, b) <= 208 ? F16 : F13, 120, textW(F16, b) <= 208 ? 128 : 130, C, INK, b, 208);
    card(240, 34, 148, 116, 9, 3, CARD, CARD_E);
    SetRec plan;
    bool first = !p && planMark(e, setNo, &plan); // sin historial: lo que trae la rutina
    if (first) p = &plan;
    Text from = first ? TX_EN_TU_RUTINA : TX_ULTIMA_VEZ;
    if (first) { // lo de mas de hoy no esta en la rutina
        int k = exOf(&routines[rt], exKey(e));
        const SetRec *before = setNo > 1 ? findSet(day, cur.routine, setKey(&cur), setNo - 1) : NULL;
        if (k < 0 || setNo > routines[rt].ex[k].sets) { from = before ? TX_EE_SERIE_ANTERIOR : TX_EE_PREVISTO; if (before) { p = before; first = false; } }
    }
    if (p) {
        text(F16, 314, 38, C, SOFT, T(from));
        if (e->eq == EQ_BODY && !p->w) textf(F28, 314, 66, C, INK, p->other ? T(TX_MARCA_Y_NUM) : p->reps == 1 ? T(TX_REP) : T(TX_REPS), p->reps, p->other);
        else {
            textf(F28, 314, 54, C, INK, "%s%s kg", e->eq == EQ_ASSIST ? "-" : e->eq == EQ_BODY ? "+" : "", fmtW(p->w, w));
            textf(F20, 314, 86, C, INK, "× %d reps", p->reps);
        }
        int dw = cur.w - p->w, dr = cur.reps - p->reps, up = setScore(&cur) - setScore(p);
        if (dw) snprintf(b, sizeof b, "%s%s kg", dw > 0 ? "+" : "-", fmtW(abs(dw), w));
        else b[0] = 0;
        if (dr) snprintf(b + strlen(b), sizeof b - strlen(b), "%s%+d rep%s", dw ? "  " : "", dr, abs(dr) > 1 ? "s" : "");
        if (!dw && !dr && first) text(F16, 314, 122, C, SOFT, T(TX_PRIMERA_VEZ));
        else if (!dw && !dr) textf(F16, 314, 122, C, SOFT, "RIR %d", p->rir);
        else {
            float pw = fminf(textW(F16, b) + 18, 138);
            rrect(314 - pw / 2, 122, pw, 21, 10, up > 0 ? LEAF : SOFT);
            textFit(F16, 314, 122, C, WHITE, b, 122);
        }
    } else {
        text(F20, 314, 62, C, INK, T(TX_PRIMERA_VEZ));
        text(F16, 314, 92, C, SOFT, T(TX_BUSCA_UN_PESO));
        text(F16, 314, 109, C, SOFT, T(TX_QUE_TE_CUESTE));
    }
    bool big = !e->note[0] && textW(F28, reps) <= 232;
    float nw = hasRir(e) ? 240 : 350;
    bool long_ = e->note[0] && drawNote(e, setNo - 1, 24, 0, nw, false) > 1;
    if (long_) card(10, 155, 378, 52, 9, 3, CARD, CARD_E); else card(10, 160, 378, 44, 9, 3, CARD, CARD_E);
    text(big ? F28 : F20, 24, long_ ? 152 : e->note[0] ? 160 : big ? 165 : 169, L, INK, reps);
    if (e->note[0]) drawNote(e, setNo - 1, 24, long_ ? 175 : 185, nw, true); // lo que hay que recordar en esta serie
    snprintf(b, sizeof b, T(setNo > e->sets ? TX_EE_DE_MAS : TX_SERIE_DE), setNo, e->sets);
    text(F20, 376, long_ ? 152 : hasRir(e) || e->note[0] ? 160 : 169, R, INK, b);
    if (nProfiles > 1 && e->note[0]) { // con nota, el nombre sube al renglon de arriba, entre las repeticiones y la serie
        float x0 = 24 + textW(F20, reps) + 8, x1 = 376 - textW(F20, b) - 8, room = fminf(x1 - x0 - 22, 44);
        if (room >= 20) nameTag((x0 + x1) / 2, long_ ? 155 : 162, room);
    } else if (nProfiles > 1) nameTag(200, 171, 44);
    if (hasRir(e)) textf(F16, 376, 181, R, HOT, T(TX_PARA_EN), rir);
    setTrack();
    drawStamp(120, 88);
}
static void diaryValues(const Diary *d, int tab, char v[6][128]) {
    char w[16];
    memset(v, 0, 6 * 128);
#define NUM5(i, x) if (x >= 0) snprintf(v[i], 128, T(TX_DE_5), x)
#define YN(i, x) if (x >= 0) strcpy(v[i], x ? T(TX_SI) : T(TX_NO))
    if (tab == 0) {
        if (d->weight >= 0) snprintf(v[0], 128, "%s kg", fmtW(d->weight, w));
        YN(1, d->cardio);
        NUM5(2, d->recovery);
    } else if (tab == 1) {
        if (d->type >= 0) strcpy(v[0], d->type ? T(TX_DESCANSO) : T(TX_ENTRENO));
        strcpy(v[1], d->training);
        NUM5(2, d->feel);
    } else {
        if (d->steps >= 0) snprintf(v[0], 128, "%d", d->steps);
        if (d->water >= 0) snprintf(v[1], 128, "%s l", fmtW(d->water, w));
        NUM5(2, d->diet);
        YN(3, d->freeMeal);
        YN(4, d->supps);
        strcpy(v[5], d->notes);
    }
}

// ---------- Pantalla de inicio ----------
enum { DROP = 22, GAP = 10, LAND = 32, NL = 8, ALL = DROP + NL * GAP + LAND, HANG = ALL + 8 }; // en ALL ya han caido todas las letras
static int landed(void) { // letras que han tocado el suelo
    int n = 0;
    while (n < NL && sf >= DROP + n * GAP + LAND * 0.45f) n++;
    return n;
}
// Caida con rebote: 0 arriba, 1 en su sitio.
static float bounce(float t) {
    if (t <= 0) return 0;
    if (t >= 1) return 1;
    if (t < 0.45f) return (t / 0.45f) * (t / 0.45f);
    float u = (t - 0.45f) / 0.55f;
    return 1 - 0.16f * sinf(u * 6.2832f) * (1 - u) * (u < 0.5f ? 1 : -0.4f);
}
static void splashRoom(void) { // la del original; los demas temas la traen pintada
    rect(0, 0, 400, 150, RGB(255, 226, 138));
    rect(0, 150, 400, 62, RGB(246, 178, 62));
    for (int i = 0; i < 10; i++) rect(18 + i * 40, 157, 2, 55, RGB(232, 156, 40));
    rect(0, 148, 400, 6, RGB(196, 112, 28));
    rect(0, 212, 400, 28, th->floor);
    rect(0, 212, 400, 3, INK);
    // pizarra con dibujos de tiza
    u32 chalk = RGB(126, 176, 146);
    rrect(19, 17, 254, 188, 8, RGB(214, 150, 60));
    outline(14, 11, 254, 188, 8, 3, INK, RGB(226, 158, 74));
    rect(22, 19, 238, 172, RGB(46, 98, 76));
    rect(22, 19, 238, 4, RGB(34, 76, 58));
    line(212, 36, 252, 36, 2, chalk);
    for (int i = 0; i < 2; i++) {
        line(218 + i * 28, 27, 218 + i * 28, 45, 3, chalk);
        line(223 + i * 18, 30, 223 + i * 18, 42, 3, chalk);
    }
    for (int i = 0; i < 5; i++) line(33 + i * 7 - (i == 4 ? 31 : 0), i == 4 ? 41 : 29, 33 + i * 7 - (i == 4 ? 0 : 2), i == 4 ? 31 : 43, 2, chalk);
}
static void splashTop(void) {
    float cx = 334;
    float shake = sf >= ALL && sf < ALL + 18 ? (ALL + 18 - sf) * 0.23f * (sf / 3 & 1 ? 1 : -1) : 0;
    // aula-gimnasio: pared, zocalo y suelo
    if (sheetScene) ground(sheetScene, 0, 240); else splashRoom();
    // reloj con la hora de verdad
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    float mi = lt->tm_min * 0.10472f, ho = (lt->tm_hour % 12 + lt->tm_min / 60.0f) * 0.5236f;
    disc(cx + 3, 45, 27, th->ringD);
    disc(cx, 41, 27, INK);
    disc(cx, 41, 24, th->ring);
    disc(cx, 41, 19, WHITE);
    for (int i = 0; i < 12; i++) disc(cx + 16 * sinf(i * 0.5236f), 41 - 16 * cosf(i * 0.5236f), i % 3 ? 0.8f : 1.6f, INK);
    line(cx, 41, cx + 9 * sinf(ho), 41 - 9 * cosf(ho), 3, INK);
    line(cx, 41, cx + 14 * sinf(mi), 41 - 14 * cosf(mi), 2, HOT);
    disc(cx, 41, 2.5f, INK);
    // el entrenador sube desde abajo
    float t = (sf - 50) / 38.0f, up = t <= 0 ? 0 : t >= 1 ? 1 : 1 - (1 - t) * (1 - t) * (1 - 2.2f * t);
    int m = sf >= ALL && sf < ALL + 75 ? M_GOOD : sf / 40 % 7 == 6 ? M_BLINK : curlPose(sf % 230 - 60);
    float y = 88 + (1 - up) * 160 + shake;
    if (up > 0) {
        if (up >= 1) rrect(cx - 40, 219, 80, 8, 4, th->floorD);
        float z = up >= 1 ? 1 + 0.012f * sinf(tick * 0.05f) : 1;
        C2D_DrawImageAt(C2D_SpriteSheetGetImage(sheet, m), cx - 66 * (2 - z), y + 138 - 138 * z, 0, NULL, 2 - z, z);
    }
    // estrellas al completar el titulo, y dos que se quedan
    int e = sf - ALL;
    if (e >= 0) {
        C2D_Image st = C2D_SpriteSheetGetImage(sheet, STAR);
        for (int i = 0; i < 10 && e < 66; i++) {
            float a = i * 0.6283f + 0.3f, d = e * 2.9f, s = 1 - e / 66.0f;
            C2D_DrawImageAtRotated(st, 136 + d * 1.4f * cosf(a), 110 + d * 0.7f * sinf(a) + e * e * 0.015f, 0, e * 0.1f + i, NULL, 0.5f + s, 0.5f + s);
        }
        for (int i = 0; i < 4; i++) {
            static const short p[4][2] = {{289, 34}, {294, 78}, {384, 34}, {374, 78}};
            float s = fminf(1, e / 20.0f) * (1.05f + 0.15f * sinf(sf * 0.045f + i * 1.7f));
            C2D_DrawImageAtRotated(st, p[i][0], p[i][1], 0, 0.2f * sinf(sf * 0.026f + i), NULL, s, s);
        }
    }
    static const u8 let[NL] = {T_T, T_R, T_A, T_I2, T_N, T_I3, T_N2, T_G2};
    static const short lx[NL] = {44, 74, 105, 130, 155, 181, 207, 239}, ly[NL] = {82, 73, 67, 64, 64, 67, 73, 82}; // en arco
    for (int i = 0; i < NL; i++) {
        float q = (sf - DROP - i * GAP) / (float)LAND, b = bounce(q);
        if (q <= 0) continue;
        float squash = q > 0.45f && q < 0.65f ? 0.16f * sinf((q - 0.45f) / 0.2f * 3.1416f) : 0;
        float wave = sf > ALL + 60 ? 1.5f * sinf(sf * 0.04f - i * 0.7f) : 0;
        C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, let[i]), lx[i] + shake, -50 + b * (ly[i] + 50) + wave + squash * 30, 0, (i % 2 ? 0.07f : -0.07f), NULL, 1 + squash, 1 - squash);
    }
    if (sf > ALL - 13) { // la placa entra de golpe
        float z = sf >= ALL ? 1 : 1 + (ALL - sf) * 0.11f;
        C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, PLATE), 143.5f + shake, 145, 0, -0.03f, NULL, 0.9f * z, 0.9f * z);
    }
    if (sf > HANG) { // y al final cae la etiqueta, que se queda colgando de la placa
        float q = (sf - HANG) / (float)LAND, hang = q > 0.45f && q < 3 ? 0.1f * sinf((q - 0.45f) * 9) * (3 - q) / 2.55f : 0;
        C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, TAG), 143, -40 + bounce(q) * 222.5f, 0, 0.035f + hang, NULL, 0.95f, 0.95f);
    }
}
static const char *greeting(void) {
    const char *g[] = {T(TX_LISTO_PARA_SUDAR), T(TX_HOY_NO_HAY_EXCUSAS), T(TX_UNA_SERIE_MAS), T(TX_YO_NO_ME_RIO_TU_TAMPOCO), T(TX_EL_HIERRO_TE_ESPERA)};
    return g[today % 5];
}
static void bSplash(void) {
    // las letras, al caer, cargan los ocho discos de la barra
    int n[NDISC] = {0}, k = landed();
    for (int i = 0; i < (k * 8 + NL - 1) / NL; i++) n[i ? i - 1 : 0]++;
    float hop = k && sf < ALL + 9 ? 3 * fabsf(sinf(sf * 0.3f)) : 0;
    card(10, 22, 298, 92, 12, 4, BOARD, CARD_E);
    drawBar(159, 68 - hop, 134, n);
    if (sf >= ALL) {
        float s = 2.5f * sinf(sf * 0.06f);
        tk = back((sf - ALL) / 20.0f);
        text(F20, 160, 122, C, INK, greeting());
        tk = 1;
        text(F13, 160, 218, C, th->foot, "Training Academy 3DS 1.1");
        C2D_ViewTranslate(0, 60 * (1 - back((sf - ALL) / 22.0f)));
        rrect(44 - s + 3, 157 - s + 4, 232 + 2 * s, 42 + 2 * s, 21, SHADOW);
        outline(44 - s, 157 - s, 232 + 2 * s, 42 + 2 * s, 21, 3, HOT, pulse(SUN, th->sunTop));
        text(F20, 160, 164, C, HOT, T(TX_EMPEZAR));
        C2D_ViewReset();
    }
    // cualquier boton entra, tambien antes de que acabe
    if (!wipe && sf > 6 && (in.tap || (in.down & (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_START | KEY_SELECT)))) wipe = 1;
}
// Cortina de placas de color que tapa el cambio de pantalla.
static void drawWipe(float w) {
    if (!wipe) return;
    bool closing = wipe <= WIPE;
    for (int i = 0; i < 6; i++) {
        float t = (closing ? wipe : wipe - WIPE) / (float)WIPE * 1.5f - i * 0.1f;
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        t = t * t * (3 - 2 * t);
        float x = closing ? 0 : w * t, l = closing ? w * t : w * (1 - t);
        if (l < 1) continue;
        rect(i % 2 ? w - x - l : x, i * 40, l, 40, plateC(i));
        rect(i % 2 ? w - x - l : x, i * 40 + 37, l, 3, plateE(i));
    }
}

// ---------- Antes de empezar: la rutina ----------
static bool pickNone;          // la pestaña elegida no tiene ningun dia
static void openBrief(void) { exi = 0; scr = BRIEF; }
static int briefDay(void) { return lastDay(R_()->name, day); }
static void briefTop(void) {
    Routine *q = R_();
    int last = briefDay(), y, m, d;
    char b[64], t[16];
    header(NULL, q->name, NULL);
    bool same = last >= 0; // la fecha, solo si vale para todos
    for (int i = 0; i < q->n; i++) { SetRec *p = previousMark(day, exKey(&q->ex[i]), 1); same &= !p || p->day == last; }
    if (!same) strcpy(b, T(TX_ULTIMA_VEZ));
    else if (weekStart(last) == weekStart(day) - 7) strcpy(b, T(TX_SEMANA_PASADA));
    else { civilFromDay(last, &y, &m, &d); snprintf(b, sizeof b, T(TX_EL), d, T(MONTHS[m - 1])); }
    text(F13, 20, 30, L, SOFT, T(TX_EJERCICIO));
    text(F13, 292, 30, R, SOFT, b);
    text(F13, 378, 30, R, HOT, T(TX_TU_MAXIMO));
    card(10, 47, 378, 162, 7, 3, CARD, CARD_E);
    float dy = q->n > 9 ? 13.1f : q->n > 7 ? 17.4f : 22;
    for (int i = 0; i < q->n; i++) {
        float yy = 51 + i * dy, off = dy > 20 ? 1 : dy > 15 ? -1 : -3;
        const char *n = exName(&q->ex[i]);
        if (i == exi) rrect(14, yy, 370, dy - 1, 5, SUN);
        SetRec *p = previousMark(day, exKey(&q->ex[i]), 1), *max = bestSet(exKey(&q->ex[i]), -1), plan;
        if (p) p = bestSet(exKey(&q->ex[i]), p->day);
        int blk = q->cali ? blkOf(q, i) : i;
        if (!q->cali || blkAt(q, blk) == i) textf(F16, 34, yy + off, R, HOT, "%d", blk + 1);
        else rrect(28, yy + 2, 3, dy - 3, 1.5f, SUN_E); // del mismo bloque que el de arriba
        bool fits = textW(F16, n) <= 170;
        textFit(fits ? F16 : F13, 42, yy + off + (fits ? 0 : 2), L, INK, n, 172);
        text(F16, 292, yy + off, R, p ? INK : SOFT, p ? fmtMark(p, b, sizeof b) : "-");
        if (max) text(F16, 378, yy + off, R, HOT, fmtMark(max, b, sizeof b));
        else text(F16, 378, yy + off, R, SOFT, planMark(&q->ex[i], 1, &plan) ? T(TX_SIN_MARCA) : T(TX_NUEVO));
    }
    Session *s = lastSession(q->name);
    if (q->cali) {
        int nb = blkCount(q);
        snprintf(b, sizeof b, TN(TX_BK_BLOQUES, nb), nb);
        if (s) textf(F16, 200, 214, C, INK, T(TX_BK_ULTIMA_VEZ), b, fmtTime(s->secs, t)); else textf(F16, 200, 214, C, INK, T(TX_BK_BLOQUES_MIN), b, dayMins(q));
    } else if (s) textf(F16, 200, 214, C, INK, T(TX_SERIES_LA_ULTIMA_VEZ_TARDASTE), plannedSets(q), fmtTime(s->secs, t));
    else textf(F16, 200, 214, C, INK, TN(TX_EJERCICIOS_SERIES, q->n), q->n, plannedSets(q));
}
static void bBrief(void) {
    Routine *q = R_();
    if (in.rep & (KEY_DOWN | KEY_RIGHT)) exi = (exi + 1) % q->n;
    if (in.rep & (KEY_UP | KEY_LEFT)) exi = (exi + q->n - 1) % q->n;
    Exercise *e = E_();
    int shown = e->fmt ? 0 : e->sets > 5 ? 4 : e->sets;
    char b[48];
    card(8, 6, 302, 136, 10, 3, BOARD, CARD_E);
    for (int i = 0; i < 2; i++) { // ejercicio anterior y siguiente
        float x = i ? 270 : 14;
        arrowButton(x, 11, 34, 28, 5, i, q->n > 1);
        if (tapRep(x, 8, 38, 34)) exi = (exi + (i ? 1 : q->n - 1)) % q->n;
    }
    textFit(textW(F20, exName(e)) <= 212 ? F20 : F16, 159, textW(F20, exName(e)) <= 212 ? 12 : 15, C, INK, exName(e), 212);
    for (int i = 1; i <= shown; i++) {
        SetRec plan, *p = NULL;
        p = startMark(R_(), e, i, day, &plan); // lo mismo que el mapa y la serie
        bool planned = p == &plan;
        float y = 44 + (i - 1) * 18.6f;
        textf(F16, 30, y, L, SOFT, T(TX_SERIE), i);
        text(F16, 288, y, R, p && !planned ? INK : SOFT, p ? fmtMark(p, b, sizeof b) : "-");
        if (planned) text(F13, 160, y + 2, C, SOFT, T(TX_DE_TU_RUTINA));
    }
    if (e->fmt) { // como se hace
        int first = blockFirst(q, exi), len = blockLen(q, first);
        char x[NOTE_LEN];
        tile(blkTile(e), 26, 46);
        text(F16, 64, 42, L, INK, T(e->fmt == FM_EMOM ? TX_BK_FMT_EMOM : e->fmt == FM_CIRC ? TX_BK_FMT_CIRC : TX_BK_FMT_LADDER));
        blkText(&q->ex[first], len, x, sizeof x);
        textFit(F16, 64, 60, L, HOT, x, 230);
        noteAt(e, 0, x, sizeof x);
        textWrap(F13, 26, 88, L, INK, *x ? x : T(e->fmt == FM_EMOM ? TX_BK_FMT_EMOM_L : e->fmt == FM_CIRC ? TX_BK_FMT_CIRC_L : TX_BK_FMT_LADDER_L), 268, 16);
    }
    if (shown && shown < e->sets) textf(F16, 30, 44 + 4 * 18.6f, L, SOFT, T(TX_Y_MAS), e->sets - shown);
    bool run = running(), past = day != today && day != trainDay();
    float o = button(24, 151, 270, 50, 25, SUN, HOT);
    text(F28, 159 + o, 158 + o, C, HOT, past ? T(TX_APUNTAR) : run ? T(TX_SEGUIR) : T(TX_EMPECEMOS));
    u32 k = in.down | footer((Hint[]){{"A", past ? T(TX_APUNTAR) : run ? T(TX_SEGUIR) : T(TX_EMPEZAR_V2), KEY_A}, {"B", T(TX_ENTRENOS), KEY_B}}, 2);
    if (k & KEY_B) scr = PICK;
    else if (in.down & KEY_SELECT) nextPerson();
    else if ((k & KEY_A) || tap(24, 151, 270, 54)) {
        if (past || run) openMap(); // con otra fecha se apunta de memoria: ni cuenta atras ni cronometro
        else { cf = 0; scr = COUNT; }
    }
}

// ---------- Cuenta atras ----------
enum { TICK = 60, GO = 3 * TICK, COUNT_END = GO + 50 };
static void countTop(void) {
    int n = cf / TICK, t = cf % TICK;
    if (cf >= GO) { n = 3; t = cf - GO; }
    const u32 bg[4][2] = {{RGB(255, 214, 190), RGB(255, 196, 164)}, {RGB(255, 232, 160), RGB(255, 218, 116)}, {RGB(196, 230, 244), RGB(168, 214, 236)}, {RGB(206, 234, 170), RGB(180, 218, 138)}};
    rect(0, 0, 400, 240, bg[n][0]);
    float cx = 136, cy = 112;
    for (int i = 0; i < 12; i++) {
        float a = cf * 0.008f + i * 0.5236f, b = a + 0.2618f;
        C2D_DrawTriangle(cx, cy, bg[n][1], cx + 420 * cosf(a), cy + 420 * sinf(a), bg[n][1], cx + 420 * cosf(b), cy + 420 * sinf(b), bg[n][1], 0);
    }
    rect(0, 212, 400, 28, th->floor);
    rect(0, 212, 400, 3, INK);
    if (n == 3) {
        C2D_Image st = C2D_SpriteSheetGetImage(sheet, STAR);
        for (int i = 0; i < 12; i++) {
            float a = i * 0.5236f, d = 30 + t * 5, z = fmaxf(0, 1.3f - t / 46.0f);
            C2D_DrawImageAtRotated(st, cx + d * cosf(a), cy + d * 0.8f * sinf(a), 0, t * 0.12f + i, NULL, z, z);
        }
    }
    rrect(262, 217, 80, 8, 4, th->floorD);
    sprite(n == 3 ? M_GOOD : t < 24 ? M_CURL : t < 30 || t > TICK - 6 ? M_A : M_DOWN, 236, 86 - (n == 3 && t < 24 ? 26 * sinf(t / 24.0f * 3.1416f) : 0));
    // entra grande, rebota y se va encogiendo
    float z = t < 10 ? 2.1f - 1.2f * t / 10 : t < 18 ? 0.9f + 0.1f * (t - 10) / 8 : n < 3 && t > TICK - 9 ? (TICK - t) / 9.0f : 1;
    C2D_DrawImageAtRotated(C2D_SpriteSheetGetImage(sheet, n == 3 && lang == 1 ? N_GO : N_3 + n), cx, cy, 0, n < 3 ? (n & 1 ? 0.06f : -0.06f) : -0.05f, NULL, z, z);
}
static void bCount(void) {
    int n[NDISC] = {0}, k = cf >= GO ? 4 : cf / TICK + 1; // en cada golpe entra un disco
    for (int i = 0; i < k; i++) n[i]++;
    card(10, 22, 298, 92, 12, 4, BOARD, CARD_E);
    drawBar(159, 68 - (cf % TICK < 10 ? 4 * sinf(cf % TICK * 0.314f) : 0), 134, n);
    bool big = textW(F28, R_()->name) <= 296;
    textFit(big ? F28 : F20, 160, big ? 126 : 130, C, INK, R_()->name, 296);
    text(F16, 160, 164, C, SOFT, cf >= GO ? T(TX_CORRE_EL_TIEMPO) : T(TX_COLOCATE_QUE_VAMOS));
    static int started = -1;
    if (cf < GO) {
        started = -1;
        if ((in.down | footer((Hint[]){{"B", T(TX_CANCELAR), KEY_B}}, 1)) & KEY_B) scr = BRIEF;
    } else if (started < 0) { started = 1; startNow(); }
    if (cf >= COUNT_END) openMap();
}

// ---------- Pantallas: arriba ----------
// Lo que se sabe del mes del calendario: se busca al entrar o al cambiar de mes, no en cada imagen.
static struct { int start, today, wn, wt, streak; Totals t; struct { signed char n, r, r2; bool rest, noted; } d[31]; } month;
static void readMonth(void) {
    if (month.start == wStart && month.today == today) return;
    int end = monthAfter(wStart, 1);
    memset(&month, 0, sizeof month);
    month.start = wStart;
    month.today = today;
    month.streak = weekStreak(today);
    month.t = totals(wStart, end);
    for (int dd = wStart; dd < end; dd++) {
        int i = dd - wStart;
        const char *names[2];
        Diary q = diaryGet(dd);
        month.d[i].n = dayRoutines(dd, names, 2);
        month.d[i].r = month.d[i].n ? routineIndex(names[0]) : -1;
        month.d[i].r2 = month.d[i].n > 1 ? routineIndex(names[1]) : -1;
        month.d[i].rest = !month.d[i].n && q.type == 1;
        const Extra *e[1];
        month.d[i].noted = diaryCount(&q) || extrasOn(dd, e, 1);
        if (q.weight >= 0) { month.wn++; month.wt += q.weight; }
    }
}
static bool progPlain; // reps o segundos, y no kilos
static void progTag(int v, char b[24]) { char w[24]; if (progPlain) snprintf(b, 24, "%d", v); else snprintf(b, 24, "%s%.20s", v < 0 ? "-" : "", fmtW(abs(v), w)); }
// Calendario, arriba: el dia elegido a la izquierda y el mes a la derecha.
static void calendarTop(void) {
    int y, m, d;
    char b[96], w[24];
    header(NULL, T(TX_CALENDARIO), NULL);
    civilFromDay(wSel, &y, &m, &d);
    card(10, 31, 236, 180, 10, 4, WHITE, CARD_E);
    snprintf(b, sizeof b, "%s %d %s", T(DAYS[weekday(wSel)]), d, T(MONTHS[m - 1]));
    text(F20, 22, 32, L, wSel == today ? HOT : INK, b);
    Diary di = diaryGet(wSel);
    const char *names[2];
    int n = dayRoutines(wSel, names, 2);
    float yy = 60;
    for (int i = 0; i < n; i++) { // con su nombre, aunque ya no este en tu rutina
        int r = routineIndex(names[i]);
        float cw = n > 1 ? 104 : 212;
        rrect(20 + i * 110, yy, cw, 19, 9, r >= 0 ? plateC(r) : SOFT);
        textFit(F16, 20 + i * 110 + cw / 2, yy - 1, C, WHITE, names[i], cw - 14);
    }
    const Extra *ex1[1];
    bool extra = extrasOn(wSel, ex1, 1);
    if (n) {
        Totals t = totals(wSel, wSel + 1);
        thousands(w, t.vol);
        int k = t.vol > 0 ? snprintf(b, sizeof b, t.sets == 1 ? T(TX_SERIE_V2) : T(TX_SERIES), t.sets, w) : snprintf(b, sizeof b, TN(TX_COPIA_SERIES, t.sets), t.sets);
        if (t.secs) snprintf(b + k, sizeof b - k, " · %s", fmtTime(t.secs, w));
        text(F13, 22, 81, L, SOFT, b);
        const char *ex[MAX_EX * 2];
        SetRec *best[MAX_EX * 2];
        int ne = 0;
        for (int i = firstOf(wSel); i < nSets && sets[i].day == wSel; i++) { // mejor serie de cada ejercicio
            int j = 0;
            while (j < ne && strcmp(ex[j], setKey(&sets[i]))) j++;
            if (j == MAX_EX * 2) continue;
            if (j == ne) { ex[ne] = setKey(&sets[i]); best[ne++] = &sets[i]; }
            else if (setScore(&sets[i]) > setScore(best[j])) best[j] = &sets[i];
        }
        int room = extra ? 4 : 7, fit = ne > room ? room - 1 : ne;
        for (int i = 0; i < fit; i++) {
            float ly = 97 + i * (ne > 6 ? 13 : 14);
            textFit(F13, 22, ly, L, INK, keyName(ex[i]), 138);
            text(F13, 234, ly, R, HOT, fmtMark(best[i], b, sizeof b));
        }
        if (fit < ne) textf(F13, 22, 97 + fit * 13, L, SOFT, T(TX_Y_MAS), ne - fit);
    } else {
        text(F16, 128, 92, C, SOFT, di.type == 1 ? T(TX_DIA_DE_DESCANSO) : wSel == today ? T(TX_HOY_AUN_NO_HAS_ENTRENADO) : T(TX_SIN_ENTRENO));
    }
    if (extra) {
        extraLine(wSel, 2, b, sizeof b);
        text(F13, 22, 160, L, HOT, T(TX_EX_LINEA));
        textFit(F13, 22, 174, L, INK, b, 214);
    }
    int c = diaryCount(&di);
    if (c) {
        int k = snprintf(b, sizeof b, T(TX_DIARIO_DE), c, DIARY_ITEMS);
        if (di.weight >= 0) k += snprintf(b + k, sizeof b - k, " · %s kg", fmtW(di.weight, w));
        if (di.cardio == 1) snprintf(b + k, sizeof b - k, T(TX_CARDIO));
        text(F13, 22, 190, L, LEAF_E, b);
    }
    civilFromDay(wStart, &y, &m, &d);
    readMonth();
    int wn = month.wn, wt = month.wt, streak = month.streak;
    Totals t = month.t;
    card(256, 31, 134, 180, 10, 4, BOARD, CARD_E);
    text(F20, 323, 32, C, INK, T(LONG_MONTHS[m - 1]));
    const char *lab[] = {T(TX_ENTRENOS), T(TX_VOLUMEN), T(TX_TIEMPO), T(TX_PESO_MEDIO), T(TX_RACHA)};
    char v[5][24];
    snprintf(v[0], 24, "%d", t.days);
    thousands(v[1], t.vol);
    if (t.secs) snprintf(v[2], 24, "%d h %02d min", t.secs / 3600, t.secs / 60 % 60); else strcpy(v[2], "-");
    if (wn) snprintf(v[3], 24, "%s kg", fmtW((wt / wn + 5) / 10 * 10, w)); else strcpy(v[3], "-");
    snprintf(v[4], 24, streak == 1 ? T(TX_SEMANA) : T(TX_SEMANAS), streak);
    for (int i = 0; i < 5; i++) {
        text(F13, 266, 60 + i * 15, L, SOFT, lab[i]);
        text(F13, 382, 60 + i * 15, R, INK, v[i]);
    }
    int by[MAX_ROUTINES], nb = 0; // que color es cada rutina y cuantas veces ha tocado: solo las del mes, de mas a menos
    for (int i = 0; i < nRoutines; i++) if (t.by[i]) { int j = nb++; while (j > 0 && t.by[by[j - 1]] < t.by[i]) { by[j] = by[j - 1]; j--; } by[j] = i; }
    int fit = nb > 5 ? 4 : nb;
    for (int k = 0; k < fit; k++) {
        float ly = 136 + k * 13.5f;
        disc(271, ly + 8, 4.5f, plateC(by[k]));
        textFit(F13, 280, ly, L, INK, routines[by[k]].name, 84);
        textf(F13, 382, ly, R, INK, "%d", t.by[by[k]]);
    }
    if (fit < nb) textf(F13, 280, 136 + fit * 13.5f, L, SOFT, T(TX_Y_MAS), nb - fit);
}
// ---------- Ajustes, copias y recuperar datos ----------
static CopyInfo copies[MAX_COPIES];
static char copyDates[MAX_COPIES][24];
static RestoreView rcv = {.copies = copies, .date = copyDates};
static int rcPick = -1, rcWait;    // la que se esta recuperando, y cuadros hasta empezar: antes tiene que verse el aviso
static int erWhat, erWait;         // lo que se va a borrar, y cuadros hasta empezar
static EraseView eraseView(void) { return (EraseView){profiles[active].name, nSets, erWhat != 0}; }
static bool noData;                // app vacia: los perfiles no se abren hasta que conteste
static bool copyWant;              // hacer una copia cuando la pantalla este quieta
static int copyRuns;               // cuantas se han intentado: para no mirar la SD si no ha cambiado nada
static void copyDate(const CopyInfo *c, char *b, size_t n) { // «hoy, 18:08», «3 dic, 9:05»
    int y, m, d;
    civilFromDay(c->day, &y, &m, &d);
    if (c->day >= today - 1 && c->day <= today) snprintf(b, n, "%s, %d:%02d", T(c->day == today ? TX_COPIA_HOY : TX_COPIA_AYER), c->mins / 60, c->mins % 60);
    else snprintf(b, n, "%d %s, %d:%02d", d, T(MONTHS[m - 1]), c->mins / 60, c->mins % 60);
}
static SettingsView settingsView(void) {
    static CopyInfo last;
    static int seen = -1;
    SettingsView v = {.lang = lang, .music = cfg.music, .sfx = cfg.sfx, .step = cfg.step, .sound = sound, .stale = copyStale()};
    if (sa < 2 || seen != copyRuns) { seen = copyRuns; if (!copyLast(&last)) last.day = 0; } // mirar la SD para la imagen
    if (last.day) copyDate(&last, v.copy, sizeof v.copy);
    return v;
}
static BarView barView(void) { return (BarView){exName(E_()), barAsk(E_())}; }
// ---------- Rutinas, catalogo, ficha y serie por tiempo: lo que se le da a cada pantalla ----------
static int ruSel, edSel, itAt;           // la elegida; itAt: el ejercicio abierto, o -1 si acaba de salir del catalogo
static Exercise itNew;                   // el que se esta añadiendo
static short catList[256];
static bool catHas[256];
static int catN, catGroup = -1, catMuscle = -1;
static char catText[48];
static const Card *guideCard;
static Screen guideBack;
static struct { HoldState state; int side; u64 t0; int secs[2]; bool goal; } hold;
static volatile u64 holdCut;             // se cerro la tapa o se salio a HOME con el cronometro en marcha
static int liveRoutine(void) { Session *s = runningSession(); return s ? routineIndex(s->routine) : -1; }
static Exercise *item(void) { return itAt < 0 ? &itNew : &ruWork.ex[itAt]; }
static RoutsView routsView(void) { return (RoutsView){nRoutines, routines, liveRoutine(), ruSel, .cali = pickTab == 1}; }
static EditView editView(void) { EditView v = {.r = &ruWork, .sel = edSel, .day = ruDay}; ruStats(&v); return v; }
static ItemView itemView(void) { return (ItemView){item(), cardOf(item()), itAt < 0, ruDay >= 0}; }
static CatView catView(void) { return (CatView){catN, catList, catGroup, catMuscle, catText, catHas}; }
// ---------- Minijuegos ----------
static GameBest gameRec[32];
static ArcadeView arcadeView(void) {
    int medals = 0;
    for (int i = 0; i < nGames && i < 32; i++) { gameRec[i] = gameBest(games[i]->id); medals += gameRec[i].medal; }
    return (ArcadeView){gameRec, medals};
}
static void useGames(void) { // los records del perfil abierto: se leen la primera vez que hacen falta
    if (gamesHere) return;
    gamesLoad();
    whoLoad(profiles[active].id, arcadeView().medals);
    gamesHere = true;
}
static WhoView whoView(void) { return (WhoView){profiles[active].name, whoNow, arcadeView().medals}; }
static void openArcade(void) { useGames(); pArcadeEnter(0); scr = ARCADE; }
static int restRoom(void) { int s = restLeft() - 8; return s > 0 ? s * 60 : 1; } // cuadros para jugar en lo que queda de descanso, quitando la cuenta atras y cuatro segundos para ver el resultado
static void restGame(void) {
    useGames();
    int i = gameAny(restRoom());
    if (i < 0) { sfxPlay(SFX_EDGE, 1); return; }
    gameToday = today;
    gameOpen(i, restRoom(), true);
    scr = GAME;
}
static void playFrame(void) { // un cuadro de reloj, aunque la imagen vaya mas lenta
    static u64 before;
    static float part;
    static GameStep was;
    u64 ms = osGetTime();
    if (ms - before > 200) part = 0; else part += (ms - before) * 0.06f;
    before = ms;
    int n = part;
    if (!n && (in.down || in.rep || in.release)) n = 1; // lo pulsado no se pierde; el cuadro se descuenta de los siguientes
    part -= n;
    if (n > 6) n = 6;
    if (gameView().step == GS_PLAY && (in.down & KEY_START)) { gamePause(); in.down &= ~KEY_START; } // si no, el mismo START la quitaria
    Input all = in;
    for (int i = 0; i < n; i++) {
        gameTick();
        if (partyStep()) partyTick(); else examTick();
        GameView v = gameView();
        if (v.step == GS_COUNT && v.age % 60 == 1) sfxPlay(SFX_COUNT, 1);
        in.down = in.rep = 0; // cada pulsacion, una vez
        in.tap = in.release = false;
    }
    in = all;
    GameStep now = gameView().step;
    static ExamStep ex;
    if (examView().step != ex) { ex = examView().step; if (ex == ES_RESULT) musicJingle(examView().record ? J_RECORD : J_RESULT); if (ex == ES_NEXT) sfxPlay(SFX_PAGE, 1); }
    if (now != was) {
        if (now == GS_INTRO) musicJingle(J_INTRO);
        if (now == GS_PLAY) sfxPlay(SFX_GO, 1);
        if (now == GS_RESULT) musicJingle(gameView().record ? J_RECORD : J_RESULT);
        was = now;
    }
}
// ---------- Tu fuerza ----------
static ForceMonth forceM[MAX_MONTHS];
static int forceN, forceSel, forceBest;
static bool forcePent, forceHappy;
static char forceSay[160];
static const char *monthName(int day) { // dentro de una frase: en español, en minuscula
    static char b[24];
    int y, m, d;
    civilFromDay(day, &y, &m, &d);
    snprintf(b, sizeof b, "%s", T(LONG_MONTHS[m - 1]));
    if (lang == ES) b[0] |= 32;
    return b;
}
static void forceTalk(void) { // lo que dice el entrenador del mes elegido
    forceSay[0] = 0;
    forceHappy = false;
    if (!forceN) return;
    const ForceMonth *m = &forceM[forceSel];
    int now = lroundf(m->value), up = forceSel ? now - lroundf(m[-1].value) : 0, known = 0, hi = -1, lo = -1, none = -1;
    for (int g = 0; g < FG_ABS; g++) {
        if (!m->has[g]) { none = g; continue; }
        known++;
        if (hi < 0 || m->part[g] > m->part[hi]) hi = g;
        if (lo < 0 || m->part[g] < m->part[lo]) lo = g;
    }
    #define SAYF(...) snprintf(forceSay, sizeof forceSay, __VA_ARGS__)
    if (!m->any) SAYF(T(forceSel < forceN - 1 ? TX_FO_DI_VOLVISTE : TX_FO_DI_VACIO), monthName(m->day));
    else if (forcePent && known < 3) SAYF("%s", T(TX_FO_DI_POCOS_GRUPOS));
    else if (forcePent && none >= 0 && forceSel == forceN - 1) SAYF(T(TX_FO_DI_SIN_GRUPO), T(TX_FG_PECHO + none));
    else if (forcePent && m->part[hi] - m->part[lo] >= 1) { SAYF(T(TX_FO_DI_GRUPOS), T(TX_FG_PECHO + hi), T(TX_FG_PECHO + lo)); forceHappy = lroundf(m->part[hi]) > 100; }
    else if (forcePent) SAYF("%s", T(TX_FO_DI_IGUALADOS));
    else if (!forceSel) SAYF("%s", T(TX_FO_DI_PRIMERO));
    else if (m->few) SAYF("%s", T(TX_FO_DI_POCOS));
    else if (!m->nTop) SAYF("%s", T(TX_FO_DI_NUEVOS));
    else if (up > 0) { SAYF("%s", T(forceSel == forceN - 1 ? TX_FO_DI_YA_SUBE : forceSel == forceBest ? TX_FO_DI_MEJOR : TX_FO_DI_SUBE)); forceHappy = true; }
    else if (up < 0) SAYF("%s", T(forceSel == forceN - 1 ? TX_FO_DI_AUN_BAJA : TX_FO_DI_BAJA));
    else SAYF("%s", T(TX_FO_DI_IGUAL));
    #undef SAYF
}
static ForceView forceView(void) {
    int from = forceN > 12 ? forceN - 12 : 0;
    if (forceSel < from) from = forceSel;
    return (ForceView){forceN, forceM, forceSel, forceBest, from, forcePent, forceSay, forceHappy};
}
static void openForce(void) {
    forceN = forceMonths(today, forceM, MAX_MONTHS);
    forceSel = forceN ? forceN - 1 : 0;
    forceBest = forceMost(forceM, forceN);
    forcePent = false;
    forceTalk();
    pForceEnter();
    scr = FORCE;
}
static CardView guideView(void) { return (CardView){guideCard, guideCard->code, guideBack == CATAL, guideBack == MAP && R_()->cali && blockLen(R_(), blockFirst(R_(), exi)) > 1}; }
static void openGuide(Screen from) {
    guideCard = cardOf(from == ITEM ? item() : E_());
    if (!guideCard) return;
    guideBack = from;
    pCardEnter();
    scr = GUIDE;
}
static void holdReset(void) {
    memset(&hold, 0, sizeof hold);
    if (curSaved && cur.secs) hold.state = HD_DONE, hold.secs[0] = cur.secs, hold.secs[1] = cur.other ? cur.other : cur.secs;
    pHoldEnter();
}
static int holdMs(void) {
    long long ms = osGetTime() - hold.t0;
    return hold.state == HD_RUN ? ms : hold.state == HD_PLACE || hold.state == HD_SWITCH ? (ms < 5000 ? 5000 - ms : 0) : 0;
}
static HoldView holdView(void) {
    static SetRec best, last;
    const Exercise *e = E_();
    SetRec *p = previousMark(day, exKey(e), setNo), *b = bestBefore(day, exKey(e));
    HoldView v = {.e = e, .art = artOf(e), .state = hold.state, .side = hold.side, .ms = holdMs(), .secs = {hold.secs[0], hold.secs[1]}, .w = cur.w, .set = setNo, .saved = curSaved, .calm = calm > 0, .at = blkOf(R_(), exi) + 1, .blocks = R_()->cali ? blkCount(R_()) : 0};
    goalReps(e, setNo, &v.lo, &v.hi);
    if (p) { last = *p; v.last = &last; }
    if (b) { best = *b; v.best = &best; }
    return v;
}
static void openBars(void) { pBarEnter(E_()->bar, barOf(E_()), barGuess(E_())); scr = BARS; }
// ¿Finalizar el entreno? Sin respuesta en 5 s, se cierra y el entreno sigue.
enum { END_MS = 5000, END_DEAF = 350 };
static u64 endT;               // desde cuando pregunta; 0, no pregunta
static float dimEnd(void) { return clamp01((osGetTime() - endT) / 130.0f); }
static void dim(float w) { rect(0, 0, w, 240, C2D_Color32(44, 14, 20, (int)(168 * dimEnd()))); }
static void startSet(void);
static WorkView workView(void) {
    static char name[NAME_LEN];
    int i = exi + wk.n;
    WorkView v = {.k = &wk, .at = blkOf(R_(), exi) + 1, .blocks = blkCount(R_()), .now = clockMs(), .calm = calm > 0, .back = wkBack};
    for (int k = 0; k < R_()->n - wk.n && !v.next; k++) { // el que tocara de verdad, como en nextUp: los ya hechos no
        const Exercise *e = &R_()->ex[(i + k) % R_()->n];
        if (setsDone(day, R_(), e) < e->sets) { snprintf(name, sizeof name, "%s", exName(&R_()->ex[blockFirst(R_(), e - R_()->ex)])); v.next = name; }
    }
    return v;
}
// ---------- ¡De vuelta a entrenar! ----------
// Se acabo el descanso en mitad de un minijuego: segundo y medio para cambiar de cabeza, y a la serie.

enum { BACK_MS = 1500 };
static u64 backT;
static bool hush;              // venia machacando botones: hasta que los suelte y pare un momento, nada responde
static void backOpen(void) {
    day = rest.day; rt = rest.rt; exi = rest.exi; setNo = rest.set;
    rest.end = 0;
    row = 0;
    loadSet();
    backT = osGetTime();
    hush = true;
    cheer = 0;
    scr = VUELTA;
}
static void backTop(void) {
    float t = (osGetTime() - backT) / 1000.0f, in_ = back(clamp01(t / 0.3f));
    rect(0, 0, 400, 240, RGB(255, 232, 160));
    for (int i = 0; i < 12; i++) {
        float a = t * 0.5f + i * 0.5236f, b = a + 0.2618f;
        u32 c = RGB(255, 214, 96);
        C2D_DrawTriangle(300, 130, c, 300 + 420 * cosf(a), 130 + 420 * sinf(a), c, 300 + 420 * cosf(b), 130 + 420 * sinf(b), c, 0);
    }
    rect(0, 212, 400, 28, th->floor);
    rect(0, 212, 400, 3, INK);
    rrect(262, 217, 80, 8, 4, th->floorD);
    sprite((int)(t * 6) % 2 ? M_GOOD : M_CURL, 236, 86 - 18 * fabsf(sinf(t * 9.4f)));
    const char *l[] = {T(TX_VUELTA_1), T(TX_VUELTA_2)};
    for (int i = 0; i < 2; i++) {
        float w = textW(F46, l[i]);
        tk = fminf(1, 214 / w) * (0.6f + 0.4f * in_);
        text(F46, 126 + 3, 54 + i * 58 + 3, C, SHADOW, l[i]);
        text(F46, 126, 54 + i * 58, C, i ? HOT : INK, l[i]);
        tk = 1;
    }
    moving = true;
}
static void bBack(void) {
    const Exercise *e = E_();
    char b[64], r[40];
    float y = 30 + 40 * (1 - back(clamp01((osGetTime() - backT) / 280.0f)));
    card(10, y, 298, 140, 14, 4, WHITE, HOT);
    text(F20, 159, y + 10, C, HOT, T(TX_VUELTA_TOCA));
    if (textW(F28, exName(e)) <= 276) text(F28, 159, y + 38, C, INK, exName(e)); else textFit(F20, 159, y + 43, C, INK, exName(e), 276);
    if (e->fmt) blkText(e, blockLen(R_(), exi), b, sizeof b); else snprintf(b, sizeof b, T(TX_SERIE_DE), setNo, e->sets);
    textFit(e->fmt ? F20 : F28, 159, y + 74, C, INK, b, 276);
    if (!e->fmt) text(F16, 159, y + 110, C, SOFT, goalText(e, setNo, true, r, sizeof r));
    moving = true;
    if (osGetTime() - backT >= BACK_MS) startSet();
}
static void top(void) {
    char b[160], w[16];
    if (scr == SPLASH) splashTop();
    else if (scr == BRIEF) briefTop();
    else if (scr == COUNT) countTop();
    else if (scr == REST) restTop();
    else if (scr == PROF) {
        header(NULL, T(TX_PERFILES), NULL);
        card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
        if (prAsk) {
            textFit(F20, 26, 36, L, HOT, profiles[prSel].name, 222);
            text(F16, 26, 66, L, INK, T(TX_QUITAR_ESTE_PERFIL_DE_LA));
            text(F16, 26, 92, L, INK, T(TX_SUS_DATOS_NO_SE_BORRAN));
            text(F16, 26, 110, L, INK, T(TX_SE_QUEDAN_EN_LA_TARJETA_SD));
        } else {
            text(F28, 26, 35, L, INK, T(TX_QUIEN_ENTRENA));
            text(F16, 26, 74, L, INK, T(TX_CADA_PERSONA_TIENE_SU_RUTINA));
            text(F16, 26, 91, L, INK, T(TX_SUS_PESOS_Y_SU_DIARIO));
            text(F16, 26, 113, L, HOT, T(TX_ENTRENANDO_SELECT_PASA_TURNO));
        }
        mascot(264, 62);
        bubble();
    } else if (scr == HOME) {
        int r = nextRoutine(today), done = halfDone(r), y, m, d;
        Routine *q = planOf(trainDay(), r);
        civilFromDay(today, &y, &m, &d);
        snprintf(b, sizeof b, "%s, %d %s", T(DAYS[weekday(today)]), d, T(MONTHS[m - 1]));
        header(NULL, b, NULL);
        card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
        text(F16, 26, 37, L, HOT, runningSession() ? T(TX_EN_MARCHA) : done ? T(TX_LO_DEJASTE_A_MEDIAS) : trained(today, NULL) ? T(TX_LA_PROXIMA_VEZ_TOCA) : T(TX_HOY_TOCA));
        lgHomeName(q->name);
        lgHomeMedal();
        timerTag(172, 36);
        int all = plannedSets(q);
        if (done) {
            if (q->cali) { done = blocksDone(trainDay(), q); all = blkCount(q); }
            textf(F16, 26, 99, L, INK, T(q->cali ? TX_BK_HECHOS : TX_DE_SERIES_HECHAS), done, all);
            rrect(26, 122, 218, 9, 4.5f, CARD);
            rrect(26, 122, fmaxf(9, 218.0f * done / all * ease(sa / 40.0f)), 9, 4.5f, LEAF);
        } else if (q->cali) { char l[32]; int nb = blkCount(q); snprintf(l, sizeof l, TN(TX_BK_BLOQUES, nb), nb); snprintf(b, sizeof b, T(TX_BK_BLOQUES_MIN), l, dayMins(q)); textFit(F16, 26, 107, L, INK, b, 224); }
        else textf(F16, 26, 107, L, INK, TN(TX_EJERCICIOS_SERIES, q->n), q->n, all);
        mascot(264, 62);
        bubble();
    } else if (scr == PICK) {
        Routine *q = R_();
        dateStr(day, w, sizeof w);
        header(NULL, T(TX_ELIGE_ENTRENO), w);
        if (pickTab == 2) {
            card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
            textFit(F28, 24, 34, L, INK, T(TX_BK_CARDIO), 222);
            textWrap(F16, 24, 72, L, INK, T(TX_BK_CARDIO_L), 224, 17);
            mascot(264, 62);
            bubble();
            return;
        }
        if (pickNone) { // aun no hay ninguno de esos
            card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
            textFit(F20, 24, 36, L, INK, T(TX_BK_VACIO_TITULO), 222);
            textWrap(F16, 24, 66, L, INK, T(TX_BK_VACIO), 224, 17);
            mascot(264, 62);
            return;
        }
        plate(rt, 12, 32, 374, 26);
        text(F20, 34, 32, L, WHITE, q->name);
        if (q->cali) {
            int nb = blkCount(q);
            textf(F16, 376, 35, R, WHITE, TN(TX_BK_BLOQUES, nb), nb);
            card(12, 64, 374, 146, 8, 4, CARD, CARD_E);
            blockRows(q, 70, nb <= 4 ? 34 : 134.0f / nb);
            textf(F16, 200, 215, C, INK, T(TX_BK_UNOS_MIN), dayMins(q));
            return;
        }
        textf(F16, 376, 35, R, WHITE, TN(TX_EJERCICIOS, q->n), q->n);
        card(12, 62, 374, 172, 7, 3, CARD, CARD_E);
        float dy = q->n > 9 ? 13.8f : 18.2f;
        for (int i = 0; i < q->n; i++) {
            float y = 66 + i * dy;
            SetRec plan, *p = startMark(q, &q->ex[i], 1, today + 1, &plan);
            textf(F16, 36, y, R, HOT, "%d", i + 1);
            textFit(F16, 44, y, L, INK, exName(&q->ex[i]), 236);
            if (p) text(F16, 376, y, R, p != &plan ? INK : SOFT, fmtMark(p, b, sizeof b));
            else text(F16, 376, y, R, SOFT, T(TX_NUEVO));
        }
    } else if (scr == MAP) {
        Exercise *e = E_();
        dateStr(day, w, sizeof w);
        header(NULL, R_()->name, w);
        card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
        if (mapAdd) { // elegido el circulo de añadir
            textFit(F20, 24, 40, L, HOT, T(R_()->cali ? TX_EE_BLOQUE : TX_EE_OTRO), 226);
            textWrap(F16, 24, 70, L, INK, T(TX_EE_ANADIR_L), 226, 19);
            mascot(264, 62);
            bubble();
            return;
        }
        if (R_()->cali) textf(F16, 24, 35, L, HOT, T(TX_BK_BLOQUE_DE), blkOf(R_(), exi) + 1, blkCount(R_()));
        else textf(F16, 24, 35, L, HOT, T(TX_EJERCICIO_DE), exi + 1, R_()->n);
        if (e->fmt) textFit(F16, 248, 35, R, SOFT, T(e->fmt == FM_EMOM ? TX_BK_FMT_EMOM : e->fmt == FM_CIRC ? TX_BK_FMT_CIRC : TX_BK_FMT_LADDER), 120);
        else if (e->timed) { char g[40]; Exercise all = *e; all.nPlan = 0; textf(F16, 248, 35, R, SOFT, "%d × %s", e->sets, goalText(&all, 1, false, g, sizeof g)); }
        else textf(F16, 248, 35, R, SOFT, e->repMin == e->repMax ? "%d × %d" : "%d × %d-%d", e->sets, e->repMin, e->repMax);
        bool wide = textW(F20, exName(e)) > 226;
        int mates = e->fmt ? blockLen(R_(), blockFirst(R_(), exi)) : 1;
        if (mates > 1) for (int i = 0; i < mates; i++) textFit(mates > 2 ? F13 : F16, 24, 52 + i * (mates > 2 ? 12.8f : 17), L, INK, exName(&R_()->ex[blockFirst(R_(), exi) + i]), 226); // los que van juntos
        else textFit(wide ? F16 : F20, 24, wide ? 55 : 52, L, INK, exName(e), 226);
        if (e->fmt) {
            int first = blockFirst(R_(), exi);
            const char *key = exKey(&R_()->ex[first]);
            const BlockRec *now = findBlock(day, R_()->name, key), *old = lastBlock(day, R_()->name, key);
            blkText(&R_()->ex[first], blockLen(R_(), first), b, sizeof b);
            const BlockRec *rec = now ? now : old;
            if (mates < 3 || !rec) textFit(F16, 24, mates > 2 ? 108 : mates > 1 ? 88 : 78, L, HOT, b, 226);
            if (mates > 2 && !rec) { mascot(264, 62); bubble(); return; }
            C2D_ViewTranslate(0, mates > 1 ? 2 : 0);
            if (rec && rec->fmt == FM_CIRC) textf(F16, 24, 106, L, now ? LEAF_E : INK, T(now ? TX_BK_HOY_VUELTAS : TX_BK_ANTES_VUELTAS), rec->full);
            else if (now) textf(F16, 24, 106, L, LEAF_E, T(TX_BK_HOY), now->reps, now->plan);
            else if (old) textf(F16, 24, 106, L, INK, T(TX_BK_ANTES), old->reps, old->plan);
            else textFit(F13, 24, 108, L, SOFT, T(TX_BK_PRIMERA), 226);
            C2D_ViewTranslate(0, mates > 1 ? -2 : 0);
            mascot(264, 62);
            bubble();
            return;
        }
        bool two_ = e->note[0] && drawNote(e, setsDone(day, R_(), e), 24, 74, 226, true) > 1;
        int rows = two_ ? 2 : 3, from = 1, per = e->sets > 2 * rows ? 2 * rows - 1 : 2 * rows; // si no caben todas, el ultimo hueco dice cuantas quedan
        while (from + per <= e->sets && setsDone(day, R_(), e) >= from + per - 1) from += per;
        int rest = e->sets - from - per + 1;
        float low = two_ ? 12 : e->note[0] ? 2 : 0, gap = two_ ? 14 : e->note[0] ? 14.5f : 15.5f; // la nota sube un poco y las series bajan
        bool any = false;
        float y = e->sets > 2 || e->note[0] ? 85 + low : 84;
        for (int s = from, f = e->sets > 3 || two_ ? F13 : F16; s <= e->sets && s < from + per; s++) {
            SetRec plan, *now = findSet(day, R_()->name, exKey(e), s), *p = now ? now : startMark(R_(), e, s, day, &plan);
            bool planned = p == &plan;
            if (!p) continue;
            any = true;
            fmtMark(p, b, sizeof b);
            if (e->sets > rows) { // dos columnas
                float x = s - from >= rows ? 142 : 24, yy = 84 + low + (s - from) % rows * gap;
                textf(f, x, yy + 2, L, now ? LEAF_E : HOT, "%d", s);
                text(f, x + (s > 9 ? 18 : 12), yy + 2, L, now ? LEAF_E : planned ? SOFT : INK, b);
                continue;
            }
            textf(f, 24, y, L, now ? LEAF_E : SOFT, now ? T(TX_SERIE_HECHA) : planned ? T(TX_SERIE_PLAN) : T(TX_SERIE_ANTES), s);
            text(f, 248, y, R, INK, b);
            y += two_ || e->sets > 2 ? gap : 19;
        }
        if (!any) text(F16, 24, 102, L, INK, T(TX_TU_PRIMERA_VEZ_CON_ESTE));
        else if (rest > 0) textf(F13, 142, 86 + low + (rows - 1) * gap, L, SOFT, T(TX_Y_MAS), rest);
        mascot(264, 62);
        bubble();
    } else if (scr == SETS || scr == PINS) {
        SetRec all = cur;
        if (scr == PINS && inAir(&cur.pins)) cur.w = loadWeight(load_(), &cur.pins); // todo cambia con el golpe, tambien aqui arriba
        setTop();
        cur = all;
    }
    else if (scr == MACH) machTop();
    else if (scr == PAD) pPadTop();
    else if (scr == DIARY && dTab == 3) pExtraTop(dDay);
    else if (scr == DIARY) {
        Diary d = diaryGet(dDay);
        int y, m, dd, n = diaryCount(&d);
        civilFromDay(dDay, &y, &m, &dd);
        snprintf(b, sizeof b, "%s, %d %s", T(DAYS[weekday(dDay)]), dd, T(MONTHS[m - 1]));
        header(NULL, b, NULL);
        static float fill; // la barra se llena poco a poco
        if (sa < 2) fill = 0;
        if (fabsf(fill - n) > 0.02f) { fill += (n - fill) * 0.14f; moving = true; } else fill = n;
        for (int i = 0; i < DIARY_ITEMS; i++) {
            float k = clamp01(fill - i);
            outline(14 + i * 28, 35, 25, 14, 5, 1.5f, k > 0.5f ? LEAF_E : CARD_E, mix(CARD, LEAF, k));
        }
        textf(F20, 386, 28, R, INK, T(TX_DE), n, DIARY_ITEMS);
        const char *head[] = {T(TX_MANANA), T(TX_ENTRENO), T(TX_NOCHE)};
        const char *lab[3][6] = {{T(TX_PESO_EN_AYUNAS), T(TX_CARDIO_30_MIN), T(TX_RECUPERACION)}, {T(TX_TIPO_DE_DIA), T(TX_ENTRENO), T(TX_SENS_ENTRENO)},
                                        {T(TX_PASOS), T(TX_AGUA), T(TX_SENS_DIETA), T(TX_COMIDA_LIBRE), T(TX_SUPLEMENTOS), T(TX_NOTAS)}};
        for (int c = 0; c < 3; c++) {
            float x = 10 + c * 128;
            card(x, 58, 121, 174, 8, 3, c == dTab ? SUN : CARD, c == dTab ? SUN_E : CARD_E);
            text(F20, x + 60, 59, C, c == dTab ? HOT : SOFT, head[c]);
            int k = c == 2 ? 6 : 3;
            char v[6][128];
            diaryValues(&d, c, v);
            for (int i = 0; i < k; i++) {
                float yy = 86 + i * (c == 2 ? 23 : 46);
                disc(x + 14, yy + 10, 7, v[i][0] ? LEAF_E : CARD_E);
                disc(x + 14, yy + 10, 5.5f, v[i][0] ? LEAF : CARD);
                textFit(F13, x + 25, yy + 2, L, INK, lab[c][i], 94);
                if (c < 2 && v[i][0]) textFit(F16, x + 25, yy + 16, L, HOT, v[i], 92);
            }
        }
    } else if (scr == WEEK) {
        calendarTop();
    } else if (scr == PROG) {
        static SetRec *h[24];
        static int n, forSel, born;
        if (sa < 2 || forSel != pSel) {
            n = nNames ? exerciseHistory(exNames[pSel], h, 24) : 0;
            forSel = pSel;
            born = tick;
        }
        header(NULL, T(TX_PROGRESO), NULL);
        static const char *xc;
        if (sa < 2 || born == tick) xc = nNames ? extraCode(exNames[pSel]) : NULL;
        const char *title = !nNames ? "" : xc && !n && !findExercise(exNames[pSel]) ? extraName(xc) : keyName(exNames[pSel]);
        textFit(textW(F28, title) <= 374 ? F28 : F20, 200, 28, C, INK, title, 374);
        card(12, 66, 374, 164, 9, 4, CARD, CARD_E);
        if (!n && xc) { pProgBars(xc, today); return; }
        if (!n) { text(F16, 200, 138, C, SOFT, T(TX_AUN_NO_HAY_SERIES_DE_ESTE)); return; }
        int val[24], lo = 1 << 30, hi = -(1 << 30), b = 0;
        char mark[40];
        const Exercise *pe = findExercise(exNames[pSel]);
        bool less = pe && pe->eq == EQ_ASSIST; // con goma, menos kilos es mejor
        bool body = true; // sin peso: cuentan las repeticiones
        for (int i = 0; i < n; i++) body &= h[i]->w == 0;
        for (int i = 0; i < n; i++) {
            val[i] = h[0]->secs ? h[i]->secs : body ? h[i]->reps : less ? -h[i]->w : (setScore(h[i]) + 25) / 50 * 50;
            if (val[i] < lo) lo = val[i];
            if (val[i] > hi) hi = val[i];
            if (setScore(h[i]) > setScore(h[b])) b = i;
        }
        if (xc) {
            char best[64];
            snprintf(best, sizeof best, T(TX_MEJOR), fmtMark(h[b], mark, sizeof mark));
            progPlain = body || h[0]->secs;
            pProgBoth(xc, today, h, val, n, best, progTag);
            return;
        }
        textf(F16, 24, 72, L, INK, T(TX_ULTIMA), fmtMark(h[n - 1], mark, sizeof mark));
        char left_[64], right_[64];
        snprintf(left_, sizeof left_, T(TX_ULTIMA), fmtMark(h[n - 1], mark, sizeof mark));
        snprintf(right_, sizeof right_, T(TX_MEJOR), fmtMark(h[b], mark, sizeof mark));
        text(F16, 374, 72, R, HOT, right_);
        float g0 = 24 + textW(F16, left_), g1 = 374 - textW(F16, right_);
        if (g1 - g0 > 92) lgMini((g0 + g1) / 2, 82, exNames[pSel]); // las cinco insignias, si caben entre las dos marcas
        float x0 = 74, x1 = 362, y0 = 194, y1 = 110;
        for (int i = 0; i < 4; i++) rect(x0 - 10, y1 + i * 28, x1 - x0 + 20, 1, TRACK);
        for (int i = 0; i < (hi == lo ? 1 : 2); i++) {
            int q = i ? lo : hi;
            if (body || h[0]->secs) textf(F13, 58, (i ? y0 : y1) - 8, R, SOFT, "%d", q); else textf(F13, 58, (i ? y0 : y1) - 8, R, SOFT, "%s%s", q < 0 ? "-" : "", fmtW(abs(q), w));
        }
        int span = h[n - 1]->day - h[0]->day;
        float px = 0, py = 0, upto = vx != 0 ? 0 : (tick - born) / 36.0f, tip = x0 + (x1 - x0) * ease(upto);
        if (vx != 0) born = tick;
        if (upto < 1.4f) moving = true;
        for (int pass = 0; pass < 2; pass++)
            for (int i = 0; i < n; i++) {
                float x = span ? x0 + (x1 - x0) * (h[i]->day - h[0]->day) / span : (x0 + x1) / 2;
                float yy = hi == lo ? y1 + 42 : y0 - (y0 - y1) * (val[i] - lo) / (hi - lo);
                if (!pass && i && px < tip) {
                    float k = x > tip ? (tip - px) / (x - px) : 1;
                    line(px, py, px + (x - px) * k, py + (yy - py) * k, 4, SKY);
                }
                if (pass && x <= tip + 0.5f) { disc(x, yy, i == n - 1 ? 7 : 5, INK); disc(x, yy, i == n - 1 ? 5 : 3, i == n - 1 ? SUN : i == b ? HOT : WHITE); }
                px = x; py = yy;
            }
        text(F13, 214, 209, C, SOFT, body ? T(TX_REPETICIONES) : less ? T(TX_KILOS_QUE_TE_QUITA_LA_GOMA) : T(TX_KILOS_ESTIMADOS_A_1));
        int y, m, d;
        civilFromDay(h[0]->day, &y, &m, &d);
        if (span) textf(F13, x0 - 10, 209, L, SOFT, "%d %s", d, T(MONTHS[m - 1]));
        civilFromDay(h[n - 1]->day, &y, &m, &d);
        textf(F13, x1 + 10, 209, R, SOFT, "%d %s", d, T(MONTHS[m - 1]));
    } else if (scr == SYNC) {
        pExportTop(netOk, netAddress());
    } else if (scr == DONE && done_.page == 2) wonTop();
    else if (scr == AWARDS) lgTop();
    else if (scr == NEWS) newTop();
    else if (scr == DONE) {
        header(NULL, done_.all ? T(TX_ENTRENO_COMPLETO) : T(TX_ENTRENO_TERMINADO), NULL);
        card(12, 32, 246, 108, 10, 4, BOARD, CARD_E);
        textFit(textW(F28, done_.name) <= 222 ? F28 : F20, 24, 34, L, INK, done_.name, 222);
        if (done_.cali) doneRows();
        const char *l[] = {T(TX_SERIES_V2), done_.vol > 0 ? T(TX_VOLUMEN) : T(TX_FIN_REPS), T(TX_RECORDS), T(TX_TIEMPO)};
        int rows = 0, shown = 2 + (done_.vol > 0 || done_.reps) + (done_.secs > 0);
        for (int i = 0; i < 4 && !done_.cali; i++) { // las cifras salen de una en una y suben contando
            if ((i == 1 && done_.vol <= 0 && !done_.reps) || (i == 3 && !done_.secs)) continue; // solo con el peso del cuerpo, las repeticiones
            int at = rows++;
            float t = clamp01((sa - 20 - at * 31) / 34.0f), y = shown > 3 ? 61 + at * 18.5f : 70 + at * 22;
            if (t <= 0) continue;
            text(F16, 24, y + 1, L, SOFT, l[i]);
            char v[24];
            if (i == 3) fmtTime(done_.secs * ease(t), v);
            else if (i == 1 && done_.vol > 0) thousands(v, done_.vol * ease(t)); else if (i == 1) snprintf(v, sizeof v, "%d", (int)(done_.reps * ease(t) + 0.5f)); else snprintf(v, sizeof v, "%d", (int)((i ? done_.recs : done_.sets) * ease(t) + 0.5f));
            text(F20, 172, y - 3, R, i == 2 && done_.recs ? HOT : INK, v);
        }
        float fall = clamp01((sa - 147) / 14.0f);
        if (done_.sets && fall > 0) medal(done_.cali ? 224 : 216, 94, done_.points, 1 + 0.8f * (1 - ease(fall)));
        mascot(264, 62);
        bubble();
    } else if (scr == CONF) {
        SettingsView v = settingsView();
        pSettingsTop(&v);
    } else if (scr == RESTORE) pRestoreTop(&rcv);
    else if (scr == ERASE) { EraseView v = eraseView(); pEraseTop(&v); }
    else if (scr == BARS) {
        BarView v = barView();
        pBarTop(&v);
    } else if (scr == ROUTS) { RoutsView v = routsView(); pRoutsTop(&v); }
    else if (scr == EDIT) { EditView v = editView(); pEditTop(&v); }
    else if (scr == ITEM) { ItemView v = itemView(); pItemTop(&v); }
    else if (scr == CATAL) { CatView v = catView(); pCatTop(&v); }
    else if (scr == GUIDE) { CardView v = guideView(); pCardTop(&v); }
    else if (scr == TIMED) { HoldView v = holdView(); pHoldTop(&v); }
    else if (scr == FORCE) { ForceView v = forceView(); pForceTop(&v); }
    else if (scr == WARD) { WhoView v = whoView(); pWhoTop(&v); }
    else if (scr == EXAM) { ExamView v = examView(); pExamTop(&v); }
    else if (scr == PARTY) { if (partyStep() > PA_NONE && partyStep() != PA_PLAY) pPartyTop(); }
    else if (scr == ARCADE) { ArcadeView v = arcadeView(); pArcadeTop(&v); }
    else if (scr == GAME) { GameView v = gameView(); if (v.step == GS_PLAY || v.step == GS_COUNT) v.g->top(); if (v.step != GS_PLAY) pGameTop(&v); }
    if (scr == MAP && endT) { C2D_ViewReset(); dim(400); }
    else if (scr == BLOCK) { WorkView v = workView(); pWorkTop(&v); }
    else if (scr == SKIN) pThemeTop(themeIndex(cfg.theme));
    else if (scr == TRY) { const Exercise *e = tryEx(); const SetRec *b_ = e ? bestSet(exKey(e), -1) : NULL; if (e) pTryTop(e, b_ && !b_->w ? b_->reps : 0, sa); }
    else if (scr == FORMATO) pFormatTop();
    else if (scr == NUMS) pNumsTop();
    else if (scr == VUELTA) backTop();
}

// ---------- Pantallas: abajo ----------
static void bProf(void) {
    int slots = nProfiles < MAX_PROFILES ? nProfiles + 1 : nProfiles;
    if (prAsk) {
        card(24, 50, 272, 120, 12, 4, WHITE, HOT);
        textFit(F20, 160, 64, C, INK, profiles[prSel].name, 240);
        float a = button(44, 110, 108, 40, 20, HOT, INK), b = button(168, 110, 108, 40, 20, LEAF, LEAF_E);
        keyText(F20, 98 + a, 116 + a, WHITE, T(TX_QUITAR_X), "X", true);
        keyText(F20, 222 + b, 116 + b, WHITE, T(TX_DEJAR_B), "B", true);
        if ((in.down & KEY_X) || tap(44, 110, 108, 40)) {
            prAsk = false;
            int i = prSel;
            if (i == active && !useProfile(i ? 0 : 1)) return;
            bool ok = removeProfile(i);
            prSel = active;
            saved(ok);
            if (ok) say(false, T(TX_PERFIL_QUITADO));
        } else if ((in.down & KEY_B) || tap(168, 110, 108, 40)) prAsk = false;
        return;
    }
    if ((in.rep & KEY_RIGHT) && prSel % 2 == 0 && prSel + 1 < slots) prSel++;
    if ((in.rep & KEY_LEFT) && prSel % 2) prSel--;
    if ((in.rep & KEY_DOWN) && prSel + 2 < slots) prSel += 2;
    if ((in.rep & KEY_UP) && prSel >= 2) prSel -= 2;
    if (prSel >= slots) prSel = slots - 1;
    int act = -1;
    focus(9 + (prSel % 2) * 152, 9 + (prSel / 2) * 66, 150, 60, 9);
    for (int i = 0; i < slots; i++) {
        float x = 12 + (i % 2) * 152, y = 12 + (i / 2) * 66;
        if (i == nProfiles) {
            float o = button(x, y, 144, 54, 7, CARD, CARD_E);
            text(F20, x + o + 72, y + o + 13, C, SOFT, T(TX_NUEVO_V2));
        } else {
            int c = profiles[i].id - 1;
            float o = button(x, y, 144, 54, 7, plateC(c), plateE(c));
            disc(x + o + 22, y + o + 27, 14, plateE(c));
            disc(x + o + 22, y + o + 22, 5, WHITE); // silueta
            rrect(x + o + 13, y + o + 28, 18, 9, 4.5f, WHITE);
            textFit(F20, x + o + 42, y + o + (i == active ? 5 : 13), L, WHITE, profiles[i].name, 94);
            if (i == active) text(F13, x + o + 42, y + o + 30, L, WHITE, T(TX_ABIERTO));
        }
        if (tap(x, y, 144, 54)) { prSel = i; act = i; }
    }
    u32 k = in.down;
    if (prSel < nProfiles) k |= footer((Hint[]){{"A", T(TX_ENTRAR), KEY_A}, {"X", T(TX_NOMBRE), KEY_X}, {"Y", T(TX_QUITAR), KEY_Y}, {"B", T(TX_ATRAS), KEY_B}}, 4);
    else k |= footer((Hint[]){{"A", T(TX_ANADIR), KEY_A}, {"B", T(TX_ATRAS), KEY_B}}, 2);
    if (k & KEY_A) act = prSel;
    if (k & KEY_B) scr = HOME;
    else if (act == nProfiles) kb = KB_ADD;
    else if (act >= 0) { 
        leaveSeat(); // con scr = PROF no guarda sitio, solo el descanso
        if (useProfile(act)) { homeSel = 0; day = trainDay(); scr = HOME; }
    }
    else if ((k & KEY_X) && prSel < nProfiles) kb = KB_RENAME;
    else if ((k & KEY_Y) && prSel < nProfiles) { if (nProfiles > 1) prAsk = true; else say(true, T(TX_TIENE_QUE_QUEDAR_UN_PERFIL)); }
}
static bool askGift(void);
// Un boton del menu, con su marco si es el elegido. 0: entrenar; 1 a 4: diario, calendario, progreso y sincronizar; 5: minijuegos.
static const struct { short x, y, w, h, r; } HB[6] = {{12, 7, 296, 61, 18}, {12, 77, 144, 40, 7}, {164, 77, 144, 40, 7}, {12, 124, 144, 40, 7}, {164, 124, 144, 40, 7}, {12, 171, 296, 36, 7}};
static void homeButton(int i, int sel, float ox) {
    float g = menuGrow(i), x = HB[i].x - g, y = HB[i].y - g, w = HB[i].w + 2 * g, h = HB[i].h + 2 * g, r = HB[i].r + g / 2;
    C2D_ViewReset();
    C2D_ViewTranslate(ox, 0);
    menuView(i, w, HB[i].x + HB[i].w / 2, HB[i].y + HB[i].h / 2);
    u32 edge = i ? plateE((int[]){1, 2, 0, 3, 4}[i - 1]) : SUN_E;
    if (i == sel) btnKey = KEY_A;
    float o = button(x, y, w, h, r, i ? plateC((int[]){1, 2, 0, 3, 4}[i - 1]) : pulse(SUN, SUN_HI), edge);
    if (menuTilted(i)) softBox(x + o, y + o, w, h, r, edge);
    x = HB[i].x + o;
    y = HB[i].y + o;
    if (!i) {
        const char *cta = halfDone(nextRoutine(today)) || runningSession() ? T(TX_SEGUIR_V2) : T(TX_A_ENTRENAR); // entreno a medias
        text(F46, x + 148, y, C, WHITE, cta); // borde blanco como de pegatina
        text(F46, x + 148, y + 2, C, WHITE, cta);
        text(F46, x + 148, y + 1, C, HOT, cta);
        return;
    }
    C2D_Image im = C2D_SpriteSheetGetImage(sheet, i == 5 ? I_GAME : I_DIARY + i - 1);
    float turn = menuIcon(i, sel, idleT < NAP), iy = y + (i == 5 ? 5 : 7);
    if (turn) C2D_DrawImageAtRotated(im, x + 9 + im.subtex->width / 2.0f, iy + im.subtex->height / 2.0f, 0, turn, NULL, 1, 1);
    else C2D_DrawImageAt(im, x + 9, iy, 0, NULL, 1, 1);
    if (i == 5) { text(F20, x + 42, y + 4, L, WHITE, T(TX_MINIJUEGOS)); return; }
    text(F20, x + 42, y - 2, L, WHITE, T(((Text[]){TX_DIARIO, TX_CALENDARIO, TX_PROGRESO, TX_EXP_EXPORTAR})[i - 1]));
    if (i == 2) { // un punto por entreno de la semana
        float gap = fminf(14, 84.0f / nRoutines); // con muchas rutinas, puntos mas pequenos
        for (int k = 0; k < nRoutines; k++) {
            bool did = false;
            for (int dd = weekStart(today); dd <= today; dd++) did |= trained(dd, routines[k].name);
            disc(x + 47 + k * gap, y + 29, fminf(5, gap * 0.45f), did ? SUN : edge);
        }
        return;
    }
    char b[40];
    if (i == 1) { Diary d = diaryGet(today); snprintf(b, sizeof b, T(TX_HOY_DE), diaryCount(&d), DIARY_ITEMS); }
    else if (i == 3) snprintf(b, sizeof b, TN(TX_EJERCICIOS, nNames), nNames);
    else snprintf(b, sizeof b, "%s", T(TX_EXP_MENU));
    text(F13, x + 42, y + 21, L, WHITE, b);
}
static u32 homeFooter(void) { return footer((Hint[]){{"SELECT", T(TX_PERFILES), KEY_SELECT}, {"X", T(TX_AJUSTES), KEY_X}, {"START", T(TX_SALIR), KEY_START}}, 3); }
static int tDir;
static int homeGone = -1; // boton recien abierto: sale por su cuenta, encima de la foto del menu sin el
static void homeFrame(int i, float x, float y, float w, float h, float r, float ox, bool slide_) {
    C2D_ViewReset();
    C2D_ViewTranslate(ox, 0);
    menuView(i, w, HB[i].x + HB[i].w / 2, HB[i].y + HB[i].h / 2);
    if (slide_) focus(x, y, w, h, r); else rrect(x, y, w, h, r, HOT);
}
static void homeMark(int i, float ox, bool slide_) { // marco del elegido
    float m = 3 + menuGrow(i);
    homeFrame(i, HB[i].x - m, HB[i].y - m, HB[i].w + 2 * m + 1, HB[i].h + 2 * m + 1, HB[i].r + m - 1, ox, slide_);
}
static void homeLeave(void) { // el boton abierto bota y se menea mientras la pantalla nueva ya entra: no hace esperar
    if (homeGone < 0 || !tT) return;
    float t = tT / (float)TN, ox = -tDir * 320 * menuAway(t);
    menuStep(homeGone);
    vx = 0.01f; // aqui no se hunde
    homeMark(homeGone, ox, false);
    homeButton(homeGone, homeGone, ox);
    C2D_ViewReset();
    C2D_ViewTranslate(ox, 0);
    menuSparks(HB[homeGone].x, HB[homeGone].y, HB[homeGone].w, HB[homeGone].h, t * 1.15f);
    vx = 0;
    C2D_ViewReset();
}
static void bHome(void) {
    if (askGift()) return;
    static const Screen dest[] = {PICK, DIARY, WEEK, PROG, SYNC};
    int was = homeSel;
    if (in.rep & KEY_DOWN) homeSel = homeSel == 0 ? 1 : homeSel < 3 ? homeSel + 2 : 5;
    if (in.rep & KEY_UP) homeSel = homeSel == 5 ? 3 : homeSel > 2 ? homeSel - 2 : 0;
    if ((in.rep & KEY_RIGHT) && (homeSel == 1 || homeSel == 3)) homeSel++;
    if ((in.rep & KEY_LEFT) && (homeSel == 2 || homeSel == 4)) homeSel--;
    if (homeSel != was) menuPick(homeSel);
    int act = in.down & KEY_A ? homeSel : -1, nr = nextRoutine(today);
    bool going = halfDone(nr) || runningSession(); // entreno a medias
    menuStep(homeSel);
    homeMark(homeSel, vx, true);
    for (int i = 0; i < 6; i++) {
        if (i != homeSel) homeButton(i, homeSel, vx);
        if (tap(HB[i].x, HB[i].y, HB[i].w, HB[i].h)) act = i;
    }
    homeButton(homeSel, homeSel, vx); // el ultimo, por encima de los demas
    bodyView();
    if (act >= 0) { menuPress(act); homeGone = act; }
    u32 k = in.down | homeFooter();
    if (k & KEY_START) quit = true;
    else if (k & KEY_X) go(CONF);
    else if (k & KEY_SELECT) go(PROF);
    else if (k & KEY_Y) { if (talk.n < talk.len) talk.n = talk.len; else speakNext(); }
    else if (act == 5) {
        homeSel = 5;
        openArcade();
    } else if (act == 0 && going) {
        homeSel = 0;
        day = trainDay();
        rt = nr;
        openMap(); // en marcha va directo a la serie que toca; si se corto, vuelve a pasar por la cuenta atras
        if (running()) openExercise(exi);
        else scr = BRIEF;
    } else if (act >= 0) {
        homeSel = act;
        if (dest[act] == SYNC) { saved(tidyData()); webToday = today; pExportEnter(); }
        go(dest[act]);
    }
}
static void openRouts(void);
static void pickTabs(bool live, int *to) { // arriba, las clases de dia
    static const Text NAME[3] = {TX_BK_NORMAL, TX_BK_CALISTENIA, TX_BK_CARDIO};
    for (int i = 0; i < 3; i++) {
        float x = 9 + i * 102, o = 0;
        bool on = i == pickTab;
        if (live) o = button(x, 6, 97, 28, 9, on ? SUN : CARD, on ? HOT : CARD_E); else outline(x, 6, 97, 28, 9, 2, on ? HOT : CARD_E, on ? SUN : CARD);
        text(F16, x + 48.5f + o, 9 + o, C, on ? HOT : INK, T(NAME[i]));
        if (live && tap(x - 2, 2, 101, 35)) *to = i;
    }
}
static void bPick(void) {
    static bool more;
    static float at;          // lo que ha subido la lista
    static int dragY;
    static bool dragged;
    if (sa < 2) { more = false; if (sa == 0 || !pickNone) pickTab = routines[rt].cali; }
    static bool tabTap; // han tocado «< >» en el pie: a la siguiente
    int to = pickTab;
    if (tabTap) { tabTap = false; to = (pickTab + 1) % 3; }
    pickTabs(true, &to);
    if (in.down & (KEY_LEFT | KEY_RIGHT)) { to = pickTab + (in.down & KEY_RIGHT ? 1 : -1); if (to < 0 || to > 2) { to = pickTab; cue(SFX_EDGE, 1); } }
    int list[MAX_ROUTINES], n = 0, sel = 0, next = nextRoutine(today), start = weekStart(day);
    bool turn = to != pickTab;
    pickTab = to;
    if (pickTab == 2) {
        pickNone = true;
        more = false;
        if (turn) { speak(SAY_QUOTE, "%s", T(TX_BK_CARDIO_F)); cue(SFX_PAGE, 1); }
        card(24, 78, 270, 76, 12, 3, CARD, CARD_E);
        text(F28, 159, 96, C, SOFT, T(TX_BK_PRONTO));
        u32 k = in.down | footer((Hint[]){{"< >", T(TX_PIE_TIPO), KEY_RIGHT}, {"B", T(TX_ATRAS), KEY_B}}, 2);
        if ((k & ~in.down) & KEY_RIGHT) tabTap = true;
        if (k & KEY_B) scr = HOME;
        return;
    }
    for (int i = 0; i < nRoutines; i++) if (routines[i].cali == (pickTab == 1)) list[n++] = i;
    if (turn) { more = false; at = 0; if (n) rt = list[0]; for (int i = 0; i < n; i++) if (list[i] == next) rt = next; }
    pickNone = !n;
    for (int i = 0; i < n; i++) if (list[i] == rt) sel = i;
    int rows = n + 1; // la ultima, para crear y cambiar
    if (more || !n) sel = n;
    int was = sel;
    if (in.rep & KEY_DOWN) sel = (sel + 1) % rows;
    if (in.rep & KEY_UP) sel = (sel + rows - 1) % rows;
    const float h = 28, step = 34, Y0 = 45;
    float most = fmaxf(0, rows * step + 4 - (213 - Y0 + 4));
    if (in.tap) { dragY = in.y; dragged = in.y < 40; }
    else if (in.touching && most > 0) { // con mas de las que caben, se arrastra
        if (abs(in.y - dragY) > 6) dragged = true;
        if (dragged) { at -= in.y - dragY; dragY = in.y; moving = true; }
    } else if (sel != was || sa < 2) at = fminf(fmaxf(at, (sel + 1.55f) * step + 4 - (213 - Y0 + 4)), (sel - 0.55f) * step); // asoma la fila siguiente
    at = fmaxf(0, fminf(at, most));
    bool open = in.down & KEY_A;
    focus(8, Y0 - 3 + sel * step - at, 304, h + 6, 9);
    for (int k = 0; k < rows; k++) {
        float y = Y0 + k * step - at;
        if (y > 212 || y + h < 36) continue;
        bool hitNow = most > 0 ? in.release && !dragged && hit(11, y, 298, h) && y + h / 2 < 212 && y + h / 2 > 40 : tap(11, y, 298, h);
        if (hitNow) { sel = k; open = true; tapHit = true; }
        if (k == n) {
            float o = button(11, y, 298, h, 7, SUN, SUN_E);
            text(F16, 160 + o, y + o + h / 2 - 11, C, HOT, T(TX_MIS_RUTINAS_CAMBIAR));
            continue;
        }
        int i = list[k];
        float o = plate(i, 11, y, 298, h);
        bool big = textW(F20, routines[i].name) <= 180;
        textFit(big ? F20 : F16, 34 + o, y + o + h / 2 - (big ? 14 : 11), L, WHITE, routines[i].name, 180);
        const char *st = T(TX_SIN_HACER);
        char b[32];
        bool now = false;
        const Routine *q = planOf(day, i);
        int did = routineSetsDone(day, q);
        if (did && q->cali) { snprintf(b, sizeof b, T(TX_BK_DE_BLOQUES), blocksDone(trainDay(), q), blkCount(q)); st = b; }
        else if (did) { snprintf(b, sizeof b, T(TX_DE_SERIES), did, plannedSets(q)); st = b; }
        else {
            for (int d = start; d < start + 7; d++) if (trained(d, routines[i].name)) { snprintf(b, sizeof b, T(TX_HECHO_EL), T(DAYS3[weekday(d)])); st = b; }
            if (st != b && i == next && day == trainDay()) { st = T(TX_TOCA); now = true; }
        }
        if (now) { float w = textW(F16, st) + 18; rrect(300 - w + o, y + o + h / 2 - 11, w, 22, 11, SUN); text(F16, 291 + o, y + o + h / 2 - 11, R, HOT, st); }
        else text(F16, 298 + o, y + o + h / 2 - 11, R, WHITE, st);
    }
    if (at > 0) { // las filas que suben pasan por debajo de las pestañas
        stripe(0, 40);
        pickTabs(false, NULL);
    }
    more = sel == n;
    if (!more) rt = list[sel];
    u32 k = in.down | footer((Hint[]){{"A", T(TX_VER), KEY_A}, {"L/R", T(TX_PIE_DIA), KEY_L}, {"< >", T(TX_PIE_TIPO), KEY_RIGHT}, {"B", T(TX_ATRAS), KEY_B}}, 4);
    if ((k & ~in.down) & KEY_RIGHT) tabTap = true;
    if (turn) cue(SFX_PAGE, 1);
    if (k & KEY_L) day--;
    if ((k & KEY_R) && day < today) day++;
    if (k & KEY_B) scr = HOME;
    else if (in.down & KEY_SELECT) nextPerson();
    else if (!open && !(k & KEY_A)) return;
    else if (more) { more = false; if (n || !nRoutines) ruSel = rt; openRouts(); }
    else openBrief();
}
static const char *nextName(void) { // nombre corto de quien va despues
    static char b[NAME_LEN];
    snprintf(b, sizeof b, "%s", profiles[(active + 1) % nProfiles].name);
    size_t n = strlen(b);
    while (n > 1 && textW(F13, b) > 52) {
        do n--; while (n && ((unsigned char)b[n] & 0xC0) == 0x80);
        strcpy(b + n, ".");
    }
    return b;
}
static int mapN(void) { return R_()->cali ? blkCount(R_()) : R_()->n; } // en calistenia, un circulo por bloque
static int mapEx(int k) { return R_()->cali ? blkAt(R_(), k) : k; }
static bool canAdd(void) { return running() && R_()->n < MAX_EX; }
static int mapSlots(void) { return mapN() + canAdd(); } // y el de añadir
static void nodePos(int i, float *x, float *y) {
    int r = i / 4, c = i % 4;
    if (r & 1) c = 3 - c;
    *x = 42 + c * 79;
    *y = mapSlots() > 8 ? 18 + r * 58 : 23 + r * 78;
}
// Nombre debajo de su numero, partido por palabras. Si no caben todas, no acaba en "en" o "de".
static void nodeName(int i, float x, float y, const char *s, u32 c, int max) {
    enum { W = 77 };
    static struct { char s[NAME_LEN], l[3][NAME_LEN]; int n, max; } memo[MAX_EX]; // medir es caro
    if (strcmp(memo[i].s, s) || memo[i].max != max) {
        char a[NAME_LEN];
        int n = 0;
        snprintf(memo[i].s, NAME_LEN, "%s", s);
        memo[i].max = max;
        memset(memo[i].l, 0, sizeof memo[i].l);
        snprintf(a, sizeof a, "%s", s);
        for (char *save, *w = strtok_r(a, " ", &save); w; w = strtok_r(NULL, " ", &save)) {
            char t[2 * NAME_LEN + 1], *l = memo[i].l[n];
            snprintf(t, sizeof t, "%s%s%s", l, *l ? " " : "", w);
            if (!*l || textW(F13, t) <= W) { snprintf(l, NAME_LEN, "%s", t); continue; }
            if (n + 1 < max) { snprintf(memo[i].l[++n], NAME_LEN, "%s", w); continue; }
            for (;;) { // no acaba en «con» ni en «de», aunque la palabra este sola en su renglon
                l = memo[i].l[n];
                char *e = strrchr(l, ' ');
                if (strlen(e ? e + 1 : l) > 3 || (!e && !n)) break;
                if (e) *e = 0; else { *l = 0; n--; }
            }
            break;
        }
        memo[i].n = n + 1;
    }
    for (int k = 0; k < memo[i].n; k++) textFit(F13, x, y + 11 * k, C, c, memo[i].l[k], W + 1);
}
static void openGuide(Screen from);
static void openLive(bool add);
static int ruDo(int (*what)(int, int), int i, int v);
static int doKeepDay(int i, int v);
// Lo que se ha cambiado hoy frente a la rutina. Devuelve cuantas cosas son; en b, las primeras.
static void newsLine(char *b, size_t n, const char *name, const char *fmt, ...) { // si no cabe se recorta el nombre, nunca lo que ha cambiado
    char cut[NAME_LEN + 2], tail[96];
    va_list a;
    va_start(a, fmt);
    vsnprintf(tail, sizeof tail, fmt, a);
    va_end(a);
    snprintf(cut, sizeof cut, "%s", name);
    for (size_t k = strlen(cut); snprintf(b, n, "%s%s", cut, tail), k > 1 && textW(F13, b) > 222;) {
        do k--; while (k && ((unsigned char)cut[k] & 0xC0) == 0x80);
        while (k && cut[k - 1] == ' ') k--;
        cut[k] = 0;
        for (char *sp; (sp = strrchr(cut, ' ')) && strlen(sp + 1) <= 3;) *sp = 0; // que no acabe en «con» o «de»
        k = strlen(cut);
        strcpy(cut + k, name[k] == ' ' ? "" : "."); // el punto, solo si se parte una palabra
    }
}
static int planNews(char (*b)[96], int max) {
    const Routine *q = R_(), *r = &routines[rt];
    int n = 0;
    bool moved = false;
#define NEWS(...) do { if (n < max) snprintf(b[n], sizeof *b, __VA_ARGS__); n++; } while (0)
#define ABOUT(e, t, ...) do { if (n < max) newsLine(b[n], sizeof *b, exName(e), T(t) + 2, ##__VA_ARGS__); n++; } while (0) // los tres textos empiezan por el nombre
    for (int i = 0, last = -1; i < q->n; i++) {
        const Exercise *e = &q->ex[i];
        int k = exOf(r, exKey(e));
        if (k < 0) { NEWS("+ %s", exName(e)); continue; }
        moved |= k < last;
        last = k;
        const Exercise *o = &r->ex[k];
        if (e->sets != o->sets && !e->fmt && !o->fmt) ABOUT(e, TX_EE_D_SERIES, e->sets, o->sets);
        else if (!sameExercise(e, o)) ABOUT(e, TX_EE_D_CAMBIADO);
    }
    for (int i = 0; i < r->n; i++) if (exOf(q, exKey(&r->ex[i])) < 0) ABOUT(&r->ex[i], TX_EE_D_QUITADO);
    if (moved) NEWS("%s", T(TX_EE_D_ORDEN));
#undef NEWS
#undef ABOUT
    return n;
}
// Una sola ventana: finalizar y, si hoy se ha cambiado algo, si se guarda tambien en la rutina.
static bool endAll, endKeep;    // endAll: ya esta todo hecho, y sin respuesta se finaliza; si no, sigue el entreno
static int nNews;
static char news[2][96];
static long long endWall;
static void openEnd(bool all) {
    endAll = all;
    endKeep = mapAdd = false;
    nNews = plansMine() && planChanged(day, rt) ? planNews(news, 2) : 0;
    endT = osGetTime();
    endWall = now();
    moving = true;
    if (all) saved(logroFull(day)); // por si se cierra la app sin contestar
}
static int endMs(void) { return endAll || nNews ? 10000 : END_MS; }
static void bEnd(void) {
    static int told;
    u64 ms = osGetTime() - endT;  // si cambia el reloj o se ha dormido, sale enorme y se cierra
    const int most = endMs();
    int left = ms < (u64)most ? (most - (int)ms + 999) / 1000 : 0;
    bool deaf = ms < (endAll ? 2 * END_DEAF : END_DEAF); // el segundo toque de uno doble no contesta
    bool stay = false, yes = false, set = false, other = false, flip = false;
    char b[96];
    float d, k = 1 - clamp01(ms / (float)most);
    const bool ch = nNews > 0;
    moving = true;
    btnKey = 0;
    C2D_ViewReset();
    dim(320);
    float h = ch ? 220 : endAll ? 212 : 188, y = (ch ? 8 : 14) + 26 * (1 - back(clamp01(ms / 220.0f)));
    card(26, y, 268, h, 14, 4, WHITE, HOT);
    text(F20, 160, y + (ch ? 4 : 7), C, INK, T(endAll ? TX_EE_TODO : TX_FIN_PREGUNTA));
    if (ch) { // lo cambiado, y si se guarda
        rrect(56, y + 33, 208, 6, 3, TRACK);
        if (k > 0.03f) rrect(56, y + 33, 208 * k, 6, 3, PEND);
        snprintf(b, sizeof b, T(endAll ? TX_EE_SOLO_EN : TX_EE_SIGUE_EN), left);
        textFit(F13, 160, y + 40, C, SOFT, b, 244);
        rect(42, y + 59, 236, 1.5f, CARD_E);
        for (int i = 0; i < 2 && i < nNews; i++) {
            bool rest_ = i == 1 && nNews > 2;
            if (rest_) snprintf(b, sizeof b, T(TX_EE_Y_MAS), nNews - 1); else snprintf(b, sizeof b, "%s", news[i]);
            disc(48, y + 72 + i * 15, 2.5f, HOT);
            textFit(F13, 56, y + 63 + i * 15, L, INK, b, 222);
        }
        snprintf(b, sizeof b, T(TX_EE_GUARDAR), R_()->name);
        keyText(textW(F16, b) > 200 ? F13 : F16, 160, y + (textW(F16, b) > 200 ? 97 : 94), INK, b, "X", false);
        bool no = pick(42, y + 116, 115, !endKeep, T(TX_EE_SOLO_HOY)), si = pick(163, y + 116, 115, endKeep, T(TX_EE_SIEMPRE));
        if (no || si || (in.down & (KEY_X | KEY_LEFT | KEY_RIGHT))) { endKeep = no ? false : si ? true : in.down & KEY_LEFT ? false : in.down & KEY_RIGHT ? true : !endKeep; flip = true; }
    } else if (endAll) {
        rrect(56, y + 94, 208, 8, 4, TRACK);
        if (k > 0.04f) rrect(56, y + 94, 208 * k, 8, 4, PEND);
        textf(F13, 160, y + 104, C, SOFT, T(TX_EE_SOLO_EN), left);
    } else {
        snprintf(b, sizeof b, "%d", left);
        tk = 1 + 0.25f * (1 - clamp01((ms % 1000) / 160.0f));
        text(F46, 160, y + 28, C, HOT, b);
        tk = 1;
        rrect(56, y + 84, 208, 8, 4, TRACK);
        if (k > 0.04f) rrect(56, y + 84, 208 * k, 8, 4, PEND);
    }
    if (endAll) {
        bool one = moreSets();
        float y1 = ch ? y + 146 : y + 38, h1 = ch ? 32 : 46;
        btnKey = KEY_A;
        d = button(42, y1, 236, h1, ch ? 15 : 18, LEAF, LEAF_E);
        keyText(ch ? F16 : F20, 160 + d, y1 + h1 / 2 - (ch ? 11 : 14) + d, WHITE, T(TX_FIN_SI), "A", true);
        yes = tap(42, y1, 236, h1 + 2);
        for (int i = one ? 0 : 1; i < 2; i++) { // otra serie y añadir; con cambios, en la misma fila
            float x = ch && one && i ? 163 : 42, y2 = ch ? y + 183 : y + 130 + i * 40, w = ch && one ? 115 : 236, h2 = ch ? 28 : 32;
            btnKey = i ? KEY_Y : KEY_L;
            d = button(x, y2, w, h2, 13, SUN, SUN_E);
            const char *s = !i ? T(ch ? TX_EE_OTRA_V2 : TX_EE_OTRA) : w < 200 ? T(TX_EE_ANADIR) : T(R_()->cali ? TX_EE_BLOQUE : TX_EE_OTRO);
            if (i && !canAdd()) { textFit(F13, x + w / 2 + d, y2 + h2 / 2 - 8 + d, C, SOFT, T(TX_EE_LLENO), w - 12); continue; }
            keyText(w < 200 ? F13 : F16, x + w / 2 + d, y2 + h2 / 2 - (w < 200 ? 8 : 11) + d, HOT, s, i ? "Y" : "L", false);
            if (tap(x, y2, w, h2 + 2)) *(i ? &other : &set) = true;
        }
        set |= one && (in.down & KEY_L);
        other |= canAdd() && (in.down & KEY_Y);
        stay = in.down & KEY_B; // al mapa, a corregir
    } else {
        float y1 = ch ? y + 146 : y + 102, h1 = ch ? 31 : 34, y2 = ch ? y + 182 : y + 144;
        btnKey = KEY_B;
        d = button(42, y1, 236, h1, 15, LEAF, LEAF_E);
        keyText(F16, 160 + d, y1 + h1 / 2 - 11 + d, WHITE, T(TX_FIN_SEGUIR), "B", true);
        stay = tap(42, y1, 236, h1 + 2) || (in.down & KEY_B);
        btnKey = KEY_A;
        d = button(42, y2, 236, h1, 15, CORAL, HOT);
        keyText(F16, 160 + d, y2 + h1 / 2 - 11 + d, WHITE, T(TX_FIN_SI), "A", true);
        yes = tap(42, y2, 236, h1 + 2);
    }
    yes |= in.down & KEY_A;
    bodyView();
    if (left != told && left && left < 5) cue(SFX_MOVE, 0.9f);
    told = left;
    if (!left) {
        endT = 0;
        if (!endAll) { cue(SFX_BACK, 1); say(false, T(TX_FIN_SIGUE)); return; }
        finAt = endWall + most / 1000; // si se ha dormido mientras tanto, ese rato no cuenta
        yes = true;
    } else if (deaf) return;
    else if (flip) { endT = osGetTime() - 400; endWall = now(); cue(SFX_PICK, 1); return; } // tiempo de sobra para pensarlo
    else if (stay) { endT = 0; cue(SFX_BACK, 1); return; }
    else if (set) { endT = 0; cue(SFX_OK, 1); extraSet(); return; }
    else if (other) { endT = 0; cue(SFX_OK, 1); openLive(true); return; }
    if (!yes) return;
    endT = 0;
    cue(SFX_OK, 1);
    if (endKeep && nNews) ruDo(doKeepDay, rt, 0);
    finish();
}
static void bJump(void) {
    u64 ms = osGetTime() - jump.t;
    char b[160], m[48], w[16];
    float y = 34 + 26 * (1 - back(clamp01(ms / 220.0f)));
    if (ms < 420) moving = true;
    btnKey = 0;
    C2D_ViewReset();
    rect(0, 0, 320, 240, C2D_Color32(44, 14, 20, (int)(140 * clamp01(ms / 130.0f))));
    card(20, y, 276, 150, 12, 4, WHITE, HOT);
    snprintf(b, sizeof b, lang == EN ? "%s?" : "¿%s?", fmtMark(&cur, m, sizeof m));
    textFit(textW(F28, b) <= 252 ? F28 : F20, 158, y + 6, C, INK, b, 252);
    snprintf(m, sizeof m, "%s kg", fmtW(jump.was, w));
    snprintf(b, sizeof b, T(TX_LG_SALTO), m);
    textWrap(F16, 158, y + 44, C, INK, b, 246, 18);
    btnKey = KEY_B;
    float o = button(32, y + 100, 120, 38, 19, CARD, CARD_E);
    btnKey = KEY_A;
    float q = button(164, y + 100, 120, 38, 19, LEAF, LEAF_E);
    keyText(F20, 92 + o, y + 105 + o, INK, T(TX_RE_CORREGIR), "B", false); keyText(F20, 224 + q, y + 105 + q, WHITE, T(TX_LG_SALTO_SI), "A", true);
    bool yes = (in.down & KEY_A) || tap(164, y + 100, 120, 40), no = (in.down & KEY_B) || tap(32, y + 100, 120, 40);
    bodyView();
    if (ms < END_DEAF) return; // el segundo toque de uno doble no contesta
    if (no) { jump.on = false; cue(SFX_BACK, 1); }
    else if (yes) { jump.on = false; jump.ok = true; recordSet(); }
}
static void bMap(void) {
    const Input kept = in;
    if (!running()) endT = 0;
    const bool asking = endT != 0;
    if (asking) { in = (Input){0}; } // lo de debajo no responde
    const bool live = running(), add = canAdd();
    mapAdd &= add;
    int n = mapSlots(), last = mapN(), at = mapAdd ? last : R_()->cali ? blkOf(R_(), exi) : exi, from = at, r = at / 4, dir = r & 1 ? -1 : 1, pop = popNode < 0 ? -1 : R_()->cali ? blkOf(R_(), popNode) : popNode;
    if ((in.rep & KEY_RIGHT) && at + dir >= 0 && at + dir < n) at += dir;
    else if ((in.rep & KEY_LEFT) && at - dir >= 0 && at - dir < n) at -= dir;
    if ((in.rep & KEY_DOWN) && (r + 1) * 4 < n) { at = (r + 1) * 8 - 1 - at; if (at >= n) at = n - 1; }
    if ((in.rep & KEY_UP) && r) at = r * 8 - 1 - at;
    if (at != from) mapAdd = add && at == last;
    if (!mapAdd && (at != from || R_()->cali)) exi = mapEx(at);
    bool open = in.down & KEY_A, big = n <= 8;
    float x, y, px, py, R0 = big ? 18 : 14;
    if (popNode >= 0 && vx == 0 && ++popT > 56) popNode = -1;
    if (popNode >= 0) moving = true;
    for (int i = 1; i < n; i++) { // camino de puntos; lo ya recorrido, en verde
        nodePos(i - 1, &px, &py);
        nodePos(i, &x, &y);
        if (py != y) continue;
        bool past = setsDone(day, R_(), &R_()->ex[mapEx(i - 1)]) >= R_()->ex[mapEx(i - 1)].sets;
        for (int k = 0; k < 4; k++) disc(px + (x - px) * (0.32f + 0.12f * k), y, 2.5f, i == last ? TRACK : past && !(i - 1 == pop && popT < 20 + k * 7) ? LEAF : PEND);
    }
    nodePos(at, &x, &y);
    focus(x - R0 - 4, y - R0 - 4, 2 * R0 + 8, 2 * R0 + 8, R0 + 4);
    if (add) {
        nodePos(last, &x, &y);
        disc(x + 2, y + 2, R0, SHADOW); disc(x, y, R0, LEAF_E); disc(x, y, R0 - 2, CARD);
        rect(x - 7, y - 2, 14, 4, LEAF); rect(x - 2, y - 7, 4, 14, LEAF);
        text(F13, x, y + R0 + (big ? 3 : 1), C, mapAdd ? HOT : LEAF_E, T(TX_EE_ANADIR));
        if (tap(x - 38, y - 20, 76, big ? 76 : 54)) { openLive(true); return; }
    }
    for (int i = 0; i < last; i++) {
        Exercise *e = &R_()->ex[mapEx(i)];
        int done = setsDone(day, R_(), e), mates = R_()->cali ? blockLen(R_(), mapEx(i)) : 1;
        bool s = i == at, full = done >= e->sets && !(i == pop && popT < 7);
        char name[NAME_LEN + 8];
        if (mates > 1) snprintf(name, sizeof name, "%s +%d", exName(e), mates - 1); else snprintf(name, sizeof name, "%s", exName(e));
        float r = R0;
        if (i == pop && popT >= 7) r *= 0.6f + 0.4f * back((popT - 7) / 22.0f);
        nodePos(i, &x, &y);
        disc(x + 2, y + 2, r, SHADOW);
        disc(x, y, r, full ? LEAF_E : s ? SUN_E : plateE(rt));
        disc(x, y, r - 2, full ? LEAF : s ? SUN : done ? PEND : plateC(rt));
        textf(big ? F20 : F16, x, y - (big ? 14 : 11), C, s && !full ? HOT : WHITE, "%d", i + 1);
        if (full) { disc(x + R0 - 3, y - R0 + 5, 9, WHITE); disc(x + R0 - 3, y - R0 + 5, 8, LEAF); sprite(I_OK, x + R0 - 11, y - R0 - 3); }
        else if (done && done < e->sets) { // empezado: las series que lleva. El color solo no basta: en algunos temas se parece al de la rutina
            char q[16];
            snprintf(q, sizeof q, "%d/%d", done, e->sets);
            float pw = textW(F13, q) + 10;
            outline(x + R0 + 2 - pw / 2, y - R0 - 3, pw, 16, 8, 1.5f, INK, WHITE);
            text(F13, x + R0 + 2, y - R0 - 3, C, INK, q);
        }
        nodeName(i, x, y + R0 + (big ? 3 : 1), name, s ? HOT : INK, big ? 3 : 2);
        if (tap(x - 38, y - 20, 76, big ? 76 : 54)) { if (s) open = true; exi = mapEx(i); mapAdd = false; }
    }
    float by = big ? 164 : 178, bh = big ? 40 : 29;
    bool full = setsDone(day, R_(), E_()) >= E_()->sets;
    bool more = full && !mapAdd && moreSets(), edit = false, extra = false;
    float mw = more ? 104 : 214, o;
    o = button(92, by, mw, bh, bh / 2, more ? CARD : pulse(SUN, SUN_HI), more ? CARD_E : SUN_E);
    if (mapAdd) textFit(F20, 199 + o, by + o + bh / 2 - 14, C, HOT, T(R_()->cali ? TX_EE_BLOQUE : TX_EE_OTRO), 200);
    else if (more) textf(F16, 144 + o, by + o + bh / 2 - 11, C, INK, T(TX_REPASAR_EL), at + 1);
    else textf(F20, 199 + o, by + o + bh / 2 - 14, C, HOT, full ? T(TX_REPASAR_EL) : T(TX_HACER_EL), at + 1);
    if (tap(92, by, mw, bh)) open = true;
    if (more) {
        btnKey = KEY_L;
        o = button(202, by, 104, bh, bh / 2, pulse(SUN, SUN_HI), SUN_E);
        keyText(F16, 254 + o, by + o + bh / 2 - 11, HOT, T(TX_EE_SERIE), "L", false);
        extra = tap(202, by, 104, bh) || (in.down & KEY_L);
    }
    if (live) {
        btnKey = KEY_Y;
        o = button(8, by, 78, bh, bh / 3, CARD, CARD_E);
        keyText(F13, 47 + o, by + o + bh / 2 - 8, INK, T(TX_EE_EDITAR), "Y", false);
        edit = tap(8, by, 78, bh) || (in.down & KEY_Y);
    }
    Hint hs[5] = {{"B", T(TX_ENTRENOS), KEY_B}};
    int nh = 1;
    if (!mapAdd && cardOf(E_())) hs[nh++] = (Hint){"R", T(TX_FI_FICHA), KEY_R};
    if (running()) hs[nh++] = (Hint){"X", T(TX_TERMINAR), KEY_X};
    else hs[nh++] = (Hint){"START", T(TX_INICIO_TECLA), KEY_START};
    if (nProfiles > 1) hs[nh++] = (Hint){"SELECT", nextName(), KEY_SELECT};
    u32 k = in.down | footer(hs, nh);
    if (asking) { in = kept; bEnd(); return; }
    if ((k & KEY_X) && live) { openEnd(false); cue(SFX_OK, 1); }
    else if (edit) { openLive(false); cue(SFX_OK, 1); }
    else if (extra) extraSet();
    else if (mapAdd && (open || (k & KEY_A))) openLive(true);
    else if (k & KEY_SELECT) nextPerson();
    else if ((k & KEY_R) && !mapAdd && cardOf(E_())) openGuide(MAP);
    else if (k & KEY_Y) { if (talk.n < talk.len) talk.n = talk.len; else speakNext(); }
    else if (k & KEY_B) scr = PICK;
    else if (k & KEY_START) scr = HOME;
    else if (open || (k & KEY_A)) openExercise(exi);
}
// ---------- Otro peso ----------
enum { PT_SET, PT_PLAN, PT_BLOCK, PT_NUM };
static int padTo, padAt;       // de donde se viene y que fila
static Screen padBack;
static Exercise padEx;
static void ruPlan(int i, int w);
static void openPad(int to, const Exercise *e, int w, int at) {
    padTo = to;
    padAt = at;
    padEx = *e;
    padBack = scr;
    if (kb) kb = KB_NONE;
    pPadEnter(&padEx, w, artOf(&padEx));
    scr = PAD;
}
static void bPad(void) {
    Act a = pPadBottom();
    if (!a.what) return;
    if (a.what == PD_QUITAR) {
        bool ok = ownDrop(&padEx, a.v);
        if (ok) { pPadDropped(); say(false, T(TX_PE_QUITADO)); }
        saved(ok);
        return;
    }
    if (a.what == PD_PONER) {
        if (padTo == PT_SET) setWeight(a.v);
        else if (padTo == PT_PLAN) ruPlan(padAt, a.v);
        else if (padTo == PT_NUM) nuWeight(padAt, a.v);
        else if (wk.w[padAt] != a.v) { wk.w[padAt] = a.v; wk.wSet = true; }
        if (a.i) { // el peso ya esta puesto: si no se puede guardar, solo se dice
            OwnResult r = ownPut(&padEx, a.v);
            if (r == OWN_FULL) say(true, T(TX_PE_LLENO)); else saved(r == OWN_OK);
        }
    }
    scr = padBack;
    calm = TN + 20;
    if (padTo == PT_BLOCK) wkPlace(&wk, clockMs()); // «Colocate» empieza de nuevo
}
static void changeW(int dir) {
    setWeight(nextWeight(load_(), cur.w, dir));
}
// Tecla de numero: papel, verde claro si entra en el objetivo, amarilla si esta elegida.
static int popKey;             // cuadros que le quedan al salto del numero recien elegido
static bool numKey(float x, float y, float w, float h, int v, bool sel, bool goal) {
    float g = sel && popKey ? ceilf(popKey / 4.0f) : 0;
    float o = button(x - g, y - g, w + 2 * g, h + 2 * g, 7, sel ? SUN : goal ? BOARD : CARD, sel ? HOT : goal ? LEAF : CARD_E);
    textf(F20, x + o + w / 2, y + o + h / 2 - 14, C, sel ? HOT : INK, "%d", v);
    return tap(x, y, w, h);
}
static void startSet(void) { // se acabo el descanso, o no hace falta mas
    rest.end = 0;
    restOver = false;
    calm = TN + 40; // un segundo: cambio de pantalla y margen
    slide = 1;
    if (E_()->fmt) openBlock(); else scr = setScreen();
}
static void moreRest(int secs) { // cambia este descanso y los siguientes
    int to = cfg.rest + secs;
    if (to < 15 || to > 600) return;
    cfg.rest = to;
    rest.end += secs * 1000;
    rest.len = rest.len + secs < 15 ? 15 : rest.len + secs;
    restDirty = true;
}
static void bRest(void) {
    int left = restLeft();
    if (in.rep & KEY_RIGHT) moreRest(15);
    if (in.rep & KEY_LEFT) moreRest(-15);
    card(8, 6, 302, 112, 10, 3, WHITE, left <= 3 ? HOT : CARD_E);
    text(F16, 159, 10, C, SOFT, T(TX_DESCANSO));
    textf(F46, 159, 26, C, left <= 3 ? HOT : INK, "%d:%02d", left / 60, left % 60);
    for (int i = 0; i < 2; i++) {
        btnKey = i ? KEY_RIGHT : KEY_LEFT;
        float x = i ? 238 : 18, o = button(x, 32, 62, 42, 8, SKY, RGB(32, 88, 150));
        text(F20, x + 31 + o, 39 + o, C, WHITE, i ? "+15" : "-15");
        if (tap(x, 32, 62, 42)) moreRest(i ? 15 : -15);
    }
    float part = rest.len ? clamp01((rest.end - (long long)osGetTime()) / (rest.len * 1000.0f)) : 0;
    rrect(22, 93, 274, 14, 7, TRACK);
    if (part > 0) rrect(22, 93, fmaxf(14, 274 * part), 14, 7, left <= 3 ? HOT : left <= 15 ? WARN : LEAF);
    float o = confirmButton(!calm, 16, 132, 220, 46, 23, pulse(SUN, SUN_HI), SUN_E);
    char sb[32];
    snprintf(sb, sizeof sb, E_()->fmt ? T(TX_BK_EMPIEZA) : T(TX_SERIE_A), setNo);
    keyText(textW(F28, sb) > 176 ? F20 : F28, 126 + o, (textW(F28, sb) > 176 ? 141 : 136) + o, calm ? SOFT : HOT, sb, "A", false);
    bool canPlay = restRoom() >= 30 * 60; // el mas corto
    o = button(246, 132, 58, 46, 10, canPlay ? plateC(4) : TRACK, canPlay ? plateE(4) : CARD_E);
    sprite(I_GAME, 262 + o, 133 + o);
    if (canPlay) keyTag(275 + o, 167 + o, "X", true); else text(F13, 275 + o, 159, C, SOFT, "X");
    textf(F13, 160, 189, C, SOFT, T(TX_ENTRE_SERIE_Y_SERIE), cfg.rest / 60, cfg.rest % 60);
    Hint hs[4] = {{"B", T(TX_MAPA), KEY_B}};
    int nh = 1;
    bool tried = trySet() && !routineSetsDone(day, R_());
    if (setNo > 1 || tried) hs[nh++] = (Hint){"L", T(TX_CORREGIR), KEY_L};
    if (nProfiles > 1) hs[nh++] = (Hint){"SELECT", nextName(), KEY_SELECT};
    u32 k = in.down | footer(hs, nh);
    bool go = !calm && (tap(16, 132, 220, 46) || (k & KEY_A)); // un doble toque al apuntar no se salta el descanso
    if (restOver || !restLeft()) startSet();
    else if (k & KEY_SELECT) nextPerson();
    else if (k & KEY_B) scr = MAP;
    else if (go) startSet();
    else if (!calm && ((in.down & KEY_X) || tap(246, 132, 58, 46))) restGame();
    else if ((k & KEY_L) && tried) openTry();
    else if ((k & KEY_L) && setNo > 1) { setNo--; loadSet(); row = 0; scr = E_()->timed ? TIMED : SETS; } // la que se acaba de apuntar; el descanso sigue
    else if (in.down & KEY_Y) { if (talk.n < talk.len) talk.n = talk.len; else speakNext(); }
}
static int listN, list[MAX_WEIGHTS]; // la ultima lista de pesos: con las flechas se puede volver a ella mientras la ficha esta abierta
static void openMach(void) {
    const Machine *m = machineOf(E_()->name);
    machOn = machHad = m != NULL;
    mach = m ? *m : newMachine(E_()->name);
    machWas = mach;
    listN = 0;
    mSel = 0;
    scr = MACH;
}
static const Text ART_NAME[NMQ] = {TX_SIN_DIBUJO, TX_PRESS_DECLINADO, TX_TRICEPS_EN_POLEA, TX_PRENSA, TX_EXTENSION_DE_CUADRICEPS, TX_CURL_FEMORAL, TX_ABDUCTORES, TX_GLUTEOS, TX_JALON, TX_REMO, TX_PAJAROS, TX_CRUNCH};
static void bMach(void) {
    enum { KIND, WEIGHTS, EXTRA, EMPTY, SIDE, BARS, ART, ROWS };
    const char *lab[] = {T(TX_SE_CARGA_CON), T(TX_PESOS), T(TX_PESA_EXTRA), T(TX_EN_VACIO), T(TX_APUNTO), T(TX_BARRAS), T(TX_DIBUJO)};
    const char *kinds[] = {T(TX_SIN_FICHA), T(TX_PLACAS), T(TX_POLEA), T(TX_DISCOS)};
    static const int steps[] = {100, 125, 200, 250, 500, 1000};
    char w[16], b[64];
    int rows = machOn ? ROWS : 1, dir = in.rep & KEY_RIGHT ? 1 : in.rep & KEY_LEFT ? -1 : 0;
    bool type = in.down & KEY_A;
    if (in.rep & KEY_DOWN) mSel = (mSel + 1) % rows;
    if (in.rep & KEY_UP) mSel = (mSel + rows - 1) % rows;
    if (mSel >= rows) mSel = 0;
    if (machOn && mSel == (mach.kind == LOAD_DISCS ? EXTRA : BARS)) mSel += in.rep & KEY_UP ? -1 : 1; // la que no toca se salta
    for (int r = 0; r < rows; r++) {
        float y = 4 + r * 29.5f, x0 = 98;
        if (mSel == r) { focus(3, y - 4, 314, 31, 9); rrect(6, y - 1, 308, 25, 7, CARD); }
        bool off = r == (mach.kind == LOAD_DISCS ? EXTRA : BARS);
        text(F13, 12, y + 3, L, off ? SOFT : mSel == r ? HOT : INK, lab[r]);
        int d = mSel == r ? dir : 0;
        if (r == KIND) {
            int now = machOn ? mach.kind + 1 : 0, to = now + d < 0 ? 0 : now + d > 3 ? 3 : now + d;
            for (int i = 0; i < 4; i++) if (pick(x0 + i * 53.5f, y, 51, i == now, kinds[i])) { to = i; mSel = r; }
            machOn = to > 0;
            if (to) mach.kind = to - 1;
        } else if (r == WEIGHTS || r == ART) { // flechas a los lados y el valor en medio
            for (int i = 0; i < 2; i++) {
                arrowButton(i ? 288 : x0, y, 22, 23, 4, i, true);
                if (tap(i ? 284 : x0 - 4, y - 2, 30, 27)) { d = i ? 1 : -1; mSel = r; }
            }
            if (r == ART) {
                mach.art = (mach.art + d + NMQ) % NMQ;
                textFit(F13, 204, y + 3, C, INK, T(ART_NAME[mach.art]), 158);
                continue;
            }
            if (mach.n) { listN = mach.n; memcpy(list, mach.w, sizeof list); }
            if (d && mach.n) { // la lista propia va antes que los saltos
                if (d > 0) { mach.n = 0; mach.step = steps[0]; }
            } else if (d < 0 && listN && mach.step <= steps[0]) { mach.n = listN; memcpy(mach.w, list, sizeof list); }
            else if (d) {
                int i = 0;
                while (i < 5 && steps[i] < mach.step) i++;
                i = steps[i] > mach.step && d > 0 ? i : i + d;
                mach.step = steps[i < 0 ? 0 : i > 5 ? 5 : i];
            }
            if (mach.n) snprintf(b, sizeof b, T(TX_PESOS_HASTA_KG), mach.n, fmtW(mach.w[mach.n - 1], w));
            else snprintf(b, sizeof b, T(TX_DE_EN_KG), fmtW(mach.step, w), w);
            if (pick(124, y, 160, false, b) || (type && mSel == r)) { kb = KB_LIST; mSel = r; }
        } else if (r == EXTRA && off) {
            text(F13, x0 + 4, y + 3, L, SOFT, T(TX_SOLO_SI_LLEVA_PLACAS_O_POLEA));
        } else if (r == EXTRA || r == EMPTY) {
            int *v = r == EXTRA ? &mach.extra : &mach.empty;
            if (!*v) strcpy(b, r == EXTRA ? T(TX_NO_TIENE) : T(TX_NO_LO_SE)); else snprintf(b, sizeof b, "%s kg", fmtW(*v, w));
            if (pick(x0, y, 88, false, b) || (type && mSel == r)) { kb = r == EXTRA ? KB_EXTRA : KB_EMPTY; mSel = r; }
            text(F13, 192, y + 3, L, SOFT, r == EXTRA ? T(TX_SE_SUMA_A_LA_PILA) : T(TX_NO_SE_SUMA_NUNCA));
        } else {
            for (int i = 0; i < 2; i++) {
                bool on = r == SIDE ? mach.side == i : mach.bars == i + 1;
                const char *l = r == SIDE ? (i ? T(TX_UN_LADO) : T(TX_EL_TOTAL)) : i ? T(TX_ABAJO_Y_ARRIBA) : T(TX_UNA);
                if (off) { if (!i) text(F13, x0 + 4, y + 3, L, SOFT, T(TX_SOLO_SI_LLEVA_DISCOS)); continue; }
                if (pick(x0 + i * 107, y, 104, on, l) || (d && i == (d > 0))) { if (r == SIDE) mach.side = i; else mach.bars = i + 1; if (!d) mSel = r; }
            }
        }
    }
    if (!machOn) {
        text(F16, 160, 70, C, INK, T(TX_LOS_PESOS_SUBEN_DE_LO_QUE));
        text(F16, 160, 92, C, SOFT, T(TX_ELIGE_COMO_SE_CARGA_PARA));
    }
    Hint hs[] = {{"B", T(TX_LISTO), KEY_B}, {"A", T(TX_ESCRIBIR), KEY_A}};
    bool can = machOn && (mSel == WEIGHTS || mSel == EXTRA || mSel == EMPTY);
    u32 k = in.down | footer(hs, can ? 2 : 1);
    if (!(in.down & KEY_A) && (k & KEY_A) && can) kb = mSel == WEIGHTS ? KB_LIST : mSel == EXTRA ? KB_EXTRA : KB_EMPTY;
    if (k & (KEY_B | KEY_START)) {
        kb = KB_NONE;
        if (mach.kind == LOAD_DISCS) mach.extra = 0;
        spyOn(); // lo que se pulse mientras se escribe en la SD no se pierde
        bool ok = saveMach();
        spyOff();
        saved(ok);
        fixLoad(E_(), &cur); // los discos pueden ir ahora de otra manera
        baseLoad = cur.pins;
        scr = SETS;
    }
}
static void bSets(void) {
    Exercise *e = E_();
    char w[16];
    bool prime = e->eq == EQ_PRIME, toPins = false;
    int lo, hi;
    goalReps(e, setNo, &lo, &hi);
    bool top = !row; // ya estaba arriba del todo
    if (in.rep & KEY_DOWN) row = row < 2 ? row + 1 : 2;
    if (in.rep & KEY_UP) row = row ? row - 1 : 0;
    int dx = in.rep & KEY_RIGHT ? 1 : in.rep & KEY_LEFT ? -1 : 0;
    if (dx && row == 0) { if (prime) toPins = true; }
    if (row == 0 && !prime && ((in.down & (KEY_LEFT | KEY_RIGHT) && dx) || faster(in.sideT))) changeW(in.side ? in.side : dx);
    int *reps = sideB ? &cur.other : &cur.reps;
    if (dx && row == 1 && *reps + dx >= sideB && *reps + dx <= 94) { *reps += dx; repPage = -1; }
    if (dx && row == 2 && cur.rir + dx >= 0 && cur.rir + dx <= 4) cur.rir += dx;

    card(8, 5, 302, 56, 10, 3, WHITE, row == 0 ? HOT : CARD_E);
    fmtW(cur.w, w);
    float tw = textW(F46, w);
    static int lastW;
    if (cur.w != lastW) { lastW = cur.w; popW = sa < 2 || vx != 0 ? 0 : 12; } // el numero bota al cambiar
    tk = 1 + 0.015f * popW;
    text(F46, 156, 5, C, INK, w);
    tk = 1;
    text(F16, fminf(156 + tw / 2 * (1 + 0.015f * popW) + 5, prime ? 218 : 223), 32, L, SOFT, "kg"); // se aparta cuando el numero bota
    if (prime) {
        float o = button(236, 13, 66, 38, 8, SKY, RGB(32, 88, 150));
        text(F20, 269 + o, 18 + o, C, WHITE, T(TX_PINES));
        text(F13, 20, 12, L, SOFT, T(TX_EN_CADA_BRAZO));
        if (tap(236, 8, 74, 50)) toPins = true;
    } else {
        char s[16];
        for (int i = 0; i < 2; i++) {
            btnKey = row ? 0 : i ? KEY_RIGHT : KEY_LEFT;
            float x = i ? 242 : 16, o = button(x, 12, 60, 40, 8, SKY, RGB(32, 88, 150));
            rrect(x + o + 22, 21 + o, 16, 4, 2, WHITE);
            if (i) rrect(x + o + 28, 15 + o, 4, 16, 2, WHITE);
            fmtW(abs(nextWeight(load_(), cur.w, i ? 1 : -1) - cur.w), s);
            text(F13, x + o + 30, 32 + o, C, WHITE, strcmp(s, "0") ? s : T(TX_TOPE_V2));
            if (tapHold(x, 12, 60, 40)) { changeW(i ? 1 : -1); row = 0; }
        }
    }
    { // el lapiz y la flecha de arriba: el numero se puede escribir
        if (prime) writeMark(22, 32, 44, 33); else writeMark(81, 11, 81, 31);
        if (tap(prime ? 8 : 80, 5, prime ? 224 : 158, 56) || (top && (in.down & KEY_UP))) { openPad(PT_SET, load_(), cur.w, 0); return; }
    }
    if (e->sides) { // dos fichas: lo que hizo cada lado
        char n[2][32];
        snprintf(n[0], 32, "%s: %d", T(TX_HO_LADO_1), cur.reps);
        snprintf(n[1], 32, "%s: %d", T(TX_HO_LADO_2), cur.other ? cur.other : cur.reps);
        for (int i = 0; i < 2; i++) if (pick(8 + i * 102, 62, 99, sideB == i, n[i])) {
            sideB = i;
            if (i && !cur.other) cur.other = cur.reps;
            row = 1;
            repPage = -1;
        }
        reps = sideB ? &cur.other : &cur.reps;
    } else text(F13, 12, 66, L, row == 1 ? HOT : INK, T(TX_REPETICIONES));
    bool discs = !prime && loadBars(e), sheet_ = false;
    if (e->eq == EQ_DUMBBELL && cur.w) { char one[16]; textf(F13, 306, 66, R, SOFT, T(TX_MANCUERNAS_2_DE_KG), fmtW(cur.w / 2, one)); }
    bool two = e->eq == EQ_MACHINE || e->eq == EQ_BAR; // maquina o barra, y discos
    if (e->eq == EQ_MACHINE) sheet_ = chip(208, 63, 102, "START", T(TX_MAQUINA));
    if (e->eq == EQ_BAR) {
        char lab[48];
        barLabel(lab, sizeof lab, e->bar, barOf(e));
        char *dot = strstr(lab, " · ");
        if (dot) *dot = 0; // aqui solo cabe el nombre
        sheet_ = chip(186, 63, 124, "START", lab);
    }
    if (discs && chip(e->eq == EQ_BAR ? 102 : two ? 122 : 226, 63, two ? 80 : 84, "X", T(TX_DISCOS))) toPins = true;
    int page = repPage >= 0 ? repPage : *reps < 5 ? 0 : 1 + (*reps - 5) / 10, base = page ? page * 10 - 5 : 0;
    for (int i = 0; i < 2; i++) { // flechas para ver mas numeros
        float x = i ? 283 : 8;
        bool on = i ? page < 9 : page > 0;
        arrowButton(x, 82, 27, 60, 6, i, on);
        if (on && tap(x, 78, 27, 68)) { repPage = page + (i ? 1 : -1); row = 1; }
    }
    for (int i = 0; i < 10; i++) {
        int v = base + i;
        if (v < 95 && numKey(39 + (i % 5) * 48.5f, 82 + (i / 5) * 33, 44, 27, v, v == *reps, v >= lo && v <= hi) && (v || !sideB)) { *reps = v; row = 1; repPage = page; }
    }
    text(F13, 12, 148, L, row == 2 ? HOT : INK, T(TX_RIR_LAS_QUE_TE_GUARDAS));
    for (int v = 0; v < 5; v++)
        if (numKey(8 + v * 34, 166, 29, 36, v, v == cur.rir, hasRir(e) && v >= e->rirMin && v <= e->rirMax)) { cur.rir = v; row = 2; }
    float o = confirmButton(!calm, 184, 160, 126, 42, 21, LEAF, LEAF_E);
    keyText(F20, 247 + o, 168 + o, calm ? SOFT : WHITE, curSaved ? T(TX_CORREGIR_A) : T(TX_APUNTAR_A), "A", true);
    if (calm && calm < 24 && (in.down & KEY_A)) calm = 24; // si sigue pulsando, espera a que pare
    u32 k = in.down;
    Hint hs[4] = {{"L/R", T(TX_SERIE_V3), KEY_R}, {"B", T(TX_MAPA), KEY_B}};
    int nh = 2;
    if (curSaved) hs[nh++] = (Hint){"Y", T(TX_BORRAR), KEY_Y};
    if (nProfiles > 1) hs[nh++] = (Hint){"SELECT", nextName(), KEY_SELECT};
    if (nh < 4 && cardOf(e)) hs[nh++] = (Hint){"?", T(TX_FI_FICHA), KEY_ZL}; // solo con el lapiz: ya no quedan botones
    k |= footer(hs, nh);
    if (k & KEY_SELECT) nextPerson();
    else if ((k & ~in.down) & KEY_ZL) openGuide(SETS);
    else if (k & KEY_B) { keepDraft(); scr = MAP; }
    else if (!calm && ((k & KEY_A) || tap(184, 160, 126, 42))) recordSet();
    else if (k & (KEY_R | KEY_L)) {
        int d = k & KEY_R ? 1 : -1;
        if (d > 0 && setNo == e->sets && moreSets()) { extraSet(); calm = 30; return; }
        setNo = setNo > e->sets ? (d > 0 ? 1 : e->sets) : (setNo - 1 + d + e->sets) % e->sets + 1;
        loadSet();
    } else if ((k & KEY_Y) && curSaved) {
        SetRec *s = findSet(day, R_()->name, exKey(e), setNo);
        if (s) { bool ok = deleteSet(s); if (ok) say(false, T(TX_SERIE_BORRADA)); saved(ok); }
        curSaved = false; // los valores siguen en pantalla: A la vuelve a apuntar
    } else if (toPins || ((k & KEY_X) && (prime || discs))) scr = PINS;
    else if (e->eq == EQ_MACHINE && (sheet_ || (k & KEY_START))) openMach();
    else if (e->eq == EQ_BAR && (sheet_ || (k & KEY_START))) openBars();
}
// ---------- Discos en los pines ----------
// Un disco se coge del estante, gira hasta ponerse de canto, entra por la punta del pin y golpea contra el tope.
static const float PLATE_R[NDISC] = {19, 18, 17, 16, 15, 14, 14}, PLATE_X[NDISC] = {27, 66, 103, 138, 171, 202, 232}; // en el estante, de frente
static const float PLATE_T[NDISC] = {16, 15, 13, 12, 10, 9, 8}, PLATE_H[NDISC] = {36, 33, 31, 28, 24, 21, 18}; // en el pin, de canto
enum { PEG_X = 104, PEG_TIP = 250, SHELF = 204, PUSH = 6, NFLY = 8, KMAX = 10 };
typedef struct { bool on, in; int d, p, k, t, t1; float x0, y0, side; } Fly; // in: va al pin; si no, vuelve al estante
static Fly fly[NFLY];
static float slabX[3][NDISC][KMAX];           // donde se dibuja cada disco puesto: se aparta poco a poco si entra otro delante
static int shakeT[3], shakeD[3], rackT[NDISC], totalT;
static float dragX, dragY, dragSide;          // el disco cogido sigue al lapiz; los grandes, con mas pereza
static int bars(void) { return loadBars(E_()); }
static float pegY(int p) { return bars() == 3 ? 50 + 39 * p : bars() == 2 ? 111 - 46 * p : 90; } // con dos, la de abajo es la primera
static float pegTip(int p) { return bars() == 2 && p ? 226 : PEG_TIP; } // la de arriba es algo mas pequeña
static float slotX(int p, int d, int k) {
    float x = PEG_X + k * (PLATE_T[d] + 1);
    for (int i = 0; i < d; i++) x += cur.pins.n[p][i] * (PLATE_T[i] + 1);
    return x;
}
// side: 0 de frente, 1 de canto. x e y, el centro.
static void drawPlate(float x, float y, int i, float side) {
    float h = 2 * PLATE_R[i] + (PLATE_H[i] - 2 * PLATE_R[i]) * side, w = 2 * PLATE_R[i] + (PLATE_T[i] - 2 * PLATE_R[i]) * side;
    if (side < 0.05f) {
        discFront(x, y, PLATE_R[i], i, i < 5 ? F16 : F13);
        return;
    }
    if (side < 0.85f) { // girando
        oval(x, y, w / 2, h / 2, INK);
        oval(x, y, w / 2 - 1.5f, h / 2 - 1.5f, discColor(i));
        return;
    }
    outline(x - w / 2, y - h / 2, w, h, 2.5f, 1.5f, INK, discColor(i));
    float l = roundf(x - w / 2); // canto: luz a un lado, sombra al otro y el buje en medio
    rect(l + 2, y - h / 2 + 3, 2, h - 6, mix(discColor(i), WHITE, 0.5f));
    rect(l + w - 4, y - h / 2 + 3, 2, h - 6, mix(discColor(i), INK, 0.35f));
    rect(l + 2, y - 4, w - 4, 1.5f, mix(discColor(i), INK, 0.35f));
    rect(l + 2, y + 3, w - 4, 1.5f, mix(discColor(i), INK, 0.35f));
}
static int inAir(Pins *p) {
    int n = 0;
    for (int i = 0; i < NFLY; i++) if (fly[i].on && fly[i].in && p->n[fly[i].p][fly[i].d]) { p->n[fly[i].p][fly[i].d]--; n++; }
    return n;
}
static Fly *newFly(void) {
    Fly *f = &fly[0];
    for (int i = 0; i < NFLY; i++) { if (!fly[i].on) return &fly[i]; if (fly[i].t > f->t) f = &fly[i]; }
    return f; // todos ocupados: el mas antiguo se da por llegado
}
static void toPeg(int p, int d, float x, float y, float side, int t1) {
    int k = cur.pins.n[p][d]++;
    if (k < KMAX) *newFly() = (Fly){true, true, d, p, k, 0, t1, x, y, side};
}
static void toRack(int d, float x, float y, float side, int t1) { *newFly() = (Fly){true, false, d, 0, 0, 0, t1, x, y, side}; }
static bool pegFull(int p) {
    int n = 0;
    for (int i = 0; i < NDISC; i++) n += cur.pins.n[p][i];
    if (n < barRoom(E_(), p)) return false;
    say(true, bars() == 3 ? T(TX_NO_CABEN_MAS_DISCOS_EN_ESE) : T(TX_NO_CABEN_MAS_DISCOS_EN_ESA));
    toastFull = true;
    shakeT[p] = 10;
    shakeD[p] = NDISC - 1;
    return true;
}
static void addDisc(int p, int d) { // del estante al pin
    if (pegFull(p)) return;
    toPeg(p, d, PLATE_X[d], SHELF - PLATE_R[d], 0, 7);
    rackT[d] = 8;
}
static void removeDisc(int p) { // el de mas afuera
    for (int i = NDISC - 1; i >= 0; i--) if (cur.pins.n[p][i]) {
        int k = --cur.pins.n[p][i];
        for (int j = 0; j < NFLY; j++) if (fly[j].on && fly[j].in && fly[j].p == p && fly[j].d == i && fly[j].k == k) { // aun no habia llegado
            fly[j].on = false;
            toRack(i, pegTip(p) + 10, pegY(p), 1, 0);
            return;
        }
        toRack(i, k < KMAX ? slabX[p][i][k] + PLATE_T[i] / 2 : pegTip(p), pegY(p), 1, 5);
        return;
    }
}
static void landOnPeg(Fly *f) { // golpe contra el tope: todo a la vez
    f->on = false;
    slabX[f->p][f->d][f->k] = slotX(f->p, f->d, f->k);
    shakeT[f->p] = 10;
    shakeD[f->p] = f->d;
    totalT = 10;
    kickT = KICK;
    kickPin = f->p;
    kickA = 0.13f - 0.015f * f->d;
    sfxPlay(SFX_DISC, (0.72f + 0.107f * f->d) * (bars() == 2 && f->p ? 1.12f : 1)); // el grande suena mas grave; en la barra de arriba, mas agudo
}
static float kgLeft[3] = {260, 260, 260};       // donde empiezan los kilos de cada fila
static float mouth(int p, int d) { return fminf(pegTip(p) + 8, kgLeft[p] - 3 - PLATE_T[d] / 2); } // por donde entra y sale un disco, sin tapar los kilos
static void drawFly(Fly *f) {
    moving = true;
    f->t++;
    int row = f->p;
    if (!f->in) for (int p = 0; p < bars(); p++) if (fabsf(f->y0 - pegY(p)) < 20) row = p;
    float t = f->t, x, y, side, in_ = mouth(row, f->d);
    if (f->in) {
        if (t <= f->t1) { // por el aire hasta la punta, poniendose de canto
            float q = ease(t / f->t1);
            x = f->x0 + (in_ - f->x0) * q;
            y = f->y0 + (pegY(f->p) - f->y0) * q - 10 * sinf(q * 3.1416f) * (f->t1 > 4);
            side = f->side + (1 - f->side) * q;
        } else { // empujado por el pin: arranca lento y llega rapido
            float q = drop((t - f->t1) / PUSH), to = slotX(f->p, f->d, f->k) + PLATE_T[f->d] / 2;
            float x0 = f->t1 ? in_ : f->x0, y0 = f->t1 ? pegY(f->p) : f->y0; // soltado encima del pin: sigue desde ahi
            x = x0 + (to - x0) * q;
            y = y0 + (pegY(f->p) - y0) * ease((t - f->t1) / 3);
            side = 1;
        }
        if (t >= f->t1 + PUSH) { landOnPeg(f); x = slotX(f->p, f->d, f->k) + PLATE_T[f->d] / 2; }
    } else if (t <= f->t1) { // sale por la punta
        x = f->x0 + (in_ - f->x0) * ease(t / f->t1);
        y = f->y0;
        side = 1;
    } else {
        float q = ease((t - f->t1) / 11.0f), x0 = f->t1 ? in_ : f->x0;
        x = x0 + (PLATE_X[f->d] - x0) * q;
        y = f->y0 + (SHELF - PLATE_R[f->d] - f->y0) * q;
        side = f->side * (1 - q);
        if (t >= f->t1 + 11) { f->on = false; rackT[f->d] = 4; }
    }
    drawPlate(x, y, f->d, side);
}
static void pegKg(int p, int kg, u32 back) { // back: color de la fila, para pintarlos por encima de un disco
    char w[16], b[24];
    bool wide = kg >= 10000; // con tres cifras, letra menor para no pisar la punta
    int f = wide ? F13 : F16;
    float y = pegY(p);
    snprintf(b, sizeof b, "%s kg", fmtW(kg, w));
    kgLeft[p] = 305 - textW(f, b);
    if (back) rrect(kgLeft[p] - 3, y - 10, 308 - kgLeft[p] + 3, 20, 6, back);
    text(f, 305, y - (wide ? 8 : 11), R, kg ? INK : LEAF_E, b);
}
static void bPins(void) {
    const Pins was = cur.pins;
    char w[16];
    int nb = bars(), dn = nb == 2 ? -1 : 1; // con dos barras, la primera esta abajo
    if (!nb) { scr = SETS; return; }
    if (pinSel >= nb) pinSel = 0;
    if (in.rep & KEY_DOWN) pinSel = (pinSel + nb + dn) % nb;
    if (in.rep & KEY_UP) pinSel = (pinSel + nb - dn) % nb;
    if (in.rep & KEY_LEFT) discSel = (discSel + NDISC - 1) % NDISC;
    if (in.rep & KEY_RIGHT) discSel = (discSel + 1) % NDISC;
    bool fresh = pinStill;
    if (pinStill) { // recien llegado: cada disco, ya en su sitio
        memset(fly, 0, sizeof fly);
        memset(shakeT, 0, sizeof shakeT);
        memset(rackT, 0, sizeof rackT);
        totalT = 0;
        for (int p = 0; p < 3; p++) for (int i = 0; i < NDISC; i++) for (int k = 0; k < KMAX; k++) slabX[p][i][k] = slotX(p, i, k);
        pinStill = false;
    }
    if (in.down & KEY_X) addDisc(pinSel, discSel);
    if (in.down & KEY_Y) removeDisc(pinSel);

    int over = -1, kg[3] = {0};
    for (int p = 0; p < nb; p++) {
        if (dragDisc >= 0 && hit(8, pegY(p) - 19, 304, 39)) over = p;
        kg[p] = pinTotal(&cur.pins, p); // lo que va por el aire todavia no pesa
        for (int j = 0; j < NFLY; j++) if (fly[j].on && fly[j].in && fly[j].p == p) kg[p] -= DISC[fly[j].d];
    }
    const Machine *mc = E_()->eq == EQ_MACHINE ? machineOf(E_()->name) : NULL;
    bool one = nb == 3 || (mc && mc->side); // el total es de un solo lado
    int all = loadWeight(load_(), &cur.pins), air = pinsTotal(&cur.pins) - kg[0] - kg[1] - kg[2];
    outline(64, 1, 192, 29, 6, 3, th->woodD, RGB(46, 98, 76)); // pizarra con el total
    text(F13, 76, 8, L, RGB(176, 212, 190), nb == 3 ? T(TX_CADA_BRAZO) : one ? T(TX_CADA_LADO) : T(TX_EN_TOTAL));
    if (totalT) { totalT--; moving = true; }
    tk = 1 + 0.018f * totalT;
    fmtW(all - (one ? air : 2 * air), w);
    float ww = textW(F28, w), sw = ww * tk;
    text(F28, 182, -3, C, totalT ? SUN : WHITE, w);
    tk = 1;
    text(F16, 182 + sw / 2 + 5, 7, L, totalT ? SUN : WHITE, "kg");
    rrect(9, 35, 306, 117, 9, SHADOW); // la maquina: una columna y tres pines
    outline(6, 32, 308, 117, 9, 2, CARD_E, BOARD);
    static float selY; // el marco y su fondo se mueven juntos
    float dSel = pegY(pinSel) - selY;
    if (fresh || fabsf(dSel) < 0.6f) selY = pegY(pinSel); else { selY += dSel * 0.45f; moving = true; }
    rrect(6, selY - 20, 308, 41, 9, pulse(HOT, RGB(250, 120, 40)));
    rrect(10, selY - 17, 300, 35, 6, CARD);
    if (over >= 0) rrect(10, pegY(over) - 17, 300, 35, 6, SUN);
    outline(83, 28, 17, 125, 4, 2, INK, E_()->eq == EQ_BAR ? STEEL : CORAL);
    rect(86, 32, 2, 117, E_()->eq == EQ_BAR ? WHITE : RGB(252, 170, 142));
    for (int i = 0; i < 4; i++) { disc(91.5f, 32 + i * 39 - (i == 3) * 1.5f + (i == 0) * 2, 2.5f, INK); }
    for (int p = 0; p < nb; p++) { // cada fila, un pin o una barra, en el mismo orden que en la maquina
        float y = pegY(p), dy = 0, tip = pegTip(p);
        u32 on = p == pinSel ? HOT : LEAF_E;
        if (nb == 3) { // numero que lleva escrito el pin
            disc(23, y, 10, on);
            text(F16, 23, y - 11, C, WHITE, (const char *[]){"3", "1", "2"}[p]);
            text(F16, 38, y - 11, L, p == pinSel ? HOT : INK, (const char *[]){T(TX_INICIO_PIN), T(TX_MEDIO), T(TX_FINAL)}[p]);
        } else {
            disc(20, y, p ? 5 : 7, on);
            disc(20, y, 2.5f, WHITE);
            text(F16, 31, y - 11, L, p == pinSel ? HOT : INK, nb == 1 ? T(TX_UN_LADO) : p ? T(TX_ARRIBA) : T(TX_ABAJO));
        }
        pegKg(p, kg[p], 0);
        if (shakeT[p]) { dy = (shakeT[p] & 2 ? 1 : -1) * (3 - 0.33f * shakeD[p]) * shakeT[p] / 10.0f; moving = true; }
        rrect(96, y - 5 + dy, tip - 96, 10, 4, INK);
        rrect(98, y - 3.5f + dy, tip - 99.5f, 7, 3, STEEL);
        rect(100, y - 2 + dy, tip - 105, 2, WHITE);
        outline(97, y - 12 + dy, 7, 24, 2, 1.5f, INK, STEEL); // tope
        float end = PEG_X;
        for (int i = 0; i < NDISC; i++) for (int k = 0; k < cur.pins.n[p][i] && k < KMAX; k++) {
            bool away = false;
            for (int j = 0; j < NFLY; j++) away |= fly[j].on && fly[j].in && fly[j].p == p && fly[j].d == i && fly[j].k == k;
            float to = slotX(p, i, k), *x = &slabX[p][i][k];
            if (away || to > tip - 6) { *x = to; continue; }
            if (fabsf(to - *x) < 0.6f) *x = to; else { *x += (to - *x) * 0.35f; moving = true; }
            drawPlate(*x + PLATE_T[i] / 2, y + dy, i, 1);
            end = *x + PLATE_T[i] + 1;
        }
        if (shakeT[p] > 4 && shakeD[p] < NDISC - 1) for (int i = 0; i < 4; i++) { // chispas en el punto del golpe
            float a = -1.1f + i * 0.73f, q = (10 - shakeT[p]) * 2.2f + 3;
            line(end + 1 + q * cosf(a), y + q * sinf(a) * 1.3f, end + 1 + (q + 5) * cosf(a), y + (q + 5) * sinf(a) * 1.3f, 2, SUN_E);
        }
        if (shakeT[p]) shakeT[p]--;
        if (p == over) { // hueco donde va a caer
            float gx = slotX(p, dragDisc, cur.pins.n[p][dragDisc]), h = PLATE_H[dragDisc];
            outline(gx, y - h / 2, PLATE_T[dragDisc], h, 2.5f, 1.5f, HOT, SUN);
        }
        if (tap(8, y - 19, 304, 39)) {
            pinSel = p;
            float best = 6;
            int bk = 0;
            for (int i = 0; i < NDISC; i++) for (int k = 0; k < cur.pins.n[p][i] && k < KMAX; k++) { // el disco mas cerca del lapiz
                float d = fabsf(in.x - slabX[p][i][k] - PLATE_T[i] / 2) - PLATE_T[i] / 2;
                if (d < best) { best = d; dragDisc = i; bk = k; }
            }
            if (dragDisc >= 0) {
                dragFrom = p;
                dragX = slabX[p][dragDisc][bk] + PLATE_T[dragDisc] / 2;
                dragY = y;
                dragSide = 1;
                for (int k = bk; k + 1 < KMAX; k++) slabX[p][dragDisc][k] = slabX[p][dragDisc][k + 1];
                cur.pins.n[p][dragDisc]--;
                for (int j = 0; j < NFLY; j++) if (fly[j].in && fly[j].p == p && fly[j].d == dragDisc) fly[j].on = false;
            }
        }
    }
    outline(3, 171, 245, 36, 5, 2, th->woodD, th->wood); // estante de madera
    outline(2, SHELF, 247, 8, 3, 1.5f, INK, th->woodL);
    for (int i = 0; i < NDISC; i++) {
        float x = PLATE_X[i], up = i == discSel ? 3 : 0, y = SHELF - PLATE_R[i] - up + rackT[i]; // al coger uno asoma el siguiente
        if (rackT[i]) { rackT[i]--; moving = true; }
        if (up) disc(x, y, PLATE_R[i] + 2.5f, HOT);
        drawPlate(x, y, i, 0);
        if (tap(x - PLATE_R[i] - 1, SHELF - 36, 2 * PLATE_R[i] + 2, 42)) {
            discSel = i;
            dragDisc = i;
            dragFrom = -1;
            dragX = x;
            dragY = y;
            dragSide = 0;
            rackT[i] = 8;
        }
    }
    if (!kg[0] && !kg[1] && !kg[2] && dragDisc < 0) text(F13, 267, 152, C, SOFT, T(TX_TOCA_UN_DISCO));
    if (nb < 3) text(F13, 111, 151, C, SOFT, T(TX_PON_UN_LADO_EL_OTRO_VA_IGUAL));
    else if (dragDisc < 0) { // el reparto de siempre: 25 al inicio y 75 en medio
        Pins q = cur.pins;
        normalSplit(&q);
        bool is = !memcmp(&q, &cur.pins, sizeof q), some = pinsTotal(&cur.pins) > 0;
        btnKey = KEY_R;
        float o = button(108, 152, 104, 16, 6, is && some ? LEAF : SKY, is && some ? LEAF_E : RGB(32, 88, 150));
        text(F13, 160 + o, 151 + o, C, WHITE, is && some ? T(TX_REPARTO_75_25) : T(TX_R_REPARTO_75_25));
        if ((tap(108, 151, 104, 19) || (in.down & KEY_R)) && some && !is) {
            cur.pins = q;
            memset(fly, 0, sizeof fly);
            for (int p = 0; p < 2; p++) { // cada disco entra desde la punta hasta su sitio
                for (int i = 0; i < NDISC; i++) for (int k = 0; k < KMAX; k++) slabX[p][i][k] = PEG_TIP - 16;
                shakeT[p] = 10;
                shakeD[p] = 2;
            }
            totalT = 10;
            kickT = KICK;
            kickPin = 1;
            kickA = 0.1f;
            sfxPlay(SFX_DISC, 0.8f);
        }
    }
    btnKey = KEY_A;
    float o = button(253, 168, 62, 38, 12, LEAF, LEAF_E);
    keyText(F13, 284 + o, 179 + o, WHITE, T(TX_A_LISTO), "A", true);
    for (int j = 0; j < NFLY; j++) if (fly[j].on) drawFly(&fly[j]);
    if (dragDisc >= 0 && in.touching) {
        float lag = 0.5f + 0.06f * dragDisc, side = over >= 0 ? 1 : 0; // sobre un pin se pone de canto
        dragX += (in.x - dragX) * lag;
        dragY += (in.y - dragY) * lag;
        dragSide += (side - dragSide) * 0.4f;
        if (fabsf(side - dragSide) < 0.04f) dragSide = side;
        if (fabsf(in.x - dragX) + fabsf(in.y - dragY) > 0.5f || side != dragSide) moving = true;
        if (over < 0) disc(dragX + 5, dragY + 7, PLATE_R[dragDisc], SHADOW);
        drawPlate(dragX, dragY, dragDisc, dragSide);
    }
    if (over >= 0) pegKg(over, kg[over], SUN); // al arrastrar, el disco queda por detras de los kilos
    if (in.release && dragDisc >= 0) {
        int d = dragDisc, from = dragFrom;
        bool still = from < 0 && over < 0 && fabsf(in.x - PLATE_X[d]) < PLATE_R[d] + 6 && in.y > SHELF - 54; // un toque, sin arrastrar
        dragDisc = -1;
        if (over >= 0) pinSel = over;
        if (still) { if (!pegFull(pinSel)) toPeg(pinSel, d, dragX, dragY, 0, 7); }
        else if (over >= 0 && !pegFull(over)) toPeg(over, d, dragX, dragY, dragSide, 0);
        else if (over >= 0 && from >= 0) toPeg(from, d, dragX, dragY, dragSide, over == from ? 0 : 5); // no cabe: vuelve a donde estaba
        else toRack(d, dragX, dragY, dragSide, 0);
    }
    Hint hs[] = {{"X", T(TX_PONER), KEY_X}, {"Y", T(TX_QUITAR), KEY_Y}, {"B", E_()->eq == EQ_PRIME ? T(TX_MAPA) : T(TX_VOLVER), KEY_B}, {"SELECT", nextName(), KEY_SELECT}};
    u32 k = in.down | footer(hs, nProfiles > 1 ? 4 : 3);
    if (!(in.down & KEY_X) && (k & KEY_X)) addDisc(pinSel, discSel);
    if (!(in.down & KEY_Y) && (k & KEY_Y)) removeDisc(pinSel);
    if (memcmp(&was, &cur.pins, sizeof was)) { // mirar los discos no cambia el peso; moverlos, si
        cur.w = loadWeight(load_(), &cur.pins);
        baseLoad = cur.pins;
    }
    if (k & KEY_SELECT) nextPerson();
    else if (k & KEY_B) { dropDisc(); scr = E_()->eq == EQ_PRIME ? MAP : SETS; if (scr == MAP) keepDraft(); }
    else if ((k & KEY_A) || tap(253, 168, 62, 38)) { dropDisc(); row = 1; scr = SETS; }
}
static void cycle(int *v, int lo, int hi, int dir) { // vacio -> lo .. hi -> vacio
    if (*v < 0) *v = dir > 0 ? lo : hi;
    else { *v += dir; if (*v > hi || *v < lo) *v = -1; }
}
static void openExtra(void);
static void diaryTab(int i) { dTab = i; dRow = 0; if (i == 3) pExtraEnter(); }
static void bDiary(void) {
    const char *tabs[] = {T(TX_MANANA), T(TX_ENTRENO), T(TX_NOCHE), T(TX_EX_EXTRAS)};
    const char *lab[3][6] = {{T(TX_PESO_EN_AYUNAS), T(TX_CARDIO_30_MIN), T(TX_RECUPERACION)}, {T(TX_TIPO_DE_DIA), T(TX_ENTRENO), T(TX_COMO_FUE)},
                                    {T(TX_PASOS), T(TX_AGUA), T(TX_COMO_FUE_LA_DIETA), T(TX_COMIDA_LIBRE), T(TX_SUPLEMENTOS), T(TX_NOTAS)}};
    Diary d = diaryGet(dDay);
    char v[6][128];
    if (dTab < 3) diaryValues(&d, dTab, v);
    int n = dTab == 2 ? 6 : 3;
    int act = -1;
    // Lo que tiene pocas respuestas se contesta con un toque.
    struct { int *v, lo, n; } quick[3][6] = {{{0}, {&d.cardio, 0, 2}, {&d.recovery, 1, 5}}, {{&d.type, 0, 2}, {0}, {&d.feel, 1, 5}},
                                             {{0}, {0}, {&d.diet, 1, 5}, {&d.freeMeal, 0, 2}, {&d.supps, 0, 2}, {0}}};
    bool put = false;
    float h = n == 6 ? 23 : 42, step = n == 6 ? 26 : 50;
    for (int i = 0; i < 4; i++) {
        float x = 8 + i * 77;
        bool s = i == dTab;
        rrect(x, 5, 73, 40, 8, s ? SUN_E : CARD_E);
        rrect(x + 2, 7, 69, 38, 6, s ? SUN : BOARD);
        text(F16, x + 36.5f, 9, C, s ? HOT : INK, tabs[i]);
    }
    rrect(5, 36, 310, 164, 8, SUN_E); // hoja de la pestana
    rrect(7, 38, 306, 160, 6, SUN);
    if (dTab == 3) {
        if (!xEdit) for (int i = 0; i < 3; i++) if (tap(8 + i * 77, 3, 75, 33)) { dTab = i; dRow = 0; return; }
        XAct a = pExtraBottom(dDay);
        if (a.what == XA_ATRAS) scr = dBack;
        else if (a.what == XA_OTRO) openExtra();
        else if (a.what == XA_TAB) { dTab = a.v < 0 ? 2 : 0; dRow = 0; }
        else if (a.what == XA_DIA && (a.v < 0 || dDay < today)) { dDay += a.v; slide = a.v; }
        return;
    }
    for (int i = 0; i < n; i++) {
        float y = 43 + i * step;
        outline(12, y, 296, h, 7, 2, i == dRow ? HOT : CARD_E, WHITE);
        disc(27, y + h / 2, 8, v[i][0] ? LEAF_E : CARD_E);
        disc(27, y + h / 2, 6.5f, v[i][0] ? LEAF : CARD);
        if (v[i][0]) sprite(I_OK, 19, y + h / 2 - 8);
        text(F16, 42, y + h / 2 - 11, L, INK, lab[dTab][i]);
        int *q = quick[dTab][i].v, m = quick[dTab][i].n;
        bool type = q == &d.type;
        float bw = type ? 66 : m == 2 ? 36 : n == 6 ? 23 : 25, bs = bw + (n == 6 ? 2 : 3), bh = n == 6 ? 17 : 28;
        for (int k = 0; k < m; k++) {
            int val = quick[dTab][i].lo + (m == 2 && !type ? 1 - k : k); // primero Si
            float x = 303 - bs * (m - k), yy = y + (h - bh) / 2;
            bool on = *q == val;
            outline(x, yy, bw, bh, 5, 1.5f, on ? HOT : CARD_E, on ? SUN : CARD);
            if (m == 5) textf(F16, x + bw / 2, yy + bh / 2 - 11, C, on ? HOT : INK, "%d", val);
            else text(F13, x + bw / 2, yy + bh / 2 - 8, C, on ? HOT : INK, type ? (val ? T(TX_DESCANSO) : T(TX_ENTRENO)) : val ? T(TX_SI) : T(TX_NO));
            if (tap(x, y, bs, h)) { *q = on ? -1 : val; put = true; dRow = i; }
        }
        if (!m) textFit(F16, 299, y + h / 2 - 11, R, v[i][0] ? HOT : SOFT, v[i][0] ? v[i] : "-", 110);
        if (!put && tap(12, y, 296, h)) { if (!m) act = i; dRow = i; }
    }
    if (diaryCount(&d) || d.notes[0]) text(F13, 160, 198, C, LEAF_E, T(TX_GUARDADO_PUEDES_CERRAR_Y));
    u32 k = in.down | footer((Hint[]){{"A", T(TX_RELLENAR), KEY_A}, {"L/R", T(TX_PIE_DIA), KEY_L}, {"< >", T(TX_PIE_PARTE), KEY_RIGHT}, {"B", T(TX_SALIR), KEY_B}}, 4);
    for (int i = 0; i < 4; i++) if (tap(8 + i * 77, 3, 75, 33)) { diaryTab(i); return; }
    if (put) { saved(diaryPut(&d)); return; }
    if (k & KEY_B) { scr = dBack; return; }
    if (k & KEY_L) { dDay--; slide = -1; return; }
    if (k & KEY_R) { if (dDay < today) { dDay++; slide = 1; } return; }
    if (in.rep & KEY_DOWN) dRow = (dRow + 1) % n;
    if (in.rep & KEY_UP) dRow = (dRow + n - 1) % n;
    if (k & KEY_RIGHT) { diaryTab((dTab + 1) % 4); return; }
    if (in.down & KEY_LEFT) { diaryTab((dTab + 3) % 4); return; }
    if (k & KEY_A) act = dRow;
    if (act < 0) return;
    switch (dTab * 10 + act) {
    case 0: kb = KB_BODY; return;
    case 1: cycle(&d.cardio, 0, 1, -1); break; // primero Si
    case 2: cycle(&d.recovery, 1, 5, 1); break;
    case 10: cycle(&d.type, 0, 1, 1); break;
    case 11: {
        int i = -1;
        for (int r = 0; r < nRoutines; r++) if (!strcmp(routines[r].name, d.training)) i = r;
        cycle(&i, 0, nRoutines - 1, 1);
        strcpy(d.training, i < 0 ? "" : routines[i].name);
        break;
    }
    case 12: cycle(&d.feel, 1, 5, 1); break;
    case 20: kb = KB_STEPS; return;
    case 21: kb = KB_WATER; return;
    case 22: cycle(&d.diet, 1, 5, 1); break;
    case 23: cycle(&d.freeMeal, 0, 1, -1); break;
    case 24: cycle(&d.supps, 0, 1, -1); break;
    case 25: kb = KB_NOTES; return;
    }
    saved(diaryPut(&d));
}
static void bWeek(void) { // calendario del mes: wStart es el dia 1 y wSel el dia elegido
    int first = weekStart(wStart), end = monthAfter(wStart, 1), rows = (end - 1 - first) / 7 + 1, y, m, d, old = wSel;
    bool diary = in.down & KEY_A, train = false;
    if (in.rep & KEY_LEFT) wSel--;
    if (in.rep & KEY_RIGHT) wSel++;
    if (in.rep & KEY_UP) wSel -= 7;
    if (in.rep & KEY_DOWN) wSel += 7;
    if (wSel > today) wSel = old; // a los dias que no han llegado no se va
    civilFromDay(wStart, &y, &m, &d);
    int turn = 0;
    for (int i = 0; i < 2; i++) { // mes anterior y siguiente
        float x = i ? 270 : 14;
        bool on = !i || end <= today; // aun no ha llegado
        arrowButton(x, 2, 34, 25, 5, i, on);
        if (on && tap(x - 4, 0, 42, 30)) turn = i ? 1 : -1;
    }
    char b[24];
    snprintf(b, sizeof b, "%s %d", T(LONG_MONTHS[m - 1]), y);
    text(F20, 159, 0, C, INK, b);
    const float x0 = 9, y0 = 43, cw = 43.2f, ch = 168.0f / rows;
    for (int i = 0; i < 7; i++) text(F13, x0 + cw * (i + 0.5f), 27, C, i > 4 ? HOT : SOFT, (char[]){T(TX_INICIALES)[i], 0});
    if (wSel >= wStart && wSel < end) focus(x0 + (wSel - first) % 7 * cw - 2, y0 + (wSel - first) / 7 * ch - 2, cw + 4, ch + 4, 8);
    // Primero todas las casillas, luego los numeros y luego las marcas: saltar de una textura a otra en cada dia sale caro.
    readMonth();
    static C2D_TextBuf nb;
    static C2D_Text num[31];
    static float numW[31];
    if (!nb && (nb = C2D_TextBufNew(64))) for (int i = 0; i < 31; i++) { // los numeros no cambian: se preparan una vez
        snprintf(b, sizeof b, "%d", i + 1);
        C2D_TextFontParse(&num[i], font[F16], nb, b);
        C2D_TextOptimize(&num[i]);
        C2D_TextGetDimensions(&num[i], fscale[F16], fscale[F16], &numW[i], NULL);
    }
    for (int pass = 0; pass < 4; pass++) for (int dd = wStart; dd < end; dd++) {
        int i = dd - first, j = dd - wStart, n = month.d[j].n, q = month.d[j].r;
        float x = x0 + i % 7 * cw + 1.5f, yy = y0 + i / 7 * ch + 1.5f, w = cw - 3, h = ch - 3;
        if (pass == 0) {
            u32 edge = dd == today ? HOT : n ? q >= 0 ? plateE(q) : INK : dd > today ? TRACK : CARD_E, fill = n ? q >= 0 ? plateC(q) : SOFT : dd > today ? CARD : month.d[j].rest ? BOARD : WHITE;
            outline(x, yy, w, h, 6, dd == today ? 2.5f : 1.5f, edge, fill);
            if (n > 1) rrect(x + w / 2, yy + 3, w / 2 - 3, h - 6, 4, month.d[j].r2 >= 0 ? plateC(month.d[j].r2) : SOFT); // dos entrenos el mismo dia
        } else if (pass == 1) {
            u32 col = n ? WHITE : dd > today ? CARD_E : dd == today ? HOT : INK;
            if (nb) C2D_DrawText(&num[j], C2D_WithColor | C2D_AtBaseline, roundf(x + (n ? 14 : w / 2) - numW[j] / 2), roundf(yy + h / 2 - 11 + fbase[F16]), 0, fscale[F16], fscale[F16], col);
        } else if (pass == 2) { if (n == 1) sprite(I_OK, x + w - 18, month.d[j].noted ? yy + h - 16 : yy + h / 2 - 8); } // con diario, debajo del punto
        else if (month.d[j].noted) disc(x + w - 6, yy + 6, 2.5f, n ? SUN : SUN_E);
    }
    for (int dd = wStart; dd < end && dd <= today; dd++) {
        int i = dd - first;
        if (tap(x0 + i % 7 * cw + 0.5f, y0 + i / 7 * ch + 0.5f, cw, ch)) { if (wSel == dd) diary = true; wSel = dd; }
    }
    u32 k = in.down | footer((Hint[]){{"A", T(TX_DIARIO), KEY_A}, {"X", trained(wSel, NULL) ? T(TX_ENTRENO) : T(TX_APUNTAR), KEY_X}, {"L/R", T(TX_MES), KEY_L}, {"B", T(TX_ATRAS), KEY_B}}, 4);
    if (k & KEY_L) turn = -1;
    if ((k & KEY_R) && end <= today) turn = 1;
    if (turn) {
        civilFromDay(wSel, &y, &m, &d);
        wStart = monthAfter(wStart, turn);
        int len = monthAfter(wStart, 1) - wStart;
        wSel = wStart + (d < len ? d : len) - 1; // el mismo dia del otro mes
        if (wSel > today) wSel = today;
        slide = turn;
        return;
    }
    if (wSel < wStart || wSel >= end) { // con las flechas se pasa de mes sin querer
        slide = wSel < wStart ? -1 : 1;
        wStart = monthOf(wSel);
    } else if (k & KEY_B) scr = HOME;
    else if ((train = k & KEY_X)) {
        const char *names[1];
        int r = dayRoutines(wSel, names, 1) ? routineIndex(names[0]) : -1;
        go(PICK);
        day = wSel;
        if (r >= 0) { rt = r; openBrief(); }
    } else if (diary || (k & KEY_A)) { dDay = wSel; dTab = dRow = 0; dBack = WEEK; scr = DIARY; }
}
// ---------- Logros, lo ganado y la pantalla de la actualizacion ----------
static Screen awBack;
static void openAwards(bool again) { goldNow(); awBack = scr; lgEnter(again); scr = AWARDS; }
static void bAwards(void) {
    if (lgBottom(T(awBack == PROG ? TX_PROGRESO : awBack == DONE ? TX_ATRAS : TX_INICIO_TECLA)) == LG_SALIR) scr = awBack == NEWS ? HOME : awBack;
}
static void bNews(void) {
    LgAct a = newBottom();
    if (a == LG_LOGROS) openAwards(false);
    else if (a == LG_SEGUIR) scr = HOME;
}
enum { DP_PERF, DP_WEEK, DP_WON };  // las hojas del resumen
static void doneNext(void) {
    bool won = done_.page == DP_PERF && !firstOwed && nSets && sets[nSets - 1].day == day;
    done_.page = won ? DP_WON : DP_WEEK;
    if (won) wonEnter(); else done_.at = sa + TN;
    slide = 1;
}
static void bWon(void) {
    LgAct a = wonBottom();
    if (a == LG_LOGROS) openAwards(false);
    else if (a == LG_SEGUIR) doneNext();
    else if (a == LG_ATRAS) { done_.page = DP_PERF; slide = -1; }
}
static void bProg(void) {
    enum { VIS = 7 };
    if (in.rep & KEY_DOWN) pSel = (pSel + 1) % nNames;
    if (in.rep & KEY_UP) pSel = (pSel + nNames - 1) % nNames;
    if (in.rep & (KEY_RIGHT | KEY_R)) pSel = pSel + VIS < nNames ? pSel + VIS : nNames - 1;
    if (in.rep & (KEY_LEFT | KEY_L)) pSel = pSel > VIS ? pSel - VIS : 0;
    bool keys = in.rep & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R); // con el lapiz la lista no se mueve bajo el dedo
    if (pSel < pTop + keys) pTop = pSel - keys; // se ve siempre la fila siguiente
    if (pSel >= pTop + VIS - keys) pTop = pSel - VIS + 1 + keys;
    pTop = pTop > nNames - VIS ? nNames - VIS : pTop;
    if (pTop < 0) pTop = 0;
    char w[32];
    static SetRec *mk[VIS]; // ultima marca de cada fila: solo se busca cuando cambia la lista
    static const char *xc[VIS];
    static int from = -1;
    if (sa < 2 || from != pTop) { from = pTop; for (int i = 0; i < VIS; i++) xc[i] = pTop + i < nNames ? extraCode(exNames[pTop + i]) : NULL; for (int i = 0; i < VIS; i++) mk[i] = pTop + i < nNames ? lastMark(exNames[pTop + i]) : NULL; }
    for (int i = pTop; i < pTop + VIS && i < nNames; i++) {
        float y = 5 + (i - pTop) * 29.5f;
        bool s = i == pSel;
        if (s) focus(5, y - 3, 294, 31, 9);
        card(8, y, 288, 25, 7, 2, CARD, CARD_E);
        const char *x = xc[i - pTop];
        char l[48];
        bool only = x && !mk[i - pTop];
        const char *v = only ? extraLast(x, today, l) : mk[i - pTop] ? fmtMark(mk[i - pTop], w, sizeof w) : T(TX_NUEVO);
        if (x) extraIcon(276 - textW(F16, v), y);
        textFit(F16, 18, y + 2, L, INK, only && !findExercise(exNames[i]) ? extraName(x) : keyName(exNames[i]), x ? fminf(180, 234 - textW(F16, v)) : 180);
        if (only) text(F16, 286, y + 2, R, LEAF_E, v);
        else if (mk[i - pTop]) text(F16, 286, y + 2, R, HOT, v);
        else text(F16, 286, y + 2, R, SOFT, T(TX_NUEVO));
        if (tap(8, y, 288, 28)) pSel = i;
    }
    if (nNames > VIS) {
        rrect(304, 6, 8, 202, 4, TRACK);
        float h = 202.0f * VIS / nNames;
        rrect(304, 6 + (202 - h) * pTop / (nNames - VIS), 8, h, 4, SUN_E);
    }
    u32 k = in.down | footer((Hint[]){{"Y", T(TX_LG_TITULO), KEY_Y}, {"X", T(TX_FO_TITULO), KEY_X}, {"B", T(TX_ATRAS), KEY_B}}, 3); // L y R siguen saltando de siete en siete
    if (k & KEY_Y) openAwards(false);
    else if (k & KEY_X) openForce();
    else if (k & KEY_B) scr = HOME;
}
static char *romText(const char *name) { // las rutinas y maquinas, para siempre: se usan cada vez que se abre un perfil
    FILE *f = fopen(name, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    char *t = n > 0 ? calloc(1, n + 1) : NULL;
    if (t && fread(t, 1, n, f) != (size_t)n) { free(t); t = NULL; }
    fclose(f);
    return t;
}
static void stopSharing(void) { netStop(); netOk = false; free((char *)webHistory); webHistory = NULL; }
static void bSync(void) {
    ExportAct a = pExportBottom(netOk, netVisits());
    if (a == XA_SHARE) {
        if (webSel.what == WEB_SETS || webSel.what == WEB_ALL) webHistory = romText("romfs:/historial.txt"); // lo que ya vino de Hevy no vuelve
        netReset();
        netOk = netStart();
        if (!netOk) pExportSay(false);
    } else if (a == XA_STOP) stopSharing();
    else if (a == XA_OUT) scr = HOME;
    else if (a == XA_TRAIN) go(PICK);
}
// ---------- Ajustes, copias y recuperar datos ----------
static void clockCopies(void) { long long n = now(); copyClock(n / 86400, n % 86400 / 60); }
static void backup(bool tell) { // la app se para mientras: se llama con la pantalla quieta
    static bool failed;
    clockCopies();
    spyOn();
    bool ok = !dataLost && flushData() && copyMake() == CP_OK;
    spyOff();
    copyWant = false;
    copyRuns++;
    if (ok) { failed = false; if (tell) say(false, T(TX_AJ_COPIA_HECHA)); }
    else if (tell || !failed) { failed = true; say(true, T(TX_COPIA_SIN_SITIO)); }
}
static void dateCopies(void) {
    for (int i = 0; i < rcv.n; i++) { // con la hora: puede haber varias del mismo dia
        copyDate(&copies[i], copyDates[i], sizeof *copyDates);
    }
}
static void listCopies(RcState state, bool first) {
    rcv.state = state;
    rcv.first = first;
    if (first) rcv.n = copyLast(&copies[0]); // al empezar, solo la buena
    else rcv.n = copyList(copies, MAX_COPIES);
    dateCopies();
    int at = 0, full = -1; // tras un borrado, lo que se busca es lo de antes de borrar, y no la copia de despues. Con varios, la que mas tenga
    for (int i = 0; i < rcv.n && !first && state == RC_ELEGIR; i++) if (copies[i].wiped && copies[i].sets && (full < 0 || copies[i].sets > copies[full].sets)) full = i;
    if (full >= 0 && (copies[full].sets >= copies[0].sets || copies[0].day - copies[full].day <= 1)) at = full;
    pRestoreEnter(at);
}
static bool openData(char *err, size_t n);
static void bRestore(void) {
    if (rcPick >= 0 && ++rcWait > 3) {
        char err[160] = "";
        clockCopies();
        saveRest();
        CopyResult r = copyRestore(copies[rcPick].path);
        rcPick = -1;
        rcv.state = r == CP_OK ? RC_HECHO : r == CP_NEWER ? RC_MAS_NUEVA : RC_FALLO;
        if (r == CP_OK) { noData = false; if (!openData(err, sizeof err)) rcv.state = RC_FALLO; }
        dateCopies(); // el idioma puede haber cambiado
        if (err[0]) say(true, err);
        sfxPlay(r == CP_OK ? SFX_RECORD : SFX_ERROR, 1);
    }
    Act a = pRestoreBottom(&rcv);
    if (rcPick >= 0) { moving = true; return; }
    if (a.what == RC_RECUPERAR) { rcPick = a.i; rcWait = 0; rcv.state = RC_TRABAJANDO; moving = true; }
    else if (a.what == RC_DE_CERO) {
        char err[160] = "";
        if (noData && !copySetAside()) { say(true, T(TX_COPIA_SIN_SITIO)); return; }
        noData = false;
        openData(err, sizeof err);
        if (err[0]) say(true, err);
        scr = SPLASH;
    } else if (a.what == RC_ATRAS && rcv.state == RC_PERDIDAS) { // se queda con lo que hay; la copia buena se aparta con su fecha
        if (copySetAside()) saved(acceptLost()); else saved(false);
        scr = SPLASH;
    } else if (a.what == RC_ATRAS) scr = CONF;
    else if (a.what == RC_SEGUIR) {
        if (noData || dataLost) listCopies(noData ? RC_ELEGIR : RC_PERDIDAS, noData);
        else { homeSel = 0; scr = rcv.first ? SPLASH : HOME; }
    }
}
static void bErase(void) {
    if (erWhat && ++erWait > 3) {
        char err[160] = "", dir[16] = "";
        bool all = erWhat == BO_CERO;
        erWhat = 0;
        clockCopies();
        saveRest();
        if (strlen(dataDir) > strlen(baseDir)) snprintf(dir, sizeof dir, "%s", dataDir + strlen(baseDir) + 1);
        spyOn();
        CopyResult r = dataLost || !flushData() ? CP_FULL : copyWipe(all ? NULL : dir);
        bool open = openData(err, sizeof err); // tambien si ha fallado: puede haberse quedado a medias, y se acaba al abrir
        spyOff();
        copyRuns++;
        if (r == CP_OK && open) {
            if (all) memset(seat, 0, sizeof seat);
            for (int i = 0; i < MAX_PROFILES; i++) if (seat[i].id == profiles[active].id) seat[i].id = 0;
            rest.end = 0;
            restOver = false;
            draft.id = 0;
            rt = exi = homeSel = 0;
            memset(&done_, 0, sizeof done_);
            sayLater(T(TX_BO_HECHO));
            scr = all ? SPLASH : HOME;
            if (all) sf = 0;
        } else say(true, err[0] ? err : T(TX_BO_FALLO));
        cue(r == CP_OK ? SFX_ERASE : SFX_ERROR, 1);
        return;
    }
    EraseView v = eraseView();
    Act a = pEraseBottom(&v);
    if (erWhat) { moving = true; return; }
    if (a.what == BO_ATRAS) scr = CONF;
    else if (a.what) { erWhat = a.what; erWait = 0; moving = true; }
}
static void bConf(void) {
    SettingsView v = settingsView();
    Act a = pSettingsBottom(&v);
    Settings was = cfg;
    if (a.what == AJ_IDIOMA) lang = cfg.lang = a.v;
    else if (a.what == AJ_MUSICA) cfg.music = a.v;
    else if (a.what == AJ_EFECTOS) cfg.sfx = a.v;
    else if (a.what == AJ_PASO) cfg.step = a.v;
    else if (a.what == AJ_COPIAR) backup(true);
    else if (a.what == AJ_VER_COPIAS) { listCopies(RC_ELEGIR, false); scr = RESTORE; }
    else if (a.what == AJ_BORRAR) {
        if (runningSession()) say(true, T(TX_BO_EN_MARCHA));
        else { pEraseEnter(); scr = ERASE; }
    } else if (a.what == AJ_TEMA) { pThemeEnter(themeIndex(cfg.theme)); scr = SKIN; }
    else if (a.what == AJ_ATRAS) scr = HOME;
    if (memcmp(&was, &cfg, sizeof cfg)) saved(saveSettings());
}
static void bSkin(void) {
    Act a = pThemeBottom(themeIndex(cfg.theme));
    if (a.what) scr = CONF;
    if (a.what != TE_PONER) return;
    memset(cfg.theme, 0, sizeof cfg.theme);
    if (a.i) strcpy(cfg.theme, THEMES[a.i].key); // el original no se apunta: el archivo queda como el de la 1.0
    bool good = saveSettings();
    if (good) say(false, T(TX_TM_PUESTO));
    saved(good);
}
// El tema que toca. Solo cambia fuera del entreno: al pasar el turno se queda el de quien lo abrio.
static void dress(C3D_RenderTarget *t) {
    themeSample(scr == SKIN ? pThemeLooking() : tT ? -2 : -1);
    int i = themeIndex(cfg.theme);
    if (i == th - THEMES || tT == 1 || !(scr == HOME || scr == CONF || scr == SPLASH)) return;
    themeSwap(i);
    C2D_SceneBegin(t);
    disc(0, 0, 1, CARD); // otra imagen antes: si la nueva cae en la misma direccion que la vieja, hay que volver a darsela a la grafica
}
// La barra del ejercicio que se esta haciendo.
static void bBars(void) {
    BarView v = barView();
    Act a = pBarBottom(&v);
    if (a.what == BR_ATRAS) scr = SETS;
    if (a.what != BR_ELEGIR && a.what != BR_SUMAR) return;
    int old = cur.bar;
    saved(barChoose(E_(), a.i, a.v, a.what == BR_ELEGIR));
    if (findSet(day, R_()->name, exKey(E_()), setNo)) loadSet(); // ya apuntada: se queda con la suya
    else { // los discos son los mismos: cambia el total. Sin barra contada hasta ahora, los kilos valen o no segun lo que ha dicho
        cur.bar = barOf(E_());
        if (old || a.what == BR_SUMAR) cur.w += cur.bar - old;
        if (cur.w < cur.bar) cur.w = cur.bar;
        fixLoad(E_(), &cur);
        baseLoad = cur.pins;
    }
    scr = SETS;
}
// ---------- Tus rutinas ----------
static void ruSaid(int r) { // lo que ha pasado al guardar
    if (r == PUT_OK) return;
    say(true, r == PUT_NOT_MINE ? T(TX_RU_ARCHIVO_MAL) : r == PUT_LATE ? T(TX_NO_SE_HA_GUARDADO_REVISA_LA) : T(TX_RU_NO_GUARDADA));
    toastFrames = 540;
}
// Al cambiar la lista, el entreno abierto, el descanso y el sitio de esta persona siguen siendo los mismos, aunque cambie su numero.
static int ruDo(int (*what)(int, int), int i, int v) {
    char open[NAME_LEN], resting_[NAME_LEN] = "", sat[NAME_LEN] = "";
    int me = -1;
    char exWas[NAME_LEN], exRest[NAME_LEN] = "";
    strcpy(open, R_()->name);
    strcpy(exWas, exKey(E_()));
    if (rest.end && rest.rt < nRoutines) strcpy(exRest, exKey(&planOf(rest.day, rest.rt)->ex[rest.exi]));
    if (rest.end && rest.rt < nRoutines) strcpy(resting_, routines[rest.rt].name);
    for (int k = 0; k < MAX_PROFILES; k++) if (seat[k].id == profiles[active].id) me = k;
    if (me >= 0 && seat[me].rt < nRoutines) strcpy(sat, routines[seat[me].rt].name);
    spyOn();
    int r = what(i, v);
    spyOff();
    rt = routineIndex(open);
    if (rt < 0) rt = 0;
    int same = exOf(R_(), exWas);
    exi = same >= 0 ? same : exi < R_()->n ? exi : 0;
    if (*resting_) {
        rest.rt = routineIndex(resting_);
        rest.exi = rest.rt < 0 ? -1 : exOf(planOf(rest.day, rest.rt), exRest);
        if (rest.exi < 0 || rest.set > planOf(rest.day, rest.rt)->ex[rest.exi].sets) rest = (Rest){0};
    }
    if (*sat) { seat[me].rt = routineIndex(sat); if (seat[me].rt < 0) seat[me].id = 0; }
    buildNames();
    ruSaid(r);
    return r;
}
static int doSave(int i, int v) { (void)i; (void)v; return ruSave(); }
static int doCopy(int i, int v) { (void)v; return ruCopy(i, &ruSel); }
static int doRemove(int i, int v) { (void)v; return ruRemove(i); }
static int doMove(int i, int d) { int r = ruMove(i, d); if (r <= PUT_LATE) ruSel = i + d; return r; }
static int doKeepDay(int i, int v) { (void)v; return ruKeepDay(day, i); }
static int doGift(int yes, int v) { (void)v; return takeGift(yes); }
static bool ruLater;             // no se pudo guardar: no insiste a cada cuadro, solo al salir o al volver a cambiar algo
static void ruKeep(void) {
    if (!ruDirty) { ruLater = false; return; }
    if (ruLater && scr == EDIT) return;
    int r = ruDo(doSave, 0, 0);
    ruLater = r > PUT_LATE;
    if (ruAt >= 0) ruSel = ruAt;
}
static void openRouts(void) {
    if (ruSel >= nRoutines) ruSel = 0;
    pRoutsEnter(ruSel);
    scr = ROUTS;
}
static void openEdit(void) { edSel = 0; pEditEnter(0); scr = EDIT; }
static bool dayNew;              // FORMATO: con que se empieza un dia de calistenia
static void openCatal(int fmt);
static void openLive(bool add) { // el entreno en marcha: la lista, o directo a añadir
    ruLater = mapAdd = false;
    ruOpenDay(day, rt);
    liveAdd = add;
    openEdit();
    edSel = R_()->cali ? blkOf(R_(), exi) : exi;
    pEditEnter(edSel);
    if (!add) return;
    if (ruWork.cali) { dayNew = false; pFormatEnter(false); scr = FORMATO; } else openCatal(-1);
}
static bool liveBack(void) { // guarda y vuelve al mapa. false: no se ha podido, y se queda en la lista con el aviso
    ruLater = false;
    ruKeep();
    if (ruDirty && ruWork.n) { liveAdd = false; scr = EDIT; return false; }
    if (liveAdd) { exi = blockFirst(R_(), R_()->n - 1); say(false, T(TX_EE_ANADIDO)); }
    ruDirty = liveAdd = false;
    ruDay = -1;
    popNode = -1;
    scr = MAP;
    return true;
}
static void liveLeave(void) { liveAdd = ruDirty = false; ruDay = -1; scr = MAP; } // sin añadir nada
static int addFmt = -1;          // formato del bloque que se esta añadiendo; -1, un ejercicio de una rutina normal
static bool catExtra;
static void findCards(void) {
    catN = catFind(catList, catHas, catGroup, catMuscle, catText);
    int n = 0;
    for (int i = 0; i < catN; i++) { // en un aguante, solo lo que se aguanta; en series, lo demas
        const Card *c = &catalog[catList[i]];
        if (addFmt == FT_HOLD ? !c->timed : (addFmt == FT_SETS || addFmt == FT_LADDER) && c->timed) continue;
        Exercise e = ruFromCard(c);
        if (addFmt >= 0 && addFmt < FT_SETS && nuHas(&e)) catHas[catList[i]] = true;
        catList[n++] = catList[i];
    }
    if (catExtra) memset(catHas, 0, sizeof catHas); // en el diario se puede repetir
    catN = n;
    if (!catN) speak(SAY_QUOTE, "%s", T(TX_CA_NADA));
}
static bool newCali;             // la que se va a crear es de calistenia
static void openCatal(int fmt) {
    catExtra = false;
    if (fmt != addFmt) { catMuscle = -1; catText[0] = 0; catGroup = fmt < 0 ? -1 : CG_CALIS; }
    addFmt = fmt;
    findCards();
    pCatEnter();
    scr = CATAL;
}
static bool catExtra; // el catalogo esta abierto desde el diario
static void openExtra(void) {
    addFmt = -1;
    catGroup = CG_BODY;
    catMuscle = -1;
    catText[0] = 0;
    catExtra = true;
    findCards();
    pCatEnter();
    scr = CATAL;
}
static void bRouts(void) {
    RoutsView v = routsView();
    Act a = pRoutsBottom(&v);
    bool full = nRoutines >= MAX_ROUTINES;
    if (a.what == RU_ATRAS) { scr = PICK; rt = ruSel < nRoutines ? ruSel : 0; }
    else if (a.what == RU_NUEVA) { if (full) say(true, T(TX_RU_COACH_LLENO)); else if (a.v) { dayNew = true; pFormatEnter(true); scr = FORMATO; } else { newCali = false; kb = KB_RNEW; } }
    else if (a.i < 0 || a.i >= nRoutines) return;
    else if (a.what == RU_ABRIR || a.what == RU_BORRAR) {
        ruSel = a.i;
        if (a.i == liveRoutine()) say(true, T(TX_RU_EN_MARCHA));
        else if (a.what == RU_ABRIR) { ruOpen(a.i); openEdit(); }
        else if (nRoutines < 2) say(true, T(TX_RU_COACH_UNA));
        else { ruDo(doRemove, a.i, 0); if (ruSel >= nRoutines) ruSel = nRoutines - 1; }
    } else if (a.what == RU_COPIAR) { if (full) say(true, T(TX_RU_COACH_LLENO)); else ruDo(doCopy, a.i, 0); }
    else if (a.what == RU_MOVER && a.i + a.v >= 0 && a.i + a.v < nRoutines) ruDo(doMove, a.i, a.v);
}
static void bEdit(void) {
    EditView v = editView();
    Act a = pEditBottom(&v);
    if (a.what == ED_NOMBRE) kb = KB_RNAME;
    else if (a.what == ED_MAS) {
        if (ruWork.n >= MAX_EX) { say(true, T(TX_ED_LLENA)); return; }
        if (ruWork.cali) { dayNew = false; pFormatEnter(false); scr = FORMATO; } else openCatal(-1);
    } else if (a.what == ED_ATRAS && ruDay >= 0) liveBack();
    else if (a.what == ED_ATRAS) {
        ruLater = false;
        ruKeep();
        if (ruDirty && ruWork.n && ruLater) return; // no se ha guardado: se queda aqui, con el aviso
        ruDirty = false;
        openRouts();
    } else if (a.i < 0 || a.i >= (ruWork.cali ? v.blocks : ruWork.n)) return;
    else if (a.what == ED_HECHO || (a.what == ED_ABRIR && ruWork.cali && ruWork.ex[blkAt(&ruWork, a.i)].fmt && ruBegun(blkAt(&ruWork, a.i)))) { edSel = a.i; say(true, T(ruWork.cali && ruWork.ex[blkAt(&ruWork, a.i)].fmt ? TX_EE_BLOQUE_YA : TX_EE_YA_HECHO)); }
    else if (a.what == ED_QUITAR && ruBegun(ruWork.cali ? blkAt(&ruWork, a.i) : a.i)) { // solo lo que falta
        Exercise *e = &ruWork.ex[ruWork.cali ? blkAt(&ruWork, a.i) : a.i];
        e->sets = lastDone(ruDay, ruWork.name, exKey(e));
        if (e->nPlan > e->sets) e->nPlan = e->sets;
        ruDirty = true;
        ruLater = false;
        edSel = a.i;
    }
    else if (ruWork.cali && a.what == ED_MOVER) { if (a.i + a.v >= 0 && a.i + a.v < v.blocks) { blkMove(a.i, a.v); edSel = a.i + a.v; ruLater = false; } }
    else if (ruWork.cali && a.what == ED_QUITAR) { blkRemove(a.i); edSel = a.i < v.blocks - 1 ? a.i : v.blocks > 1 ? v.blocks - 2 : 0; ruLater = false; }
    else if (ruWork.cali && a.what == ED_ABRIR && ruWork.ex[blkAt(&ruWork, a.i)].fmt) { edSel = a.i; nuOpen(blkAt(&ruWork, a.i)); addFmt = blkTile(&nu.ex[0]); pNumsEnter(); scr = NUMS; }
    else if (a.what == ED_ABRIR) {
        if (ruWork.cali) { edSel = a.i; itAt = blkAt(&ruWork, a.i); ruItemEnter(item()); pItemEnter(); scr = ITEM; return; } edSel = itAt = a.i; ruItemEnter(item()); pItemEnter(); scr = ITEM; }
    else if (a.what == ED_MOVER && a.i + a.v >= 0 && a.i + a.v < ruWork.n) { ruExMove(a.i, a.v); edSel = a.i + a.v; ruLater = false; }
    else if (a.what == ED_QUITAR) { ruExRemove(a.i); edSel = a.i < ruWork.n ? a.i : ruWork.n ? ruWork.n - 1 : 0; ruLater = false; }
}
static void bItem(void) {
    ItemView v = itemView();
    Act a = pItemBottom(&v);
    if (a.what == IT_NOTA) kb = KB_NOTE;
    else if (a.what == IT_KG_TECLADO) { if (a.i >= 0 && a.i < item()->nPlan) openPad(PT_PLAN, item(), item()->planW[a.i], a.i); }
    else if (a.what == IT_FICHA) openGuide(ITEM);
    else if (a.what == IT_LISTO || a.what == IT_ATRAS) {
        ruLater = false;
        if (itAt >= 0) scr = EDIT;
        else if (a.what == IT_ATRAS) scr = CATAL;
        else {
            edSel = ruWork.cali ? blkCount(&ruWork) : ruWork.n;
            ruWork.ex[ruWork.n++] = itNew;
            ruDirty = true;
            if (liveAdd) { liveBack(); return; }
            pEditEnter(edSel);
            scr = EDIT;
        }
    } else if (a.what) {
        bool was = ruDirty;
        ruItem(item(), a);
        if (itAt < 0) ruDirty = was; // aun no esta en la rutina
        int did = itAt < 0 || ruDay < 0 ? 0 : lastDone(ruDay, ruWork.name, exKey(item()));
        if (a.what == IT_SERIES && item()->sets < did) {
            while (item()->sets < did) ruItem(item(), (Act){IT_SERIES, 0, 1});
            char m[64];
            snprintf(m, sizeof m, T(TX_EE_NO_BAJA), did);
            say(true, m);
        }
    }
}
static void addFromCard(int i) {
    if (catExtra) { extraAdd(dDay, catalog[i].code); pExtraPick(catalog[i].code); scr = DIARY; return; }
    if (catHas[i]) { say(true, T(TX_CA_YA_ESTA)); return; }
    if (addFmt >= 0 && addFmt < FT_SETS) {
        Exercise e = ruFromCard(&catalog[i]);
        if (!nuAdd(&e)) { say(true, T(TX_BK_LLENO)); return; }
        pNumsEnter();
        scr = NUMS;
        return;
    }
    itNew = ruFromCard(&catalog[i]);
    itAt = -1;
    ruItemEnter(&itNew);
    pItemEnter();
    slide = 1;
    scr = ITEM;
}
static void bCatal(void) {
    CatView v = catView();
    Act a = pCatBottom(&v);
    if (a.what == CA_GRUPO) { catGroup = a.v; findCards(); }
    else if (a.what == CA_MUSCULO) { catMuscle = a.v; findCards(); }
    else if (a.what == CA_BUSCAR) kb = KB_FIND;
    else if (a.what == CA_LIMPIAR) { catText[0] = 0; findCards(); }
    else if (a.what == CA_ATRAS && !catExtra && addFmt < 0 && liveAdd) liveLeave();
    else if (a.what == CA_ATRAS) scr = catExtra ? DIARY : addFmt < 0 ? EDIT : addFmt < FT_SETS && nu.n ? NUMS : FORMATO;
    else if (a.i < 0 || a.i >= catN) return;
    else if (a.what == CA_VER) { guideCard = &catalog[catList[a.i]]; guideBack = CATAL; pCardEnter(); scr = GUIDE; }
    else if (a.what == CA_ELEGIR) addFromCard(catList[a.i]);
}
static void bFormat(void) {
    Act a = pFormatBottom();
    if (dayNew) {
        if (a.what == FR_ATRAS) scr = ROUTS;
        else if (a.what == FR_ELEGIR && a.i) { dayNew = false; exampleDay(a.i - 1); openEdit(); }
        else if (a.what == FR_ELEGIR) { newCali = true; kb = KB_RNEW; }
        return;
    }
    if (a.what == FR_ATRAS && liveAdd) liveLeave();
    else if (a.what == FR_ATRAS) scr = EDIT;
    else if (a.what == FR_ELEGIR) { nuNew(a.i == FT_CIRC ? FM_CIRC : a.i == FT_LADDER ? FM_LADDER : FM_EMOM); openCatal(a.i); }
}
static void bNums(void) {
    NumRow r[2 + 2 * MAX_GROUP];
    nuToday = liveAdd;
    Act a = pNumsBottom();
    int n = nuRows(r);
    if (a.what == NU_CAMBIA && a.i < n) nuStep(r[a.i], a.v);
    else if (a.what == NU_TECLADO && a.i < n) { const Exercise *e = &nu.ex[r[a.i].i]; openPad(PT_NUM, e, e->nPlan ? e->planW[0] : 0, r[a.i].i); }
    else if (a.what == NU_QUITAR) { nuDrop(a.i); pNumsEnter(); }
    else if (a.what == NU_OTRO) openCatal(addFmt);
    else if (a.what == NU_ATRAS && nu.at < 0) { nu.n = 0; openCatal(addFmt); }
    else if (a.what == NU_LISTO || a.what == NU_ATRAS) {
        bool fresh = nu.at < 0;
        ruLater = false;
        if (!nuPut()) { say(true, T(TX_BK_LLENO)); return; }
        if (fresh && liveAdd) { liveBack(); return; }
        if (fresh) { edSel = blkCount(&ruWork) - 1; pEditEnter(edSel); }
        scr = EDIT;
    }
}
// ---------- El bloque en marcha ----------
static bool blockTick(void) { // true si hay que redibujar
    if (scr != BLOCK || wk.state == WK_DONE) return false;
    if (holdCut) { wkPause(&wk, holdCut); holdCut = 0; return true; } // tapa o HOME: sale en pausa, sin contar lo de fuera
    if (tT) return false;
    int ev = wkTick(&wk, clockMs());
    if (ev & WE_COUNT) sfxPlay(SFX_COUNT, 1);
    if (ev & WE_GO) sfxPlay(SFX_GO, 1);
    if (ev & WE_END) { sfxPlay(SFX_EXERCISE, 1); calm = 60; blockSay(); }
    return ev != 0;
}
static void blockEnd(bool count) { // acabar antes de tiempo
    wkStop(&wk, clockMs(), count);
    if (!wk.round) { say(false, T(TX_BK_NADA)); scr = MAP; return; }
    calm = 40;
    blockSay();
}
static void bBlock(void) {
    WorkView v = workView();
    Act a = pWorkBottom(&v);
    if (a.what == BK_YA) { wkGo(&wk, clockMs()); sfxPlay(SFX_GO, 1); calm = 45; }
    else if (a.what == BK_ATRAS) scr = MAP;
    else if (a.what == BK_KG) { Exercise *e = &wk.ex[a.i]; int w = nextWeight(e, wk.w[a.i], a.v); if (w != wk.w[a.i]) { wk.w[a.i] = w; wk.wSet = true; } }
    else if (a.what == BK_KG_TECLADO) openPad(PT_BLOCK, &wk.ex[a.i], wk.w[a.i], a.i);
    else if (a.what == BK_FALLO) { wkMiss(&wk); calm = 20; }
    else if (a.what == BK_BAJAR) wkTake(&wk);
    else if (a.what == BK_PAUSA) wkPause(&wk, clockMs());
    else if (a.what == BK_SEGUIR) { if (wk.state == WK_DONE) { wkEdit = wkBack = false; wkPlace(&wk, clockMs()); } else wkResume(&wk, clockMs()); calm = 20; }
    else if (a.what == BK_ACABAR) blockEnd(false);
    else if (a.what == BK_HECHO) blockEnd(true);
    else if (a.what == BK_ELEGIR) wk.sel = a.i;
    else if (a.what == BK_VUELTA) { if (wkLap(&wk)) sfxPlay(SFX_SAVE, 1); else sfxPlay(SFX_EDGE, 1); calm = 45; }
    else if (a.what == BK_VUELTAS) { wkLaps(&wk, wk.laps + a.v); wk.sel = 0; }
    else if (a.what == BK_PASO || a.what == BK_CORTO) {
        bool ok = a.what == BK_PASO;
        wkRung(&wk, clockMs(), ok);
        sfxPlay(wk.state == WK_DONE ? SFX_EXERCISE : ok ? SFX_SAVE : SFX_PICK, ok ? 1 : 0.8f);
        calm = 40;
        if (wk.state == WK_DONE) { calm = 60; blockSay(); }
    } else if (a.what == BK_REPS && wk.fmt == FM_CIRC) {
        int q = wk.laps * wk.n + a.i - 1, to = wk.reps[q] + a.v;
        wk.sel = a.i;
        wk.reps[q] = to < 0 ? 0 : to > wk.goal[q] ? wk.goal[q] : to;
    } else if (a.what == BK_REPS) { int q = wk.reps[wk.sel] + a.v; if (q >= 0 && q <= (wk.ex[0].timed ? MAX_SECS : 99)) wk.reps[wk.sel] = q; }
    else if (a.what == BK_TODAS) { for (int q = 0; q < wk.round; q++) { wk.reps[q] = wk.goal[q]; wk.miss[q] = false; } }
    else if (a.what == BK_BIEN) blockOver();
}
static void bForce(void) {
    ForceView v = forceView();
    Act a = pForceBottom(&v);
    int was = forceSel;
    if (a.what == FO_MES) forceSel += a.v;
    else if (a.what == FO_IR) forceSel = a.i;
    else if (a.what == FO_CAMBIAR && forceN) { forcePent = !forcePent; forceTalk(); }
    else if (a.what == FO_ATRAS) scr = PROG;
    if (forceSel < 0 || forceSel >= forceN) forceSel = was;
    if (forceSel != was) forceTalk();
}
static void bArcade(void) {
    ArcadeView v = arcadeView();
    Act a = pArcadeBottom(&v);
    if (a.what == AR_ATRAS) scr = HOME;
    else if (a.what == AR_PERSONAJE) { pWhoEnter(); scr = WARD; }
    else if (a.what == AR_FIESTA) { gameToday = today; partyOpen(); scr = PARTY; }
    else if (a.what == AR_EXAMEN) { gameToday = today; examOpen(); scr = EXAM; }
    else if (a.what == AR_JUGAR && a.i >= 0 && a.i < nGames) { gameToday = today; gameOpen(a.i, 0, false); scr = GAME; }
}
static void partyScreen(void) { // tras cada cuadro: del juego a la fiesta y al reves
    PartyStep s = partyStep();
    if (scr == PARTY && s == PA_PLAY) scr = GAME;
    else if (scr == PARTY && !s) scr = ARCADE;
    else if (scr == GAME && gameView().party && s != PA_PLAY) scr = s ? PARTY : ARCADE;
}
static void bParty(void) {
    if (partyStep() != PA_PLAY && partyStep()) pPartyBottom();
    partyScreen();
}
static void examScreen(void) { // tras cada cuadro: del juego al examen y al reves
    if (scr != EXAM && (scr != GAME || gameView().party)) return;
    ExamStep s = examView().step;
    if (scr == EXAM && s == ES_PLAY) scr = GAME;
    else if (scr == GAME && gameView().exam && s != ES_PLAY) scr = s ? EXAM : ARCADE;
    else if (scr == EXAM && !s) scr = ARCADE;
}
static void bExam(void) {
    ExamView v = examView();
    examDo(pExamBottom(&v));
    examScreen();
}
static void bWard(void) {
    WhoView v = whoView();
    Act a = pWhoBottom(&v);
    if (a.what == WO_CAMBIAR) whoSet(a.i, a.v);
    else if (a.what == WO_LISTO) scr = ARCADE;
}
static bool played;  // acaba de salir de un juego con el descanso en las ultimas: al llegar a cero, tambien "De vuelta a entrenar"
static bool mashing; // se acaba de salir de un juego en el descanso: quiza siga pulsando, y no puede apuntar una serie sin querer
static void bGame(void) {
    if (gameView().rest) gameRoom(restRoom());
    GameView v = gameView();
    if (v.step == GS_PLAY || v.step == GS_COUNT) v.g->bottom();
    if (v.step != GS_PLAY) gameDo(pGameBottom(&v));
    if (v.party) { partyTick(); partyScreen(); }
    else if (v.exam) { examTick(); examScreen(); }
    else if (gameView().step == GS_NONE) { scr = v.rest ? REST : ARCADE; calm = TN + 20; mashing = v.rest; played = v.rest && restLeft() <= 8; }
}
static void bGuide(void) {
    CardView v = guideView();
    Act a = pCardBottom(&v);
    if (a.what == FI_ELEGIR && v.pick) addFromCard(guideCard - catalog);
    else if (a.what == FI_OTRO) { // en el mapa hay un circulo por bloque: desde aqui se ven los demas ejercicios
        int first = blockFirst(R_(), exi), len = blockLen(R_(), first), at = 0;
        for (int i = 0; i < len; i++) if (cardOf(&R_()->ex[first + i]) == guideCard) at = i;
        for (int i = 1; i <= len; i++) { const Card *c = cardOf(&R_()->ex[first + (at + i) % len]); if (c) { guideCard = c; break; } }
        pCardEnter();
    }
    else if (a.what == FI_ATRAS) { scr = guideBack; if (scr == SETS || scr == TIMED) calm = TN + 30; }
}
static void ruPlan(int i, int w) { // kilos escritos para una serie
    Exercise *e = item();
    if (i >= e->nPlan || e->planW[i] == w) return;
    e->planW[i] = w;
    if (itAt >= 0) ruDirty = true;
}
static void ruKeyboard(int k) {
    SwkbdState s;
    char b[NOTE_LEN] = "";
    bool note = k == KB_NOTE;
    int most = note ? 120 : 30;
    swkbdInit(&s, SWKBD_TYPE_NORMAL, 2, most);
    swkbdSetHintText(&s, note ? T(TX_NOTAS) : k == KB_FIND ? T(TX_CA_BUSCAR_AYUDA) : T(TX_RU_NOMBRE_AYUDA));
    swkbdSetInitialText(&s, note ? item()->note : k == KB_RNAME ? ruWork.name : k == KB_FIND ? catText : "");
    if (note) swkbdSetFeatures(&s, SWKBD_MULTILINE | SWKBD_DEFAULT_QWERTY);
    swkbdSetButton(&s, SWKBD_BUTTON_LEFT, T(TX_CANCELAR), false);
    swkbdSetButton(&s, SWKBD_BUTTON_RIGHT, k == KB_FIND ? T(TX_CA_BUSCAR) : T(TX_GUARDAR), true);
    swkbdSetValidation(&s, k == KB_FIND || note ? SWKBD_ANYTHING : SWKBD_NOTEMPTY_NOTBLANK, SWKBD_FILTER_CALLBACK, 0);
    swkbdSetFilterCallback(&s, checkSigns, NULL);
    if (swkbdInputText(&s, b, sizeof b) != SWKBD_BUTTON_RIGHT) return;
    ruLater = false;
    if (k == KB_FIND) { snprintf(catText, sizeof catText, "%s", b); findCards(); }
    else if (note) {
        char *to = item()->note;
        for (char *p = b; *p; p++) if (*p == '|') *p = '/'; else if (*p == '\r') memmove(p, p + 1, strlen(p));
        size_t n = strlen(b);
        while (n && (b[n - 1] == '\n' || b[n - 1] == ' ')) b[--n] = 0;
        if (!strcmp(to, b)) return;
        snprintf(to, NOTE_LEN, "%s", b);
        if (itAt >= 0) ruDirty = true;
    } else if (k == KB_RNAME) { if (!ruName(b)) say(true, T(TX_RU_NOMBRE_REPETIDO)); }
    else {
        ruNew(b);
        ruWork.cali = newCali;
        if (!*ruWork.name) say(true, T(TX_RU_NOMBRE_REPETIDO)); else openEdit();
    }
}
// Su dia de siempre, por bloques: se pregunta una vez, enseñando como esta y como quedaria.
static int readToday(void);
static int doTune(int yes, int v) { (void)v; clockCopies(); return takeTune(readToday(), yes); }
static bool askTune(void) {
    static int off = -1, seen = -1, seenDay = -1, ver = -1, spoke = -1;
    static bool due;
    static Routine now, then;
    if (off == profiles[active].id || runningSession() || dataLost || noData) return false;
    if (sa < 2 || seen != profiles[active].id || seenDay != today || ver != nSets) { // solo al entrar: comparar rutinas a cada cuadro no hace falta
        const Routine *r = tuneDay(today, &then);
        seen = profiles[active].id; seenDay = today; ver = nSets;
        due = r != NULL;
        if (r) now = *r;
        spoke = -1;
    }
    if (!due) return false;
    if (spoke != seen) { spoke = seen; speak(SAY_QUOTE, "%s", T(TX_MB_DICE)); }
    enum { MOST = 6 };
    char b[96];
    card(8, 4, 302, 164, 12, 4, WHITE, HOT);
    snprintf(b, sizeof b, T(TX_MB_PREGUNTA), now.name);
    textFit(F16, 159, 9, C, HOT, b, 284);
    text(F13, 182, 29, R, SOFT, T(TX_MB_ANTES));
    text(F13, 300, 29, R, SOFT, T(TX_MB_DESPUES));
    int rows = now.n > MOST ? MOST - 1 : now.n;
    float dy = rows > 4 ? 20 : 29;
    for (int i = 0; i < rows; i++) {
        const Exercise *e = &now.ex[i];
        float y = 46 + i * dy;
        rect(18, y - 1, 282, 1, CARD_E);
        if (dy > 25) textWrap(F13, 18, y + (textLines(F13, exName(e), 112) > 1 ? 0 : 6), L, INK, exName(e), 112, 13); else textFit(F13, 18, y + 2, L, INK, exName(e), 112);
        if (e->repMin == e->repMax) textf(F13, 182, y + (dy > 25 ? 6 : 2), R, INK, "%d × %d", e->sets, e->repMin); else textf(F13, 182, y + (dy > 25 ? 6 : 2), R, INK, "%d × %d-%d", e->sets, e->repMin, e->repMax);
        if (then.ex[i].fmt) blkText(&then.ex[i], 1, b, sizeof b);
        bool same = !then.ex[i].fmt;
        textFit(F13, 300, y + (dy < 25 ? 2 : same ? 6 : 0), R, same ? SOFT : HOT, same ? T(TX_IGUAL) : b, 112);
        if (!same && dy > 25) textFit(F13, 300, y + 13, R, SOFT, T(then.ex[i].fmt == FM_LADDER ? TX_BK_FMT_LADDER : TX_BK_FMT_EMOM), 112);
    }
    if (rows < now.n) textf(F13, 159, 46 + rows * dy, C, SOFT, T(TX_MB_MAS), now.n - rows);
    float a = button(14, 173, 138, 34, 16, CARD, CARD_E), c = button(166, 173, 138, 34, 16, LEAF, LEAF_E);
    textFit(F16, 83 + a, 180 + a, C, INK, T(TX_MB_NO), 126);
    textFit(F16, 235 + c, 180 + c, C, WHITE, T(TX_MB_SI), 126);
    u32 k = in.down | footer((Hint[]){{"A", T(TX_MB_SI), KEY_A}, {"B", T(TX_MB_NO), KEY_B}}, 2);
    bool yes = (k & KEY_A) || tap(166, 173, 138, 34), no = (k & KEY_B) || tap(14, 173, 138, 34);
    if (!yes && !no) return true;
    int r = ruDo(doTune, yes, 0);
    due = false;
    if (r > PUT_LATE) { off = profiles[active].id; if (yes) say(true, T(TX_COPIA_SIN_SITIO)); }
    else if (yes && r == PUT_OK) say(false, T(TX_MB_HECHO));
    return true;
}
// A quien ya tenia la app se le ofrece una vez la rutina nueva.
static bool askGift(void) {
    static int off = -1; // perfil al que ya se le ha dicho que no se ha podido guardar
    const char *name = off == profiles[active].id ? NULL : giftName();
    if (!name || runningSession() || dataLost || noData) return askTune();
    char q[160];
    snprintf(q, sizeof q, T(TX_RU_FACTORY_PREGUNTA), name);
    card(20, 34, 280, 140, 12, 4, WHITE, HOT);
    textWrap(F16, 160, 48, C, INK, q, 250, 19);
    float a = button(30, 122, 126, 40, 20, CARD, CARD_E), b = button(164, 122, 126, 40, 20, LEAF, LEAF_E);
    text(F16, 93 + a, 130 + a, C, INK, T(TX_RU_FACTORY_NO));
    text(F20, 227 + b, 128 + b, C, WHITE, T(TX_RU_FACTORY_SI));
    u32 k = in.down | footer((Hint[]){{"A", T(TX_RU_FACTORY_SI), KEY_A}, {"B", T(TX_RU_FACTORY_NO), KEY_B}}, 2);
    bool yes = (k & KEY_A) || tap(164, 122, 126, 40), no = (k & KEY_B) || tap(30, 122, 126, 40);
    if (!yes && !no) return true;
    int r = ruDo(doGift, yes, 0);
    if (r > PUT_LATE) off = profiles[active].id;
    else if (yes && r == PUT_OK) say(false, T(TX_RU_GUARDADA));
    return true;
}

// ---------- Serie por tiempo ----------
// Va por reloj. Se para con lo que sea, porque se llega cansado y sin mirar.
static void holdStop(u64 at) {
    long long ms = at > hold.t0 ? at - hold.t0 : 0;
    int s = ms / 1000;
    hold.secs[hold.side] = s < 1 ? 1 : s > MAX_SECS ? MAX_SECS : s;
    if (E_()->sides && !hold.side) { hold.side = 1; hold.state = HD_SWITCH; hold.t0 = at; hold.goal = false; }
    else { hold.state = HD_DONE; calm = 40; }
}
static bool holdTick(void) { // true si hay que redibujar
    static int last = -1;
    u64 cut = holdCut;
    holdCut = 0;
    if (scr != TIMED || hold.state == HD_READY || hold.state == HD_DONE) { last = -1; return false; }
    if (cut) { // tapa o HOME: el cronometro acabo ahi. Si se estaba colocando, vuelve a empezar ese lado
        if (hold.state == HD_RUN) holdStop(cut);
        if (hold.state != HD_DONE) hold.state = HD_READY;
        return true;
    }
    if (hold.state != HD_RUN) {
        int left = (holdMs() + 999) / 1000;
        if (left && left <= 3 && left != last) sfxPlay(SFX_COUNT, 1);
        last = left;
        if (!left) { sfxPlay(SFX_GO, 1); hold.t0 += 5000; hold.state = HD_RUN; hold.goal = false; last = -1; }
        return true;
    }
    int lo, hi, s = holdMs() / 1000;
    goalReps(E_(), setNo, &lo, &hi);
    if (s >= lo && !hold.goal) { hold.goal = true; sfxPlay(SFX_EXERCISE, 1); }
    if (s >= MAX_SECS) holdStop(osGetTime());
    return true;
}
static void holdTyped(int v) {
    hold.secs[kbAt] = v < 1 ? 1 : v > MAX_SECS ? MAX_SECS : v;
    if (hold.state != HD_DONE) { hold.state = HD_DONE; calm = 0; }
    if (!hold.secs[!kbAt]) hold.secs[!kbAt] = hold.secs[kbAt];
}
static void bTimed(void) {
    HoldView v = holdView();
    Act a = pHoldBottom(&v);
    Exercise *e = E_();
    if (a.what == HO_EMPEZAR && hold.state == HD_READY) { hold.state = HD_PLACE; hold.t0 = osGetTime(); }
    else if (a.what == HO_PARAR) {
        if (hold.state == HD_RUN) { if (holdMs() >= 1000) holdStop(osGetTime()); } // el primer segundo no cuenta: es el toque de empezar
        else if (hold.state != HD_DONE) hold.state = HD_READY;
    } else if (a.what == HO_SECS && hold.state == HD_DONE) { int s = hold.secs[a.i & 1] + a.v; if (s >= 1 && s <= MAX_SECS) hold.secs[a.i & 1] = s; }
    else if (a.what == HO_SECS_TECLADO) { kbAt = a.i & 1; kb = KB_SECS; }
    else if (a.what == HO_KG) changeW(a.v);
    else if (a.what == HO_KG_TECLADO) openPad(PT_SET, load_(), cur.w, 0);
    else if (a.what == HO_REPETIR) { hold.state = HD_READY; hold.side = 0; hold.secs[0] = hold.secs[1] = 0; }
    else if (a.what == HO_APUNTAR && hold.state == HD_DONE && !calm) {
        cur.secs = hold.secs[0];
        cur.other = e->sides ? hold.secs[1] : 0;
        cur.reps = 0;
        recordSet();
    } else if (a.what == HO_BORRAR && curSaved) {
        SetRec *s = findSet(day, R_()->name, exKey(e), setNo);
        if (s) { bool ok = deleteSet(s); if (ok) say(false, T(TX_SERIE_BORRADA)); saved(ok); }
        curSaved = false;
    } else if (a.what == HO_SERIE) {
        if (a.v > 0 && setNo == e->sets && moreSets()) { extraSet(); return; }
        setNo = setNo > e->sets ? (a.v > 0 ? 1 : e->sets) : (setNo - 1 + a.v + e->sets) % e->sets + 1;
        loadSet();
    }
    else if (a.what == HO_FICHA) openGuide(TIMED);
    else if (a.what == HO_ATRAS) scr = MAP;
}
// Primera hoja del resumen: cada ejercicio frente a la vez anterior.
static void bPerfCali(void) { // lo hecho en cada bloque, sin compararlo con las series normales
    enum { ROWS = 4 };
    const Routine *q = R_();
    char b[48];
    int n = blkCount(q), pages = (n + ROWS - 1) / ROWS, page = pTop / ROWS;
    card(8, 6, 302, 146, 10, 3, WHITE, CARD_E);
    for (int i = page * ROWS; i < n && i < (page + 1) * ROWS; i++) {
        int at = blkAt(q, i), len = blockLen(q, at);
        const Exercise *e = &q->ex[at];
        const BlockDone *d = &done_.blk[i];
        float y = 9 + (i - page * ROWS) * 35;
        if (sa < 14 + (i - page * ROWS) * 11 && !page) continue;
        if (i > page * ROWS) rect(18, y, 282, 1, CARD_E);
        tile(blkTile(e), 16, y + 4);
        char v[24];
        bool all = d->of && d->done >= d->of;
        if (e->fmt == FM_CIRC) snprintf(b, sizeof b, TN(TX_RE_N_VUELTAS, d->done), d->done);
        else if (e->fmt == FM_EMOM) snprintf(b, sizeof b, T(TX_RE_D_MINUTOS), d->done * e->every, d->of * e->every);
        else if (e->fmt == FM_LADDER) { if (all) snprintf(b, sizeof b, TN(TX_RE_N_PELDANOS, d->of), d->of); else snprintf(b, sizeof b, T(TX_RE_D_PELDANOS), d->done, d->of); }
        else if (all) snprintf(b, sizeof b, TN(TX_RE_N_SERIES, d->of), d->of); else snprintf(b, sizeof b, T(TX_RE_D_SERIES), d->done, d->of);
        bool less = d->plan && d->reps < d->plan;
        if (!d->any) snprintf(v, sizeof v, "%s", T(TX_SIN_HACER));
        else if (less) snprintf(v, sizeof v, d->secs ? T(TX_RE_DE_S) : T(TX_RE_DE), d->reps, d->plan);
        else snprintf(v, sizeof v, d->secs ? "%d s" : "%d", d->reps);
        float w = textW(d->any ? F20 : F13, v);
        text(d->any ? F20 : F13, 300, y + (d->any ? 5 : 10), R, !d->any ? SOFT : less ? HOT : INK, v);
        textMore(textW(F16, exName(e)) + (len > 1 ? 24 : 0) <= 240 - w ? F16 : F13, 50, y + 1, d->any ? INK : SOFT, exName(e), len - 1, 240 - w);
        text(F13, 50, y + 18, L, d->of && !all ? HOT : SOFT, b);
    }
    int go_ = 0;
    if (pages > 1) {
        if (in.rep & (KEY_DOWN | KEY_RIGHT)) go_ = 1;
        if (in.rep & (KEY_UP | KEY_LEFT)) go_ = -1;
        float o = button(14, 161, 92, 42, 12, SKY, RGB(32, 88, 150));
        textf(F16, 60 + o, 171 + o, C, WHITE, T(TX_MAS), page + 1, pages);
        if (tap(14, 161, 92, 42)) go_ = page + 1 < pages ? 1 : 1 - pages;
        if (page + go_ >= 0 && page + go_ < pages) pTop = (page + go_) * ROWS;
    }
    float x = pages > 1 ? 114 : 60, bw = pages > 1 ? 192 : 200, o = button(x, 161, bw, 42, 14, pulse(SUN, SUN_HI), SUN_E);
    keyText(F20, x + bw / 2 + o, 168 + o, HOT, T(TX_SIGUIENTE_A), "A", false);
    Hint hs[] = {{"B", T(TX_RE_CORREGIR), KEY_B}, {"SELECT", nextName(), KEY_SELECT}};
    u32 k = in.down | footer(hs, nProfiles > 1 ? 2 : 1);
    if (k & KEY_SELECT) nextPerson();
    else if (k & KEY_B) openMap();
    else if (k & KEY_START) { homeSel = 0; scr = HOME; }
    else if ((k & KEY_A) || tap(x, 161, bw, 42)) doneNext();
}
static void bPerf(void) {
    enum { ROWS = 5 };
    Routine *q = R_();
    char b[48], w[16];
    int pages = (q->n + ROWS - 1) / ROWS, page = pTop / ROWS;
    card(8, 6, 302, 142, 10, 3, WHITE, CARD_E);
    if (done_.before < 0) text(F16, 18, 9, L, SOFT, T(TX_PRIMERA_VEZ_QUE_LO_HACES));
    else {
        dateStr(done_.before, w, sizeof w);
        textf(F16, 18, 9, L, SOFT, T(TX_ULTIMA_VEZ_V2), w);
        if (done_.volBefore > 0 && done_.all) {
            int pct = (int)lroundf((done_.vol / done_.volBefore - 1) * 100);
            textf(F13, 300, 11, R, pct > 0 ? LEAF_E : SOFT, T(TX_VOLUMEN_V2), pct);
        }
    }
    for (int i = page * ROWS; i < q->n && i < (page + 1) * ROWS; i++) {
        Perf *p = &done_.ex[i];
        float y = 32 + (i - page * ROWS) * 22;
        if (sa < 14 + (i - page * ROWS) * 11 && !page) continue; // entran una a una
        if (i > page * ROWS) rect(18, y - 1, 282, 1, CARD_E);
        const char *name = exName(&q->ex[i]);
        int f = textW(F16, name) <= 136 ? F16 : F13;
        textFit(f, 18, y + (f == F16 ? 0 : 2), L, p->best ? INK : SOFT, name, 136);
        if (!p->best) { text(F13, 300, y + 2, R, SOFT, T(TX_SIN_HACER)); continue; }
        text(F13, 226, y + 2, R, INK, fmtMark(p->best, b, sizeof b));
        u32 c = p->state == P_BETTER ? LEAF_E : p->state == P_WORSE ? HOT : SOFT;
        if (p->state == P_NEW) strcpy(b, T(TX_NUEVO_V3));
        else if (p->state == P_SAME) strcpy(b, T(TX_IGUAL));
        else if (p->dw && (p->dreps == 0 || (p->dw > 0) == (p->state == P_BETTER))) snprintf(b, sizeof b, "%s%s kg", p->dw > 0 ? "+" : "-", fmtW(abs(p->dw), w));
        else snprintf(b, sizeof b, "%+d %s", p->dreps, p->best->secs ? "s" : abs(p->dreps) == 1 ? "rep" : "reps");
        text(F16, 280, y, R, c, b);
        if (p->record) C2D_DrawImageAt(C2D_SpriteSheetGetImage(sheet, STAR), 283, y + 0.5f, 0, NULL, 0.7f, 0.7f);
        else if (p->state == P_BETTER) tri(286, y + 14, 298, y + 14, 292, y + 5, c);
        else if (p->state == P_WORSE) tri(286, y + 6, 298, y + 6, 292, y + 15, c);
    }
    int go_ = 0;
    if (pages > 1) {
        if (in.rep & (KEY_DOWN | KEY_RIGHT)) go_ = 1;
        if (in.rep & (KEY_UP | KEY_LEFT)) go_ = -1;
        float o = button(14, 155, 92, 46, 12, SKY, RGB(32, 88, 150));
        textf(F16, 60 + o, 167 + o, C, WHITE, T(TX_MAS), page + 1, pages);
        if (tap(14, 155, 92, 46)) go_ = page + 1 < pages ? 1 : 1 - pages;
        if (page + go_ >= 0 && page + go_ < pages) pTop = (page + go_) * ROWS;
    }
    float x = pages > 1 ? 114 : 60, bw = pages > 1 ? 192 : 200, o = button(x, 155, bw, 46, 14, pulse(SUN, SUN_HI), SUN_E);
    keyText(F20, x + bw / 2 + o, 164 + o, HOT, T(TX_SIGUIENTE_A), "A", false);
    Hint hs[] = {{"B", T(TX_MAPA), KEY_B}, {"SELECT", nextName(), KEY_SELECT}};
    u32 k = in.down | footer(hs, nProfiles > 1 ? 2 : 1);
    if (k & KEY_SELECT) nextPerson();
    else if (k & KEY_B) openMap();
    else if (k & KEY_START) { homeSel = 0; scr = HOME; }
    else if ((k & KEY_A) || tap(x, 155, bw, 46)) doneNext();
}
static void bDone(void) {
    if (done_.page == DP_WON) { bWon(); return; }
    if (!done_.page) { if (done_.cali) bPerfCali(); else bPerf(); return; }
    card(10, 14, 298, 108, 12, 4, WHITE, CARD_E);
    text(F16, 160, 20, C, SOFT, T(TX_ESTA_SEMANA));
    float gap = 280.0f / nRoutines;
    int n = 0;
    for (int i = 0; i < nRoutines; i++) { // sellos de la semana: el de hoy cae el ultimo
        bool did = false, now = !strcmp(routines[i].name, done_.name);
        for (int k = weekStart(day); k < weekStart(day) + 7; k++) did |= trained(k, routines[i].name);
        n += did;
        float cx = 20 + gap * (i + 0.5f), t = now ? clamp01((sa - done_.at - LAST) / (float)HIT) : 1, full = fminf(19, gap / 2 - 1), r = full * (now ? 1 + 0.9f * (1 - drop(t)) : 1);
        if (now && t < 1) moving = true;
        disc(cx, 66, full, CARD_E);
        disc(cx, 66, full - 2, CARD);
        if (!did || t <= 0) textf(F16, cx, 55, C, SOFT, "%d", i + 1);
        else { disc(cx, 66, r, plateE(i)); disc(cx, 66, r - 2, plateC(i)); sprite(I_OK, cx - 8, 58); }
    }
    textf(F16, 160, 93, C, INK, n >= nRoutines ? T(TX_SEMANA_COMPLETA) : T(TX_DE_ENTRENOS), n, nRoutines);
    int days = 0;
    const Extra *e[1];
    for (int k = weekStart(day); k < weekStart(day) + 7; k++) days += extrasOn(k, e, 1) > 0;
    if (days) textf(F13, 160, 123, C, LEAF_E, TN(TX_EX_SEMANA, days), days);
    float a = button(20, 142, 134, 50, 14, plateC(2), plateE(2)), b = button(166, 142, 134, 50, 14, pulse(SUN, SUN_HI), SUN_E);
    keyText(F20, 87 + a, 153 + a, WHITE, T(TX_DIARIO_X), "X", true);
    keyText(F20, 233 + b, 153 + b, HOT, T(TX_LISTO_A), "A", false);
    Hint hs[] = {{"B", T(TX_RESUMEN), KEY_B}, {"SELECT", nextName(), KEY_SELECT}};
    u32 k = in.down | footer(hs, nProfiles > 1 ? 2 : 1);
    if (k & KEY_SELECT) nextPerson();
    else if ((k & KEY_X) || tap(20, 142, 134, 50)) { go(DIARY); dDay = day; dTab = 1; }
    else if (k & KEY_B) { done_.page = !firstOwed && nSets && sets[nSets - 1].day == day ? DP_WON : DP_PERF; slide = -1; }
    else if ((k & (KEY_A | KEY_START)) || tap(166, 142, 134, 50)) { homeSel = 0; scr = HOME; }
}
static int toastSnap = -1;      // aviso que ya esta en la foto de la pantalla vieja: mientras se desliza no se dibuja otra vez
static void drawToast(void) {
    if (toastFrames <= 0 || (tT && toastN == toastSnap)) return;
    static int n, age, rows = 1;
    if (toastN != n || toastAge < age) rows = textW(F16, toast) > 372 ? textLines(F16, toast, 352) : 1;
    n = toastN;
    age = toastAge;
    float w = rows > 1 ? 380 : textW(F16, toast) + 32, h = 23 + 17 * (rows - 1), cx = 200 + (toastBad && toastAge < 26 ? 5 * sinf(toastAge * 0.9f) * (1 - toastAge / 26.0f) : 0);
    float y = 237 - h + (h + 7) * (1 - back(toastAge / 16.0f)) + (toastFrames < 11 ? (11 - toastFrames) * 3 : 0);
    rrect(cx - w / 2 + 2, y + 2, w, h, 11, SHADOW);
    outline(cx - w / 2, y, w, h, 11, 2, WHITE, toastBad ? HOT : LEAF);
    if (rows > 1) textWrap(F16, cx, y + 1, C, WHITE, toast, 352, 17); else text(F16, cx, y + 1, C, WHITE, toast);
}
// ---------- Cambio de pantalla ----------
// La pantalla vieja se guarda como foto y sale empujada por la nueva; la cabecera y el pie suben y bajan.
static int tDir;
static bool tTop;          // la de arriba tambien cambia
static C3D_Tex snapTex[2]; // foto de arriba y de abajo
static bool snapOk;
static void takeSnap(int k, C3D_RenderTarget *t, int w) {
    C3D_SyncTextureCopy((u32 *)t->frameBuf.colorBuf, GX_BUFFER_DIM((240 * 8 * 4) >> 4, 0), (u32 *)snapTex[k].data,
                        GX_BUFFER_DIM((240 * 8 * 4) >> 4, (16 * 8 * 4) >> 4), 240 * w * 4, BIT(3));
}
static void snap(int k, float y0, float y1, float x, float y) { // la imagen de la pantalla esta girada en memoria
    int w = k ? 320 : 400;
    Tex3DS_SubTexture sub = {w, y1 - y0, 1, (240 - y1) / 256, 1 - w / 512.0f, (240 - y0) / 256};
    C2D_DrawImageAt((C2D_Image){&snapTex[k], &sub}, x, y, 0, NULL, 1, -1);
}
static C3D_RenderTarget *snapBot; // la foto de abajo, para dibujar en ella
static bool homeShot;             // la foto ya esta hecha: el menu sin el boton que se ha abierto
static void homeSnap(void) {
    homeShot = false;
    if (homeGone < 0 || !snapBot) { homeGone = -1; return; }
    C2D_TargetClear(snapBot, CARD); // antes vacia lo que falte por dibujar
    C3D_FrameDrawOn(snapBot);
    C3D_SetViewport(0, 0, 240, 320);
    C2D_SceneSize(240, 320, true);
    C2D_ViewReset();
    ground(sheetBot, 0, 240);
    bool t = in.tap;
    in.tap = false; // solo dibuja
    for (int i = 0; i < 6; i++) if (i != homeGone) homeButton(i, -1, 0);
    homeFooter();
    in.tap = t;
    homeShot = true;
}
static int rank(Screen s) { static const u8 r[] = {[PROF] = 0, [WARD] = 3, [PARTY] = 3, [HOME] = 1, [PICK] = 2, [BRIEF] = 3, [COUNT] = 4, [MAP] = 5, [TRY] = 6, [SETS] = 6, [PINS] = 7, [DIARY] = 5, [WEEK] = 2, [PROG] = 2, [SYNC] = 2, [CONF] = 2, [DONE] = 8, [REST] = 7, [MACH] = 7, [RESTORE] = 3, [ERASE] = 3, [BARS] = 7, [ROUTS] = 2, [EDIT] = 3, [CATAL] = 4, [ITEM] = 5, [GUIDE] = 8, [TIMED] = 6, [BLOCK] = 6, [FORMATO] = 4, [NUMS] = 5, [VUELTA] = 6, [FORCE] = 3, [ARCADE] = 2, [GAME] = 7, [EXAM] = 3, [SKIN] = 3, [PAD] = 9, [AWARDS] = 9, [NEWS] = 2}; return r[s]; }
static void pushView(int w) {
    float e = ease(tT / (float)TN), t = tT / (float)TN;
    vx = tT ? roundf(tDir * w * (1 - e)) : 0;
    if (tT && vx == 0) vx = tDir * 0.01f;
    hy = tT ? roundf(-26 * (1 - clamp01(t * 2 - 1))) : 0;
    fy = tT ? roundf(27 * (1 - clamp01(t * 2 - 1))) : 0;
    bodyView();
}
static void pushOld(int k, int w) { // encima: lo que queda de la vieja
    if (!tT) return;
    C2D_ViewReset();
    float out = clamp01(tT / (float)TN * 2), x = roundf(vx - tDir * w);
    if (k) { snap(k, 0, 213, x, 0); snap(k, 213, 240, 0, 213 + roundf(27 * out)); }
    else { snap(k, 26, 240, x, 26); snap(k, 0, 26, 0, -roundf(26 * out)); }
    vx = hy = fy = 0;
}

// ---------- Respuesta a cada accion ----------
// En vez de repartir sonidos por todas las pantallas, se mira que ha cambiado al leer los botones.
typedef struct {
    Screen scr;
    int sel[12], page[7], w, reps, rir, who, people, kb, wipe, stamp, cheer, toastN, drag, rest;
    bool ask, saved;
    Pins pins;
    Settings cfg;
    Machine mach;
    bool machOn;
    Diary diary;
} Ui;
static void look(Ui *u) {
    memset(u, 0, sizeof *u);
    *u = (Ui){.scr = scr, .sel = {homeSel, rt, exi, row, pinSel, discSel, dRow, wSel, pSel, prSel, mSel}, .page = {dTab + 10 * xEdit, dDay, wStart, setNo, day, repPage, done_.page},
              .w = cur.w, .reps = cur.reps, .rir = cur.rir, .who = active, .people = nProfiles, .kb = kb, .wipe = wipe, .stamp = stamp, .cheer = cheer,
              .toastN = toastN, .drag = dragDisc, .rest = !restOver && restLeft(), .ask = prAsk, .saved = curSaved, .pins = cur.pins, .cfg = cfg, .mach = mach, .machOn = machOn};
    if (scr == DIARY) u->diary = diaryGet(dDay);
}
static int ringT, ringX, ringY; // chispas donde se ha tocado
static void feedback(const Ui *a) {
    static Ui b;
    sfxVolume(cfg.sfx / 100.0f);
    look(&b);
    Sfx s = SFX_NONE;
    float p = 1;
    bool sameSet = a->scr == b.scr && a->who == b.who && a->page[3] == b.page[3] && a->sel[2] == b.sel[2] && a->sel[1] == b.sel[1];
    int pins = 0, which = 0, bar = 0;
    for (int k = 0; k < 3; k++) for (int i = 0; i < NDISC; i++) {
        int d = b.pins.n[k][i] - a->pins.n[k][i];
        if (d) { pins += d; which = i; bar = k; }
    }
    if (a->toastN != b.toastN && toastBad) s = SFX_ERROR;
    else if (b.stamp == STAMP && a->stamp != STAMP) s = SFX_NONE; // el clic ya ha sonado y el sello suena al caer
    else if (b.cheer == CHEER && a->cheer != CHEER) s = b.scr == DONE ? SFX_NONE /* suena su musica */ : stampRec ? SFX_NONE /* la medalla trae el suyo */ : SFX_EXERCISE;
    else if (a->people > b.people || (sameSet && a->saved && !b.saved)) s = SFX_ERASE;
    else if (a->who != b.who && a->scr != PROF) s = SFX_TURN;
    else if (sameSet && b.scr == PINS && pins) { s = pins < 0 ? SFX_UNDISC : a->drag >= 0 ? SFX_NONE : SFX_PICK; p = (0.72f + 0.107f * which) * (bars() == 2 && bar ? 1.12f : 1); } // el golpe suena al llegar al tope; el grande, mas grave
    else if (a->scr == VUELTA) s = SFX_NONE;
    else if (a->scr == REST && b.scr != REST && !a->rest) s = SFX_NONE; // ya ha sonado el final del descanso
    else if (a->scr != b.scr) s = a->scr == COUNT && b.scr != BRIEF ? SFX_NONE : rank(b.scr) >= rank(a->scr) || ((a->scr == PINS || a->scr == REST || a->scr == MACH) && b.scr == SETS) || (a->scr == REST && (b.scr == TIMED || b.scr == BLOCK)) ? SFX_OK : SFX_BACK;
    else if (a->wipe != b.wipe || (b.kb && !a->kb) || a->people < b.people || (b.ask && !a->ask)) s = SFX_OK;
    else if (a->ask && !b.ask) s = SFX_BACK;
    else if (memcmp(a->page, b.page, sizeof b.page) && a->reps == b.reps) s = SFX_PAGE;
    else if (a->w != b.w && nRoutines && E_()->eq == EQ_MACHINE && machineOf(E_()->name) && machineOf(E_()->name)->kind != LOAD_DISCS) { s = SFX_PIN; p = 0.8f + 0.5f * fminf(1, b.w / 10000.0f); }
    else if (a->w != b.w) { s = SFX_WEIGHT; p = 0.75f * powf(2, 1.7f * (1 - expf(-b.w / 6000.0f))) * (b.w > a->w ? 1.05f : 0.93f); }
    else if (a->reps != b.reps) { s = SFX_PICK; p = 0.84f + 0.02f * fminf(b.reps, 40); popKey = 10; }
    else if (a->rir != b.rir) { s = SFX_PICK; p = 0.8f + 0.09f * b.rir; popKey = 10; }
    else if (memcmp(&a->cfg, &b.cfg, sizeof cfg) || memcmp(&a->mach, &b.mach, sizeof mach) || a->machOn != b.machOn || memcmp(&a->diary, &b.diary, sizeof b.diary)) s = SFX_PICK;
    else if (memcmp(a->sel, b.sel, sizeof b.sel)) s = tapHit ? SFX_PICK : SFX_MOVE;
    else if (a->drag != b.drag) s = b.drag >= 0 ? SFX_PICK : SFX_BACK;
    else if (a->toastN != b.toastN || ((in.down & KEY_Y) && (scr == HOME || scr == MAP || scr == REST))) s = SFX_PICK;
    else if (repHit || ((in.down & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) && scr != SPLASH && scr != COUNT && scr != GAME && scr != PARTY)) s = SFX_EDGE;
    else if (tapHit) { s = SFX_PICK; p = 0.9f; }
    static int edgeT;
    if (s == SFX_EDGE && !in.tap && !in.down && tick - edgeT < 12) s = SFX_NONE; // en el tope no repiquetea
    if (s == SFX_EDGE) edgeT = tick;
    if (s == SFX_RECORD) duck = DUCK;
    if (cueT == tick) { s = cueS; p = cueP; } // la pantalla ya ha dicho cual es
    if (s) sfxPlay(s, p);
    if (tapHit && a->scr == b.scr && !slide) { ringT = 16; ringX = in.x; ringY = in.y; }
    tapHit = repHit = false;
}
static void drawRing(void) {
    if (!ringT || tT) { ringT = 0; return; }
    float t = 1 - --ringT / 16.0f;
    for (int i = 0; i < 8; i++) {
        float a = i * 0.7854f + 0.39f, q = 9 + 15 * ease(t);
        disc(ringX + q * cosf(a), ringY + q * sinf(a), 3.4f * (1 - t) + 0.6f, i & 1 ? HOT : SUN_E);
    }
    moving = true;
}
// Lo que suena sin tocar nada: las letras del titulo y la cuenta atras.
static void timedSounds(void) {
    static int letter, beat = -1;
    if (scr == SPLASH && !wipe) {
        static const float scale[NL + 1] = {0.749f, 0.841f, 1, 1.122f, 1.26f, 1.498f, 1.682f, 2, 1};
        int n = landed();
        if (n > letter) sfxPlay(SFX_LAND, scale[n - 1]);
        letter = n;
        if (sf == ALL) sfxPlay(SFX_SAVE, 1);
        if (sf == HANG + LAND * 9 / 20) sfxPlay(SFX_LAND, 1.5f);
    }
    if (stamp == STAMP - HIT) sfxPlay(SFX_SAVE, 1); // el golpe del sello
    if (scr == DONE && done_.page == DP_WEEK && !tT && sa - done_.at == LAST + HIT) sfxPlay(SFX_SAVE, 1);
    if (scr != PINS || tT) pinStill = true;
    if (kickT) { kickT--; moving = true; }
    int n = scr != COUNT || tT || cf < 1 ? -1 : cf >= GO ? 3 : cf / TICK;
    if (n > beat) sfxPlay(n == 3 ? SFX_GO : SFX_COUNT, 1);
    beat = n;
}

// El descanso va por reloj: sigue aunque se cambie de pantalla.
static bool restTick(void) { // true si hay que redibujar
    static int last;
    if (!rest.end || tT) return false;
    int left = restLeft();
    if (left == last) return false;
    bool playing = scr == GAME && !gameView().party && !gameView().exam && rest.rt < nRoutines && rest.exi < planOf(rest.day, rest.rt)->n; // tambien uno suelto, abierto desde el Arcade
    played = played && left <= 8 && scr == REST;
    playing = playing || played;
    if ((scr == REST || playing) && left && left <= 3 && last == left + 1) sfxPlay(SFX_COUNT, 1);
    last = left;
    if (left) return scr == REST;
    sfxPlay(playing ? SFX_WHISTLE : SFX_GO, 1);
    played = false;
    if (playing) { if (scr == GAME) gameStop(); backOpen(); return true; } // se corta: lo primero es la serie
    if (scr == REST) { restOver = true; return true; }
    char b[96];
    if (rest.rt == rt && rest.exi == exi) snprintf(b, sizeof b, T(TX_SE_ACABO_EL_DESCANSO_TOCA_LA), rest.set);
    else snprintf(b, sizeof b, T(TX_SE_ACABO_EL_DESCANSO), exName(&planOf(rest.day, rest.rt)->ex[rest.exi]));
    say(false, b);
    rest.end = 0;
    return true;
}

// Nombre de usuario de la consola, para el primer perfil.
static const char *consoleName(void) {
    static char out[48];
    u16 name[14] = {0};
    if (R_SUCCEEDED(cfguInit())) {
        if (R_SUCCEEDED(CFGU_GetConfigInfoBlk2(0x1C, 0x000A0000, (u8 *)name))) {
            ssize_t n = utf16_to_utf8((u8 *)out, name, sizeof out - 1);
            out[n > 0 ? n : 0] = 0;
        }
        cfguExit();
    }
    return out;
}
static void onApt(APT_HookType t, void *p) {
    (void)p;
    bool away = t == APTHOOK_ONSUSPEND || t == APTHOOK_ONSLEEP, back = t == APTHOOK_ONWAKEUP || t == APTHOOK_ONRESTORE;
    if (away && !holdCut) holdCut = osGetTime();
    if (away) { gamePause(); partyPause(); }
    if (away || back) musicHold(away); // fuera de la app nadie lee la SD
    if (back) { woke = true; isoCapaForget(); }
    if (t == APTHOOK_ONSLEEP) saveRest(); // llega antes de dormirse; si se acaba la bateria, ya no hay otra ocasion
}
static bool nextFrame(void) {
    if (aptShouldJumpToHome()) saveRest(); // desde HOME se puede cerrar la app sin volver a ella
    return aptMainLoop();
}
static int readToday(void) { return (int)(time(NULL) / 86400); } // el reloj de la consola ya va en hora local

// Hasta la 0.3 la app se llamaba Gym Log: trae sus datos a la carpeta nueva sin pisar nada.
static void moveOldData(void) {
    char a[400], b[400];
    struct stat st;
    DIR *d = opendir("sdmc:/3ds/gymlog");
    if (!d) return;
    snprintf(b, sizeof b, "%s/perfiles.txt", baseDir);
    bool used = !stat(b, &st);
    snprintf(b, sizeof b, "%s/series.csv", baseDir);
    if (!used && stat(b, &st)) {
        static char name[64][64];
        int n = 0;
        for (struct dirent *e; n < 64 && (e = readdir(d));)
            if (e->d_name[0] != '.' && !strstr(e->d_name, ".3dsx") && strlen(e->d_name) < 64) strcpy(name[n++], e->d_name);
        mkdir(baseDir, 0777);
        for (int i = 0; i < n; i++) {
            snprintf(a, sizeof a, "sdmc:/3ds/gymlog/%s", name[i]);
            snprintf(b, sizeof b, "%s/%s", baseDir, name[i]);
            if (stat(b, &st)) rename(a, b);
        }
    }
    closedir(d);
}

// Que tema toca en cada pantalla. Con un entreno en marcha suena el suyo en toda la app.
static void chooseSong(void) {
    static Song s = M_TITLE;
    if (scr == COUNT) s = cf >= 180 ? M_TRAIN : M_NONE; // silencio para la cuenta atras
    else if (scr == DONE) s = M_END;
    else if (scr == NEWS || (scr == AWARDS && !runningSession())) s = M_AWARDS;
    else if (scr == SPLASH || (scr == PROF && s == M_TITLE)) s = M_TITLE; // sigue mientras eliges quien entrena
    else if (scr == GAME) {
        GameView v = gameView();
        Song own = v.g->kind == G_ACTION ? M_ACTION : v.g->kind == G_RHYTHM ? M_PUSHUP : M_HEAD;
        s = v.step == GS_PLAY ? own : v.step == GS_COUNT || v.step == GS_PAUSE ? M_NONE : M_ARCADE;
        if (v.step == GS_COUNT || v.step == GS_RESULT || v.step == GS_PAUSE) musicSoon(own); // al acabar y en la pausa se guarda, por si «Otra vez»
    } else if (scr == ARCADE || scr == EXAM || scr == WARD || scr == PARTY) s = scr == PARTY && partyStep() == PA_TUG ? M_ACTION : M_ARCADE;
    else if (runningSession()) s = M_TRAIN;
    else s = scr == ROUTS || scr == EDIT || scr == ITEM || scr == CATAL || scr == GUIDE || scr == FORMATO || scr == NUMS ? M_PLAN : scr == DIARY || scr == WEEK || scr == PROG || scr == FORCE ? M_DIARY : M_MENU;
    if (duck) duck--;
    static float hush = 1; // en Pausa a ciegas la musica calla mientras se aguanta: contar compases seria una pista
    hush += ((gameQuiet() ? 0 : 1) - hush) * 0.25f;
    musicVolume(cfg.music * hush * (1 - 0.45f * fminf(1, fminf(DUCK - duck, duck) / (duck > DUCK / 2 ? 6.0f : 40.0f)))); // baja en 6 cuadros y vuelve en 40
    musicPlay(s);
    musicTick();
}

// Mientras se carga ya se ve la clase vacia del titulo, y entre paso y paso se atiende HOME.
static C3D_RenderTarget *ts, *bs;
static int themeOnCard(void) { // antes de abrir los datos, para que la pantalla de carga ya lleve el suyo
    char b[140], line[64], key[sizeof cfg.theme] = "";
    int id = 1;
    snprintf(b, sizeof b, "%s/perfiles.txt", baseDir);
    FILE *f = fopen(b, "rb");
    if (f) { if (!fgets(line, sizeof line, f) || sscanf(line, "activo;%d", &id) != 1) id = 1; fclose(f); }
    if (id > 1) snprintf(b, sizeof b, "%s/perfil%d/ajustes.txt", baseDir, id); else snprintf(b, sizeof b, "%s/ajustes.txt", baseDir);
    if ((f = fopen(b, "rb"))) { while (fgets(line, sizeof line, f)) sscanf(line, "tema=%11[a-z]", key); fclose(f); }
    return themeIndex(key);
}
static bool loading(float part) { // false: hay que salir
    if (!aptMainLoop()) return false;
    gspWaitForVBlank();
    C3D_FrameBegin(0);
    C2D_TargetClear(bs, CARD);
    C2D_SceneBegin(bs);
    C2D_ViewReset();
    ground(sheetBot, 0, 240);
    bSplash();
    rrect(100, 173, 120, 10, 5, CARD_E);
    rrect(102, 175, 6 + 110 * part, 6, 3, HOT);
    C2D_TargetClear(ts, CARD);
    C2D_SceneBegin(ts);
    C2D_ViewReset();
    ground(sheetTop, 0, 240);
    splashTop();
    C3D_FrameEnd(0);
    return true;
}

// Abre los perfiles y deja la app lista. Si es la primera vez en esta consola, con los datos ya en su sitio.
// La version personal trae un historial dentro (romfs:/historial.txt; la limpia no lo lleva). Entra una vez, con copia antes.
static void giveHistory(void) {
    FILE *f = fopen("romfs:/historial.txt", "rb");
    char head[64] = "", err[160] = "", b[160];
    if (!f) return;
    size_t k = fread(head, 1, sizeof head - 1, f);
    head[k] = 0;
    int who = historyOwner(head), was = active, n = -1;
    if (dataLost || !historyDue(who)) { fclose(f); return; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);
    char *t = size > 0 ? malloc(size + 1) : NULL;
    if (t && fread(t, 1, size, f) == (size_t)size && openProfile(who, err, sizeof err)) {
        t[size] = 0;
        if (!nSets || (flushData() && copyDated("antes-del-historial") == CP_OK)) n = addHistory(t);
        if (!openProfile(was, err, sizeof err)) n = -1;
    }
    fclose(f);
    free(t);
    if (n < 0) snprintf(b, sizeof b, "%s", T(TX_HISTORIAL_FALLO)); else snprintf(b, sizeof b, TN(TX_HISTORIAL, n), n);
    if (n) sayLater(b);
}
static bool openData(char *err, size_t n) {
    static bool looked;
    if (!looked) { looked = true; factoryPlan = romText("romfs:/rutinas.txt"); factoryGear = romText("romfs:/maquinas.txt"); setOldNames(romText("romfs:/nombres.txt")); }
    clockCopies();
    if (!loadProfiles(consoleName(), err, n)) return false;
    char note[2][160];
    memcpy(note, loadNote, sizeof note); // abrir otro perfil los borraria
    giveHistory();
    memcpy(loadNote, note, sizeof note);
    otherGames();
    closeForgotten(time(NULL));
    buildNames();
    today = day = readToday();
    pSel = pTop = 0;
    if (!dataLost) levelReady();
    if (!dataLost && (!copyMonthly() || copyStale())) copyWant = true; // con columnas perdidas, la copia buena no se pisa
    if (dataLost) { listCopies(RC_PERDIDAS, false); scr = RESTORE; }
    for (int i = 0; i < 2 && !err[0]; i++) if (loadNote[i][0]) { sayLater(loadNote[i]); }
    return true;
}
static Lang consoleLang(void) { // en español si la consola lo esta; si no, en ingles
    u8 l = CFG_LANGUAGE_ES;
    if (R_FAILED(cfguInit())) return ES;
    if (R_FAILED(CFGU_GetSystemLanguage(&l))) l = CFG_LANGUAGE_ES;
    cfguExit();
    return l == CFG_LANGUAGE_ES ? ES : EN;
}
int main(void) {
    lang = systemLang = consoleLang();
    const char *NOMEM = T(TX_NO_HAY_MEMORIA_SUFICIENTE),
                      *NOFILE = T(TX_NO_SE_HAN_PODIDO_CARGAR_LAS);
    const char *why = NULL; // por que no se puede abrir
    char err[160] = "";
    bool ok = false, going = false;
    gfxInitDefault();
    bool rom = R_SUCCEEDED(romfsInit()), c3 = C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 2), c2 = c3 && C2D_Init(C2D_QUADS);
    ptmuInit();
    static aptHookCookie cookie;
    aptHook(&cookie, onApt, NULL);
    spyStart();
    if (c2) {
        C2D_Prepare();
        ts = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
        bs = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
        tbuf = C2D_TextBufNew(8192);
    }
    if (!c2 || !ts || !bs || !tbuf || !shapeInit()) why = NOMEM;
    else {
        if (!rom || !themeStart(themeOnCard())) why = NOFILE;
    }
    if (!why && (going = loading(0))) {
        snapOk = C3D_TexInitVRAM(&snapTex[0], 256, 512, GPU_RGBA8) && C3D_TexInitVRAM(&snapTex[1], 256, 512, GPU_RGBA8);
        isoCapaInit(ts); // sin imagen, sigue igual
        if (snapOk && (snapBot = C3D_RenderTargetCreateFromTex(&snapTex[1], GPU_TEXFACE_2D, 0, -1))) snapBot->frameBuf.height = 320; // como la pantalla: asi las filas caen donde las pone takeSnap
        if (!themeSprites() || !lgInit()) why = NOFILE;
    }
    static const char *files[NF] = {"romfs:/f13.bcfnt", "romfs:/f16.bcfnt", "romfs:/f20.bcfnt", "romfs:/f28.bcfnt", "romfs:/f46.bcfnt", "romfs:/f78.bcfnt"};
    static const float lineH[NF] = {16, 20, 26, 34, 56, 96}, capH[NF] = {10, 12, 15, 21, 34, 58};
    for (int i = 0; i < NF && !why && going && (going = loading((i + 1) / 9.0f)); i++) {
        font[i] = C2D_FontLoad(files[i]);
        if (!font[i]) { why = NOFILE; break; }
        fbase[i] = (lineH[i] + capH[i]) / 2;
        fscale[i] = C2D_FontGetInfo(font[i])->tglp->cellHeight / 30.0f; // un pixel de fuente = un pixel de pantalla
    }
    if (!why && going && (going = loading(6 / 9.0f))) {
        moveOldData();
        clockCopies();
        copyResume();
        noData = copyOffer(&copies[0]);
        if (noData) { ok = true; today = day = readToday(); listCopies(RC_ELEGIR, true); scr = RESTORE; }
        else ok = openData(err, sizeof err);
        if (!ok) scr = HOME;
        bool canWrite = true;
        if (ok && !err[0] && R_SUCCEEDED(FSUSER_IsSdmcWritable(&canWrite)) && !canWrite) snprintf(err, sizeof err, T(TX_LA_TARJETA_SD_ESTA_PROTEGIDA));
        if (err[0]) { say(true, err); toastFrames = 540; } // que de tiempo a leerlo
        hidSetRepeatParameters(26, 6);
        going = !ok || loading(7 / 9.0f);
    }
    if (!why && going) {
        sound = musicInit();
        sfxInit(); // sin sonido en la consola, sigue igual
        sfxVolume(cfg.sfx / 100.0f);
        for (u64 t = 0; sfxStep();) // los efectos se calculan sin parar la imagen
            if (osGetTime() - t > 60) {
                if (ok && !(going = loading(8 / 9.0f))) break;
                t = osGetTime();
            }
    }
    bool fontsOk = !why;
    int draw = 3, idle = 0;
    u32 heldKeys = 0;            // lo que se pulsa durante un cambio de pantalla no se pierde
    bool heldTap = false;
    Screen shown = scr;
    while (nextFrame() && !quit && fontsOk) {
        gspWaitForVBlank();
        tick++;
        hidScanInput();
        touchPosition t;
        hidTouchRead(&t);
        in.down = hidKeysDown();
        in.held = hidKeysHeld();
        in.rep = hidKeysDownRepeat();
        in.tap = in.down & KEY_TOUCH;
        in.release = hidKeysUp() & KEY_TOUCH;
        in.touching = in.held & KEY_TOUCH;
        if (in.touching) { in.x = t.px; in.y = t.py; in.frames++; } else in.frames = 0;
        spyTake();
        if (hush) {
            static int since;
            if (scr == VUELTA || in.held || in.down) since = tick;
            if (tick - since > 24) hush = false;
            u32 held = in.held;
            in = (Input){.held = held};
            memset(&spy.down, 0, sizeof spy.down);
        }
        if (in.down | in.rep | in.held | hidKeysUp()) { draw = 3; idleT = 0; } else idleT++;
        if (tT) { // 1 = recien pedido: ese cuadro hace la foto
            draw = draw ? draw : 1;
            heldKeys |= in.down & ~KEY_TOUCH;
            heldTap |= in.tap;
            in.down = in.rep = 0;
            in.tap = in.touching = false;
            if (++tT > TN) {
                tT = 0;
                draw = 3;
                if (calm) { heldKeys &= ~KEY_A; heldTap = false; }
                in.down = in.rep = heldKeys;
                if ((in.tap = heldTap)) in.down |= KEY_TOUCH;
                heldKeys = 0;
                heldTap = false;
            }
        }
        int side = tT || !in.held ? 0 : in.held & KEY_RIGHT ? 1 : in.held & KEY_LEFT ? -1 : 0;
        in.sideT = side && side == in.side ? in.sideT + 1 : side ? 1 : 0;
        in.side = side;
        if (scr == COUNT) { // por reloj: dura lo mismo aunque se pierdan cuadros
            static u64 before;
            static float part;
            u64 ms = osGetTime();
            if (!cf) { before = ms; part = 0; }
            part += (ms - before < 100 ? ms - before : 100) * 0.06f;
            before = ms;
            if (tT) part = 0;
            if (!cf && !tT) part = fmaxf(part, 1);
            cf += (int)part; part -= (int)part;
            draw = draw ? draw : 1;
        }
        if ((scr == GAME || scr == EXAM || scr == PARTY) && !tT) {
            playFrame();
            examScreen(); partyScreen();
            if (scr == PARTY && partyMoves()) { if (partyStep() == PA_TUG) idleT = 0; if (idleT <= NAP) draw = draw ? draw : 1; }
            if (scr == EXAM && (examView().age < 60 || examView().step == ES_NEXT)) { draw = draw ? draw : 1; idleT = 0; }
            GameStep g = gameView().step;
            if (g == GS_PLAY || g == GS_COUNT) { draw = draw ? draw : 1; idleT = 0; }
        }
        if (scr == SPLASH || wipe) {
            int every = scr != SPLASH || wipe || idleT < 600 ? 1 : idleT < 3600 ? 2 : 4; // sin tocar nada, el titulo se dibuja a 30 a los 10 s y a 15 al minuto: va igual de rapido y gasta menos
            if (sf % every == 0) draw = draw ? draw : 1;
            if (scr == SPLASH) sf++;
            if (wipe) {
                if (wipe == WIPE + 1 && scr == SPLASH) go(nProfiles > 1 ? PROF : HOME);
                if (++wipe > 2 * WIPE) { wipe = 0; draw = 3; }
            }
            if (wipe && scr != SPLASH) in.down = in.rep = 0, in.tap = false; // no pulsa nada mientras se abre
        }
        chooseSong();
        if (scr != shown) { // pantalla nueva
            if (!(scr == REST || scr == MAP || scr == HOME) || popBegun()) popStop();
            if (scr == HOME && ok && !noData && !dataLost) {
                if (firstOwed && nSets) { firstOwed = false; scr = NEWS; newEnter(); saved(logroSeen()); }
                else { goldNow(); popFire(NULL, 0, AV_SETS, true); } // lo que se gana fuera del entreno: minijuegos, el peso del diario
            } else if (scr == PROG) logroSync();
            month.start = 0; // lo apuntado puede haber cambiado
            sa = 0;
            if (scr != SETS && scr != REST) stamp = 0;
            if (shown == REST) cheer = 0; // el salto por un record se queda en el descanso
            if (coachHere()) greet(shown);
            if ((shown == DONE || shown == CONF || shown == DIARY || shown == PROF || shown == MACH || (shown == ROUTS && scr == PICK) || shown == GAME) && ok && !noData && copyStale()) copyWant = true;
            shown = scr;
        } else sa++;
        if (scr == SYNC) {
            static int wait;
            int before = netVisits();
            bool was = netOk;
            if (!pExportShares()) wait = 0;
            else if (netOk) { netOk = netPoll(); wait = 0; }
            else if (++wait >= 120) { wait = 0; netOk = netStart(); } // al abrir la tapa la wifi tarda en volver
            if (netOk != was && pExportShares()) pExportSay(netOk);
            if (netVisits() != before || netOk != was) draw = 3;
        }
        if (toastFrames > 0) { toastAge++; toastFrames--; if (toastAge < 28 || toastFrames < 12) draw = draw ? draw : toastFrames ? 1 : 3; }
        else toastAge = 0;
        if (popW) { popW--; draw = draw ? draw : 1;
        }
        if (mashing && !calm) mashing = false;
        if (mashing && (hidKeysDown() & (KEY_A | KEY_TOUCH)) && calm < 45) calm = 45; // hasta que pare tres cuartos de segundo
        if (calm && !--calm) draw = 3; // el boton se enciende
        if (popKey) { popKey--; draw = draw ? draw : 1; }
        if (stamp && !(tT && tT < HOLD)) { stamp--; draw = draw ? draw : 1; } // cae cuando la pantalla nueva ya casi esta quieta
        if (ok) timedSounds();
        if (ok && restTick()) draw = 3;
        if (ok && blockTick()) draw = 3;
        if (ok && holdTick()) draw = draw ? draw : 1;
        if (ok && !tT && (scr == PICK || (scr == WEEK && month.start))) {
            static int warmed = -1, at;
            int q = scr == PICK ? rt : wSel >= wStart && wSel - wStart < 31 ? month.d[wSel - wStart].r : -1;
            if (q != warmed || !sa) { warmed = q; at = 0; }
            if (q >= 0 && at < routines[q].n) bestSet(exKey(&routines[q].ex[at++]), -1);
        }
        if (endWait && (scr != MAP || (!popOn() && !tT))) { endWait = false; if (scr == MAP && running()) { openEnd(true); draw = 3; } }
        if (!tT && !stamp && !cheer && !popOn() && !lgBusy() && (scr != BLOCK || blockQuiet()) && (touchLater || (scr == BLOCK && !wkEdit && wkSaved < wk.round) || diaryPending() || (extrasPending() && idleT > 20) || (ruDirty && !ruLater && idleT > 30) || (restDirty && scr != REST) || (logroOwes() && scr != SETS && scr != PINS) || ((gamesDirty() || (whoDirty() && scr != WARD)) && !gamesStuck && (scr != GAME || (gameView().step == GS_RESULT && gameView().age > 120))))) { spyOn(); saveRest(); spyOff(); } // escribir en la SD para la imagen: con todo quieto
        bool planning = scr == ROUTS || scr == EDIT || scr == ITEM || scr == CATAL || scr == GUIDE || scr == FORMATO || scr == NUMS || scr == PAD; // montando una rutina no se para la imagen: la copia se hace al salir
        if (copyWant && !popOn() && !lgBusy() && !planning && scr != GAME && scr != PARTY && ok && !noData && !dataLost && !tT && !wipe && !runningSession() && sa > 40 && idleT > 20 && scr != SPLASH && scr != RESTORE && scr != ERASE) backup(false);
        if (laterN && toastFrames <= 0 && scr != SPLASH && !tT) { say(false, later[0]); toastFrames = 540; strcpy(later[0], later[1]); laterN--; }
        if (cheer && !tT) cheer--;
        if (woke) { // al cerrar la tapa se corta la wifi
            woke = false;
            draw = 3;
            idleT = 0;
            if (scr == SYNC && pExportShares()) netOk = netStart();
        }
        if (ok && coachHere()) { // el entrenador respira y habla; si nadie toca nada en un rato, se duerme y casi no gasta. Callado se dibuja a 30 a proposito: no se nota y gasta la mitad
            if (idleT < NAP && !tT && !wipe) talkTick();
            if (idleT < NAP ? tick % 2 == 0 || cheer || talk.n < talk.len : tick % 12 == 0) draw = draw ? draw : 1;
        }
        if (++idle >= 60) {
            idle = 0;
            draw = draw ? draw : 1;
            PTMU_GetBatteryLevel(&battery);
            int now = readToday();
            if (now != today) {
                bool waiting = day == today && (scr == BRIEF || (scr == COUNT && !runningSession())); // a punto de empezar el de hoy
                today = now;
                if (waiting || scr == PROF || scr == HOME || scr == PICK) day = trainDay();
            }
        }
        static long long lastSec;
        if (runningSession() && now() != lastSec) { // el cronometro cambia cada segundo
            lastSec = now();
            if (lastSec % 60 == 0 && closeForgotten(lastSec)) say(false, T(TX_CERRE_UN_ENTRENO_QUE_QUEDO));
            if (scr == MAP || scr == SETS || scr == PINS || scr == HOME || scr == TIMED) draw = draw ? draw : 1;
        }
        if (idleT > NAP && !draw && (scr == ARCADE || scr == WARD || scr == GAME || scr == EXAM || scr == PARTY) && tick % 12) continue; // nadie toca nada: los personajes se mueven a saltos, como el entrenador dormido
        if (!draw && !moving) continue; // sin cambios no se redibuja: gasta menos bateria
        if (draw) draw--;
        moving = false;

        if (tT == 2) { takeSnap(0, ts, 400); if (!homeShot) takeSnap(1, bs, 320); homeShot = false; }
        C3D_FrameBegin(0); // la espera a la pantalla ya la hace gspWaitForVBlank: dos la dejan en 30 por segundo
        if (ok) dress(bs);
        C2D_TextBufClear(tbuf);
        // Abajo primero: ahi se leen los toques, y arriba ya sale el resultado.
        Screen was = scr;
        C2D_TargetClear(bs, CARD);
        C2D_SceneBegin(bs);
        pushView(320);
        ground(sheetBot, 0, 213);
        C2D_ViewReset();
        if (!tT) ground(sheetBot, 213, 240);
        bodyView();
        if (ok) {
            static void (*const f[])(void) = {bProf, bHome, bPick, bMap, bSets, bPins, bDiary, bWeek, bProg, bSync, bConf, bSplash, bDone, bBrief, bCount, bRest, bMach, bRestore, bBars, bRouts, bEdit, bItem, bCatal, bGuide, bTimed, bForce, bArcade, bGame, bExam, bWard, bParty, bErase, bBlock, bFormat, bNums, bBack, bTry, bSkin, bPad, bAwards, bNews};
            static Ui before;
            look(&before);
            if (scr != SETS && scr != TIMED) jump.on = false;
            if (endWait && scr == MAP) { if (in.down) popSkip(); in = (Input){0}; } // un toque adelanta los avisos
            if (jump.on) { Input kept = in; in = (Input){0}; f[scr](); in = kept; bJump(); } else f[scr]();
            if (kb && (scr != before.scr || slide || setNo != before.page[3] || dDay != before.page[1])) kb = KB_NONE; // ya no seria para lo que se toco
            feedback(&before);
            pushOld(1, 320);
            homeLeave();
            C2D_ViewReset();
            drawRing();
            drawWipe(320);
        } else {
            text(F16, 160, 90, C, INK, T(TX_CIERRO_SIN_TOCAR_TUS_DATOS));
            if ((in.down | footer((Hint[]){{"START", T(TX_SALIR), KEY_START}}, 1)) & KEY_START) quit = true;
        }
        if ((scr != was || slide) && snapOk && !quit) { // arriba se queda lo viejo hasta que empiece el cambio
            tDir = slide ? slide : rank(scr) >= rank(was) ? 1 : -1;
            static int page_;
            tTop = scr == DONE && was == DONE ? page_ == DP_WON || done_.page == DP_WON : !((was == SETS && scr == PINS) || (was == PINS && scr == SETS)) || slide;
            tT = 1;
            slide = 0;
            page_ = scr == DONE ? done_.page : 0;
            if (was == HOME && scr != HOME) homeSnap(); else homeGone = -1;
            toastSnap = tTop && toastFrames > 0 && toastAge > 1 ? toastN : -1;
            draw = 3;
            C3D_FrameEnd(0);
            continue;
        }
        slide = 0;
        C2D_TargetClear(ts, CARD);
        C2D_SceneBegin(ts);
        int keep = tT;
        if (!tTop) tT = 0;
        pushView(400);
        ground(sheetTop, 26, 240);
        C2D_ViewReset();
        if (!tT) ground(sheetTop, 0, 26);
        bodyView();
        if (ok) top(); else text(F16, 200, 100, C, INK, err);
        if (ok && (scr == REST || scr == MAP || scr == HOME)) popDraw(scr == REST); // la medalla y el logro, encima de todo
        pushOld(0, 400);
        tT = keep;
        vx = 0;
        C2D_ViewReset();
        drawToast();
        drawWipe(400);
        C3D_FrameEnd(0);
        if (kb) {
            static Ui before;
            in.down = in.rep = 0;
            look(&before);
            runKeyboard();
            feedback(&before);
            draw = 3;
        }
    }
    saveRest();
    if (ok) { // si cierra el sistema hay unos 4 segundos: solo lo que falte. Lo repetido se ordena otro dia
        if (aptShouldClose()) flushData();
        else if (!noData) {
            tidyProfiles();
            clockCopies();
            if (!dataLost && copyStale()) copyMake();
        }
    }
    musicExit();
    sfxExit();
    musicFree();
    netStop();
    aptUnhook(&cookie);
    spyStop();
    if (tbuf) C2D_TextBufDelete(tbuf);
    if (c2) C2D_Fini();
    if (c3) C3D_Fini(); // espera al ultimo cuadro: hasta aqui no se suelta ningun dibujo
    if (snapTex[0].data) C3D_TexDelete(&snapTex[0]);
    if (snapTex[1].data) C3D_TexDelete(&snapTex[1]);
    shapeExit();
    themeSample(-1);
    themeFree();
    lgFree();
    for (int i = 0; i < NF; i++) if (font[i]) C2D_FontFree(font[i]);
    if (why) { // en vez de cerrarse sin decir nada
        consoleInit(GFX_BOTTOM, NULL);
        printf(T(TX_TRAINING_ACADEMY_TUS), why);
        while (aptMainLoop()) {
            gspWaitForVBlank();
            hidScanInput();
            if (hidKeysDown() & KEY_START) break;
            gfxFlushBuffers();
            gfxSwapBuffers();
        }
    }
    ptmuExit();
    if (rom) romfsExit();
    gfxExit();
    return 0;
}
