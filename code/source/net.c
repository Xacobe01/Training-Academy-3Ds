#include "net.h"
#include "web.h"
#include <3ds.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <malloc.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
// Nada espera aqui: en cada cuadro se avanza lo que se pueda con cada conexion y se vuelve a dibujar.
enum { PORT = 8080, NCLI = 3, CHUNK = 4096, PER_FRAME = 2 };
enum { FREE, READING, SENDING, CLOSING };
typedef struct {
    int state, fd;
    u64 seen;            // ultima vez que avanzo
    int got, len, at;    // bytes de la peticion; bytes en buf y cuantos han salido
    long left;           // lo que queda por leer del archivo
    FILE *f;
    char *mem;           // o lo que queda, si se ha hecho en memoria
    size_t memAt;
    bool data;           // es una descarga
    char buf[CHUNK];
} Client;
static Client cli[NCLI];
static u32 *socMem;
static int srv = -1, visits;
static u32 myIp;
static u64 checked;
static char addr[48];

static void drop(Client *c) {
    if (c->f) fclose(c->f);
    free(c->mem);
    c->mem = NULL;
    if (c->state != FREE) close(c->fd);
    c->f = NULL;
    c->state = FREE;
}
bool netStart(void) {
    netStop();
    socMem = memalign(0x1000, 0x100000);
    if (!socMem) return false;
    if (R_FAILED(socInit(socMem, 0x100000))) { free(socMem); socMem = NULL; return false; }
    struct in_addr ip = {.s_addr = gethostid()};
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(PORT), .sin_addr.s_addr = ip.s_addr};
    if (ip.s_addr && ip.s_addr != 0xFFFFFFFF) srv = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1; // al volver la wifi, la direccion de antes puede seguir ocupada
    if (srv >= 0) setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    if (srv < 0 || bind(srv, (struct sockaddr *)&a, sizeof a) || listen(srv, 4)) { netStop(); return false; }
    snprintf(addr, sizeof addr, "http://%s:%d", inet_ntoa(ip), PORT);
    myIp = ip.s_addr;
    checked = osGetTime();
    return true;
}
void netStop(void) {
    for (int i = 0; i < NCLI; i++) drop(&cli[i]);
    if (srv >= 0) close(srv);
    srv = -1;
    if (socMem) { socExit(); free(socMem); socMem = NULL; }
    addr[0] = 0;
}
const char *netAddress(void) { return addr; }
void netReset(void) { visits = 0; }
int netVisits(void) { return visits; }

static void answer(Client *c) { // que se puede pedir, y que lleva, lo dice web.c
    char path[64] = "", extra[128] = "";
    bool head = !strncmp(c->buf, "HEAD ", 5);
    if (head || !strncmp(c->buf, "GET ", 4)) {
        const char *p = c->buf + (head ? 5 : 4);
        size_t n = strcspn(p, " ?\r\n");
        if (n < sizeof path) { memcpy(path, p, n); path[n] = 0; }
    }
    WebOut o;
    webGet(path, &o);
    c->state = SENDING;
    c->at = 0;
    c->left = 0;
    if (o.disk[0]) {
        c->f = fopen(o.disk, "rb");
        if (c->f) { fseek(c->f, 0, SEEK_END); c->left = ftell(c->f); rewind(c->f); } else o.status = 404;
    } else if (o.mem) { c->mem = o.mem; c->memAt = 0; c->left = o.len; }
    if (o.status != 200) { c->len = snprintf(c->buf, CHUNK, "HTTP/1.0 404 Not Found\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n%s", T(TX_WEB_SIN_DATOS)); return; }
    if (o.file[0]) snprintf(extra, sizeof extra, "Content-Disposition: attachment; filename=\"%s\"\r\n", o.file);
    c->data = o.file[0] || !strcmp(path, "/semana.js"); // las tarjetas ya estan en el movil
    // Con el tamano por delante, el movil sabe si la descarga se quedo a medias. Sin guardar: si se cambia lo elegido, la pagina es otra.
    c->len = snprintf(c->buf, CHUNK, "HTTP/1.0 200 OK\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %ld\r\nCache-Control: no-store\r\n%s\r\n", o.type, c->left, extra);
    if (head) { c->left = 0; c->data = false; }
}
static bool later(void) { return errno == EAGAIN || errno == EWOULDBLOCK; } // no es un fallo: aun no toca
static void step(Client *c, u64 now) {
    if (c->state == READING) {
        int n = recv(c->fd, c->buf + c->got, CHUNK - 1 - c->got, 0);
        if (n > 0) {
            c->got += n;
            c->buf[c->got] = 0;
            c->seen = now;
            if (strstr(c->buf, "\r\n\r\n") || c->got == CHUNK - 1) answer(c); // la peticion puede llegar a trozos
        } else if (!n || !later()) { drop(c); return; }
    }
    for (int k = 0; k < PER_FRAME && c->state == SENDING; k++) {
        if (c->at == c->len) {
            c->at = c->len = 0;
            if (c->left > 0) {
                c->len = c->left < CHUNK ? c->left : CHUNK;
                if (c->mem) { memcpy(c->buf, c->mem + c->memAt, c->len); c->memAt += c->len; }
                else c->len = fread(c->buf, 1, c->len, c->f);
                if (c->len <= 0) { drop(c); return; } // la SD fallo: que el movil lo vea incompleto
                c->left -= c->len;
            } else {
                visits += c->data;
                shutdown(c->fd, SHUT_WR);
                c->state = CLOSING;
                break;
            }
        }
        int n = send(c->fd, c->buf + c->at, c->len - c->at, 0);
        if (n > 0) { c->at += n; c->seen = now; }
        else if (n < 0 && later()) break;
        else { drop(c); return; }
    }
    if (c->state == CLOSING) { // se cierra cuando el movil lo ha recibido todo
        char rest[256];
        int n = recv(c->fd, rest, sizeof rest, 0);
        if (!n || (n < 0 && !later())) { drop(c); return; }
    }
    u64 max = c->state == CLOSING ? 2000 : 15000;
    if (now > c->seen + max) drop(c);
}
bool netPoll(void) {
    if (srv < 0) return false;
    u64 now = osGetTime();
    if (now > checked + 2000) { // la wifi se ha ido o ha cambiado de direccion
        checked = now;
        if ((u32)gethostid() != myIp) { netStop(); return false; }
    }
    struct pollfd p = {.fd = srv, .events = POLLIN};
    if (poll(&p, 1, 0) > 0) {
        Client *c = NULL;
        int best = 0;
        for (int i = 0; i < NCLI; i++) { // sitio libre; si no, el de quien no pide nada; y solo si no hay otro, el que ya esta acabando
            Client *q = &cli[i];
            int rank = q->state == FREE ? 3 : q->state == READING && !q->got ? 2 : q->state == CLOSING ? 1 : 0;
            if (rank > best || (rank && rank == best && q->seen < c->seen)) { best = rank; c = q; }
        }
        int fd = c ? accept(srv, NULL, NULL) : -1; // si no hay sitio, espera su turno
        if (fd >= 0) {
            drop(c);
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
            c->state = READING;
            c->fd = fd;
            c->seen = now;
            c->got = c->len = c->at = 0;
            c->left = 0;
            c->data = false;
        }
    }
    for (int i = 0; i < NCLI; i++) if (cli[i].state != FREE) step(&cli[i], now);
    return true;
}
