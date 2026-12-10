#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/file.h>

#define SOCK_PATH "/tmp/30.sock"
#define BUF_SIZE  1024

static int clients[FD_SETSIZE];

static void set_async(int fd)
{
    int fl = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, fl | FASYNC | O_NONBLOCK);
    fcntl(fd, F_SETOWN, getpid());
}

int main(void)
{
    int server_fd, client_fd;
    struct sockaddr_un addr;
    char buf[BUF_SIZE];
    int i, n;

    for (i = 0; i < FD_SETSIZE; i++) clients[i] = -1;

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1){
        perror("socket");
        exit(EXIT_FAILURE);
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    unlink(SOCK_PATH);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        perror("bind"); exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 10) == -1) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    set_async(server_fd);

    // Блокируем SIGIO, чтобы обработать, когда сможем
    sigset_t ss;
    sigemptyset(&ss);
    sigaddset(&ss, SIGIO);
    sigprocmask(SIG_BLOCK, &ss, NULL);

    printf("waiting for clients....\n");
    fflush(stdout);

    while (1) {
        int sig;

        // Ждём сигнала от клиента
        sigwait(&ss, &sig);

        while ((client_fd = accept(server_fd, NULL, NULL)) != -1) {
            for (i = 0; i < FD_SETSIZE; ++i) {
                if (clients[i] == -1){
                    clients[i] = client_fd;
                    break;
                }
            }
            if (i == FD_SETSIZE) {
                fprintf(stderr, "too many clients\n");
                close(client_fd);
            } 
            else{
                set_async(client_fd);
                printf("new client fd=%d\n", client_fd);
                fflush(stdout);
            }
        }
        if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
            perror("accept");

        // Пытаемся читать со всех, кто подключился
        for (i = 0; i < FD_SETSIZE; ++i){
            client_fd = clients[i];
            if (client_fd == -1) continue;

            while ((n = read(client_fd, buf, sizeof(buf))) > 0){
                for (int j = 0; j < n; j++)
                    buf[j] = toupper((unsigned char)buf[j]);
                printf("%d: ", client_fd);
                fflush(stdout);
                fwrite(buf, 1, n, stdout);
            }

            if (n == 0){
                printf("client %d disconnected\n", client_fd);
                fflush(stdout);
                close(client_fd);
                clients[i] = -1;
            } 
            else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK){
                perror("read");
                close(client_fd);
                clients[i] = -1;
            }
        }
    }

    for (i = 0; i < FD_SETSIZE; i++){
        if (clients[i] != -1) close(clients[i]);
    }
    close(server_fd);
    unlink(SOCK_PATH);
    return 0;
}
