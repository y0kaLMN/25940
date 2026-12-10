#include <process.h>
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
int in;

int main(int argc, char* argv[])
{
    clock_t start_tick, end_tick;
    double elapsed_time;
    start_tick = clock();

    char* filename = argv[1];
    struct sockaddr_un addr;
    char buf[BUF_SIZE];
    int n;

    signal(SIGPIPE, SIG_IGN);

    int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1){ 
        perror("socket"); 
        exit(1); 
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    if (connect(server_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("connect"); 
        exit(1);
    }
    in = open(filename, 0);
    while ((n = read(in, buf, sizeof(buf))) > 0) {
        if (write(server_fd, buf, n) < 0){
            if (errno == EPIPE || errno == ECONNRESET) printf("server disconnected\n");
            else perror("write");
            break;
        }
    }
    close(server_fd);
    end_tick = clock(); 
    elapsed_time = (double)(end_tick - start_tick) / CLOCKS_PER_SEC; 

    printf("Время выполнения %d: %.6f секунд\n", getpid(), elapsed_time);
    return 0;
}