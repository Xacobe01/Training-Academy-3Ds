// corte N programa args... : ejecuta el programa y lo mata en su escritura numero N, como un apagon. Una escritura se queda a la mitad;
// renombrar, borrar o crear no llega a hacerse. Cuenta solo lo que toca la carpeta de datos. N = 0: no corta. Imprime "ESCRITURAS n" en stderr.
// PRUEBA_DIR=carpeta : solo cuentan las rutas y archivos que esten dentro. Linux x86_64. gcc -O2 corte.c -o corte
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <limits.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/syscall.h>
static const char *dir; static pid_t p;
static int inside(const char *s) { return strstr(s, dir) != NULL; }
static int path(unsigned long a) { // ruta en la memoria del programa
    char b[PATH_MAX] = ""; size_t n = 0;
    for (; a && n + 8 < sizeof b; n += 8) { long w = ptrace(PTRACE_PEEKDATA, p, a + n, 0); memcpy(b + n, &w, 8); if (memchr(&w, 0, 8)) break; }
    return inside(b);
}
static int fdIn(long fd) { char l[64], b[PATH_MAX] = ""; snprintf(l, sizeof l, "/proc/%d/fd/%ld", p, fd); ssize_t n = readlink(l, b, sizeof b - 1); return n > 0 && inside(b); }
int main(int c, char **v) {
    int at = atoi(v[1]), n = 0, st, in = 0; dir = getenv("PRUEBA_DIR"); if (!dir || c < 3) return 9;
    if (!(p = fork())) { ptrace(PTRACE_TRACEME, 0, 0, 0); raise(SIGSTOP); execvp(v[2], v + 2); _exit(127); }
    waitpid(p, &st, 0); ptrace(PTRACE_SETOPTIONS, p, 0, PTRACE_O_TRACESYSGOOD | PTRACE_O_EXITKILL);
    for (int sig = 0;;) {
        ptrace(PTRACE_SYSCALL, p, 0, sig); waitpid(p, &st, 0); sig = 0;
        if (WIFEXITED(st)) { fprintf(stderr, "ESCRITURAS %d\n", n); return WEXITSTATUS(st); }
        if (WIFSIGNALED(st)) { fprintf(stderr, "ESCRITURAS %d SENAL %d\n", n, WTERMSIG(st)); return 128 + WTERMSIG(st); }
        if (WSTOPSIG(st) != (SIGTRAP | 0x80)) { if (WSTOPSIG(st) != SIGTRAP) sig = WSTOPSIG(st); continue; }
        in = !in; if (!in) continue;
        struct user_regs_struct r; ptrace(PTRACE_GETREGS, p, 0, &r); int w = 0, hit = 0;
        switch (r.orig_rax) {
        case SYS_write: case SYS_pwrite64: case SYS_writev: hit = w = fdIn(r.rdi); if (r.orig_rax == SYS_writev) w = 0; break;
        case SYS_ftruncate: hit = fdIn(r.rdi); break;
        case SYS_open: case SYS_creat: hit = (r.orig_rax == SYS_creat || r.rsi & (O_CREAT | O_TRUNC)) && path(r.rdi); break;
        case SYS_openat: hit = r.rdx & (O_CREAT | O_TRUNC) && path(r.rsi); break;
        case SYS_rename: case SYS_unlink: case SYS_rmdir: case SYS_mkdir: case SYS_truncate: hit = path(r.rdi); break;
        case SYS_renameat: case SYS_renameat2: case SYS_unlinkat: case SYS_mkdirat: hit = path(r.rsi); break;
        }
        if (!hit || ++n != at) continue;
        if (w && r.rdx > 1) { r.rdx /= 2; ptrace(PTRACE_SETREGS, p, 0, &r); ptrace(PTRACE_SYSCALL, p, 0, 0); waitpid(p, &st, 0); }
        kill(p, SIGKILL); waitpid(p, &st, 0); fprintf(stderr, "CORTADO %d\n", n); return 77;
    }
}
