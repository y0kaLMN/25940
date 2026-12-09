#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/select.h>
#include <errno.h>

#define SOCK_PATH "/tmp/30.sock"
#define BUF_SIZE 1024

int main(void)
{
    int server_fd, client_fd;
    fd_set readfds; // Клиенты, доступные для чтения
    struct sockaddr_un addr;
    char buf[BUF_SIZE];
    int clients[FD_SETSIZE];
    int i, n, max_fd, nready;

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

    printf("waiting for clients....\n");
    fflush(stdout);

    while (1) {
        // Обновляем readfds
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        max_fd = server_fd;

        for (i = 0; i < FD_SETSIZE; ++i) {
            if (clients[i] != -1) {
                FD_SET(clients[i], &readfds);
                if (clients[i] > max_fd) max_fd = clients[i];
            }
        }

        // Ждём пока кто-то подключится
        nready = select(max_fd + 1, &readfds, NULL, NULL, NULL);
        if (nready < 0) {
            if (errno == EINTR) continue;
            perror("select");
            break;
        }

        // Проверяем сервер
        if (FD_ISSET(server_fd, &readfds)) {
            // Ждём клиента
            client_fd = accept(server_fd, NULL, NULL);
            if (client_fd == -1){
                perror("accept");
            } 
            else{
                // Если есть места, добавляем в свободное
                for (i = 0; i < FD_SETSIZE; ++i) {
                    if (clients[i] == -1){ 
                        clients[i] = client_fd; 
                        break; 
                    }
                }
                // Иначе закрываем
                if (i == FD_SETSIZE) {
                    fprintf(stderr, "too many clients\n");
                    close(client_fd);
                } 
                else {
                    printf("new client fd=%d\n", client_fd);
                    fflush(stdout);
                }
            }
        }

        // Читаем с каждого доступного клиента
        for (i = 0; i < FD_SETSIZE; ++i){
            client_fd = clients[i];
            if (client_fd == -1) continue;
            if (!FD_ISSET(client_fd, &readfds)) continue;

            n = read(client_fd, buf, sizeof(buf));
            if (n > 0) {
                for (int i = 0; i < n; i++){
                    buf[i] = toupper((unsigned char)buf[i]);
                }
                printf("%d: ", client_fd);
                fwrite(buf, 1, n, stdout);
            } 
            // Если отключился, закрываем
            else if (n == 0){
                printf("client %d disconnected\n", client_fd);
                fflush(stdout);
                close(client_fd);
                clients[i] = -1;
            } 
            else{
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