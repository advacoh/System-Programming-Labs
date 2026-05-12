/* main.c — low-level encoder for Task 0C: no stdlib, system calls only */
#include "util.h"

/* ---- Linux 32-bit syscalls & flags ---- */
#define SYS_EXIT   1
#define SYS_READ   3
#define SYS_WRITE  4
#define SYS_OPEN   5
#define SYS_CLOSE  6

#define O_RDONLY   0
#define O_WRONLY   1
#define O_RDWR     2
#define O_CREAT    64
#define O_TRUNC    512

#define STDIN_FD   0
#define STDOUT_FD  1
#define STDERR_FD  2

/* small helpers (use util.c: strlen + system_call) */
static void write_str(int fd, const char *s) {
    int len = strlen(s);
    if (len > 0) {
        system_call(SYS_WRITE, fd, (int)s, len);
    }
}

static void exit_code(int code) {
    system_call(SYS_EXIT, code, 0, 0);
}

/* encode: if c in 'A'..'Z' add 3 (wrap mod 26) */
static unsigned char encode_uc(unsigned char c) {
    if (c >= 'A' && c <= 'Z') {
        c = (unsigned char)('A' + ((c - 'A' + 3) % 26));
    }
    return c;
}

int main(int argc, char *argv[], char *envp[]) {
    int in_fd = STDIN_FD;
    int out_fd = STDOUT_FD;
    char *in_name = 0;
    char *out_name = 0;

    /* ---- parse argv for -i{file}, -o{file} (no string.h) ---- */
    {
        int i;
        for (i = 1; i < argc; i++) {
            char *a = argv[i];
            if (a[0] == '-' && a[1] == 'i') {
                in_name = a + 2;
            } else if (a[0] == '-' && a[1] == 'o') {
                out_name = a + 2;
            }
            /* deliberately ignore other flags; this is the simplified encoder */
        }
    }

    /* ---- open files if requested ---- */
    if (in_name) {
        int fd = system_call(SYS_OPEN, (int)in_name, O_RDONLY, 0);
        if (fd < 0) {
            write_str(STDERR_FD, "Error: cannot open input file\n");
            exit_code(1);
        }
        in_fd = fd;
    }
    if (out_name) {
        /* create/truncate with mode 0644 */
        int fd = system_call(SYS_OPEN, (int)out_name, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            write_str(STDERR_FD, "Error: cannot open output file\n");
            if (in_fd != STDIN_FD) system_call(SYS_CLOSE, in_fd, 0, 0);
            exit_code(1);
        }
        out_fd = fd;
    }

    /* ---- read->encode->write loop ---- */
    {
        unsigned char buf[256];
        int n;
        for (;;) {
            n = system_call(SYS_READ, in_fd, (int)buf, (int)sizeof(buf));
            if (n <= 0) break; /* 0 = EOF, <0 = error */
            {
                int i;
                for (i = 0; i < n; i++) {
                    buf[i] = encode_uc(buf[i]);
                }
            }
            /* best-effort write loop in case of partial writes */
            {
                int written = 0;
                while (written < n) {
                    int w = system_call(SYS_WRITE, out_fd, (int)(buf + written), n - written);
                    if (w < 0) { /* write error */
                        write_str(STDERR_FD, "Error: write failed\n");
                        if (in_fd != STDIN_FD) system_call(SYS_CLOSE, in_fd, 0, 0);
                        if (out_fd != STDOUT_FD) system_call(SYS_CLOSE, out_fd, 0, 0);
                        exit_code(1);
                    }
                    written += w;
                }
            }
        }
        if (n < 0) {
            write_str(STDERR_FD, "Error: read failed\n");
            if (in_fd != STDIN_FD) system_call(SYS_CLOSE, in_fd, 0, 0);
            if (out_fd != STDOUT_FD) system_call(SYS_CLOSE, out_fd, 0, 0);
            exit_code(1);
        }
    }

    /* ---- cleanup ---- */
    if (in_fd != STDIN_FD) system_call(SYS_CLOSE, in_fd, 0, 0);
    if (out_fd != STDOUT_FD) system_call(SYS_CLOSE, out_fd, 0, 0);

    return 0; /* start.s will perform exit with this status */
}
