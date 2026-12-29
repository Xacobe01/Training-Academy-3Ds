// ¿Verdad o mito?: diez frases. Despues de cada una, el porque; mientras se lee, el reloj no corre.
#include "juego.h"
#include "ui.h"
#include "core.h"
enum { ROUNDS = 10, CLOCK = 3600, READ = 480, MINREAD = 25 };
static int pickd[ROUNDS], n, at, left, total, streak, bestStreak, points, hits;
static int read, cards; // cuadros que quedan para leer el porque; cuadros desde que salio la tarjeta
static bool said, right;
static float drag, dragFrom;
static bool dragging;

static int weight(int i) { // de menos a mas: primero las falladas otro dia y las que no han salido; al final, las recientes
    bool ok;
    int day = quizLast(questions[i].id, &ok);
    return (!day ? 1 : ok ? 2 + (day > gameToday - 7) + (day == gameToday) : day < gameToday ? 0 : 3) * 1000 + gameRnd(1000);
}
static bool exam;
static bool enter(const GameIn *g) {
    static int w[256];
    exam = g->exam;
    n = at = streak = bestStreak = points = hits = read = cards = 0;
    drag = 0;
    dragging = false;
    total = g->frames;
    left = CLOCK < total ? CLOCK : total;
    for (int i = 0; i < nQuestions && i < 256; i++) w[i] = questions[i].kind == Q_MYTH ? weight(i) : 1 << 30;
    for (int lv = 1; lv <= 3; lv++) // cuatro faciles, cuatro medias y dos dificiles
        for (int k = 0; k < (lv < 3 ? 4 : 2); k++) {
            int b = -1;
            for (int i = 0; i < nQuestions && i < 256; i++) if (questions[i].level == lv && w[i] < 1 << 30 && (b < 0 || w[i] < w[b])) b = i;
            if (b >= 0) { pickd[n++] = b; w[b] = 1 << 30; }
        }
    return n > 0;
}
static void leave(void) {}
static GameOut result(void) { return (GameOut){points, medalOf(points, 35, 60, 85)}; }
static void answer(bool truth) {
    const Question *q = &questions[pickd[at]];
    said = truth;
    right = truth == q->truth;
    if (right) { // 7, 8, 9, 10 y 11 a partir del quinto seguido: las diez son 100
        static const int P[] = {7, 8, 9, 10};
        points += streak < 4 ? P[streak] : 11;
        streak++;
        hits++;
        if (streak > bestStreak) bestStreak = streak;
    } else streak = 0;
    quizMark(q->id, right);
    read = exam ? 75 : READ; // en el examen no hay tiempo de leer
    drag = truth ? 1 : -1;
    dragging = false;
    cue(right ? SFX_SAVE : SFX_ERROR, 1);
}
static bool update(void) {
    if (--total <= 0) return false;
    if (read) {
        bool go = (exam ? 75 : READ) - read > MINREAD && (in.down & (KEY_A | KEY_Y | KEY_B) || tap(0, 0, 320, 213));
        read = go ? 0 : read - 1;
        if (!read) { cards = 0; drag = 0; cue(SFX_PAGE, 1); if (++at == n || left <= 0) return false; }
        return true;
    }
    cards++;
    if (--left <= 0) return false;
    if (in.down & KEY_A) answer(true);
    else if (in.down & (KEY_Y | KEY_B)) answer(false);
    else if (tap(8, 24, 88, 164)) answer(false);
    else if (tap(224, 24, 88, 164)) answer(true);
    else if (tap(100, 24, 120, 164)) { dragging = true; dragFrom = in.x; }
    else if (dragging && in.touching) drag = fmaxf(-1, fminf(1, (in.x - dragFrom) / 70));
    else if (dragging) { dragging = false; if (fabsf(drag) > 0.6f) answer(drag > 0); else drag = 0; }
    else if (in.down & (KEY_LEFT | KEY_RIGHT)) drag = 0;
    return true;
}
static void top(void) {
    char b[40];
    const Question *q = &questions[pickd[at < n ? at : n - 1]];
    snprintf(b, sizeof b, T(TX_MJ_RACHA), streak);
    gameHead((left + 59) / 60, T(TX_MJ_MITO), streak > 1 ? b : "");
    card(14, 38, 262, 116, 9, 4, BOARD, CARD_E);
    textf(F16, 28, 43, L, HOT, T(exam ? TX_MJ_PREGUNTA_SOLA : TX_MJ_PREGUNTA), at + 1, n);
    textWrap(F20, 28, 63, L, INK, q->text[lang], 238, 22);
    if (read) {
        card(14, 163, 262, 72, 9, 4, right ? CARD : WHITE, right ? LEAF : HOT);
        text(F16, 26, 165, L, right ? LEAF_E : HOT, T(q->truth ? TX_MJ_ES_VERDAD : TX_MJ_ES_MITO));
        textWrap(F16, 26, 183, L, INK, q->why[lang], 240, 16);
    }
    mascotReact(268, 64, right, read ? (exam ? 75 : READ) - read : -1);
    animate();
}
static void side(float x, u32 fill, u32 edge, const char *t, const char *key, bool on) {
    card(x, 24, 88, 164, 10, 4, fill, on ? SUN : edge);
    text(F20, x + 44, 86, C, WHITE, t);
    keyTag(x + 44, 124, key, true);
}
static void stroke(float z, float x0, float y0, float x1, float y1) { // un trazo del visto o del aspa, desde el centro del sello y creciendo con el. Las puntas redondas juntan la esquina sin mella
    x0 = 160 + x0 * z; y0 = 100 + y0 * z; x1 = 160 + x1 * z; y1 = 100 + y1 * z;
    line(x0, y0, x1, y1, 10 * z, WHITE); disc(x0, y0, 5 * z, WHITE); disc(x1, y1, 5 * z, WHITE);
}
static void bottom(void) {
    gameFoot(NULL, NULL);
    side(8, HOT, RGB(140, 34, 8), T(TX_MJ_ES_MITO), "Y", read ? !said : drag < -0.6f);
    side(224, LEAF, LEAF_E, T(TX_MJ_ES_VERDAD), "A", read ? said : drag > 0.6f);
    if (read) {
        float z = back(clamp01(((exam ? 75 : READ) - read) / 14.0f));
        disc(160 + 3, 100 + 3, 42 * z, SHADOW);
        disc(160, 100, 42 * z, right ? LEAF_E : RGB(140, 34, 8));
        disc(160, 100, 38 * z, right ? LEAF : HOT);
        if (z > 0.1f && right) { stroke(z, -19, 1, -6, 14); stroke(z, -6, 14, 20, -14); }
        else if (z > 0.1f) { stroke(z, -15, -15, 15, 15); stroke(z, 15, -15, -15, 15); }
        keyText(F13, 160, 192, SOFT, T(TX_MJ_SEGUIR_A), "A", false);
        return;
    }
    float in_ = back(clamp01(cards / 14.0f)), y = 40 + 200 * (1 - in_), x = 108 + drag * 80;
    card(x, y, 104, 132, 10, 4, WHITE, CARD_E);
    text(F46, x + 52, y + 24, C, plateC(1), "?");
    text(F16, x + 52, y + 88, C, SOFT, T(TX_MJ_ARRASTRA));
}
const Game gameMyth = {"mito", TX_MJ_MITO, TX_MJ_MITO_COMO, G_QUIZ, 45, 120, 1, enter, update, top, bottom, result, leave, .part = EP_KNOW, .par = 45};
