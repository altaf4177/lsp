#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/wait.h>
#include <signal.h>

void sigchld_handler(int signo) {
    // Clean up zombie processes
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int main(int argc, char *argv[]) {
    struct sockaddr_in servaddr;
    int listensock, newsock;
    char buffer[256];  // Increased buffer size
    int pid, val;

    listensock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listensock < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    val = 1;
    if (setsockopt(listensock, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val)) < 0) {
        perror("setsockopt failed");
        close(listensock);
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(8000);
    servaddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listensock, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind failed");
        close(listensock);
        exit(EXIT_FAILURE);
    }

    if (listen(listensock, 5) < 0) {
        perror("listen failed");
        close(listensock);
        exit(EXIT_FAILURE);
    }

    signal(SIGCHLD, sigchld_handler);

    while (1) {
        newsock = accept(listensock, NULL, NULL);
        if (newsock < 0) {
            perror("accept failed");
            continue;
        }

        pid = fork();
        if (pid < 0) {
            perror("fork failed");
            close(newsock);
            continue;
        }

        if (pid == 0) {  // Child process
            close(listensock);
            int nread = read(newsock, buffer, sizeof(buffer) - 1);
            if (nread > 0) {
                buffer[nread] = '\0';
                printf("Received: %s\n", buffer);
                write(newsock, buffer, nread);
            }
            close(newsock);
            exit(0);
        } else {  // Parent process
            close(newsock);
        }
    }

    return 0;
}

