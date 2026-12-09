#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define SOCK_PATH "/tmp/30.sock"
#define BUF_SIZE 1024

int main(void)
{
    struct sockaddr_un addr;
    char buf[BUF_SIZE];
    int n;

    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1){ 
        perror("socket"); 
        exit(1); 
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    unlink(SOCK_PATH);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("bind"); 
        exit(1);
    }
    if (listen(server_fd, 1) == -1){ 
        perror("listen"); 
        exit(1); 
    }

    int client_fd = accept(server_fd, NULL, NULL);
    if (client_fd == -1){ 
        perror("accept"); 
        exit(1); 
    }

    while ((n = read(client_fd, buf, sizeof(buf))) > 0) {
        for (int i = 0; i < n; i++)
        {
            buf[i] = toupper((unsigned char)buf[i]);
        }
        fwrite(buf, 1, n, stdout);
    }

    close(client_fd);
    close(server_fd);
    unlink(SOCK_PATH);
    return 0;
}