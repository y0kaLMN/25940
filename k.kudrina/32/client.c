#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <time.h>

#define SOCK_PATH "/tmp/30.sock"
#define BUF_SIZE  1024

int main(int argc, char *argv[])
{
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file-or-command>\n", argv[0]);
        exit(1);
    }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);

    signal(SIGPIPE, SIG_IGN);

    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) { perror("socket"); exit(1); }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    if (connect(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("connect");
        exit(1);
    }

    FILE *fp = popen(argv[1], "r");
    if (!fp) { perror("popen"); close(server_fd); exit(1); }

    char buf[BUF_SIZE];
    ssize_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        ssize_t off = 0;
        while (off < n) {
            ssize_t w = write(server_fd, buf + off, n - off);
            if (w < 0) {
                if (errno == EPIPE || errno == ECONNRESET)
                    printf("server disconnected\n");
                else
                    perror("write");
                pclose(fp);
                close(server_fd);
                clock_gettime(CLOCK_MONOTONIC, &t1);
                double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;
                printf("Time %d: %.6f sec\n", (int)getpid(), elapsed);
                return 0;
            }
            off += w;
        }
    }

    pclose(fp);
    close(server_fd);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9;
    printf("Time %d: %.6f sec\n", (int)getpid(), elapsed);
    return 0;
}