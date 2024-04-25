#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/wait.h>
#include <signal.h>

#define PORT 8000

void handle_sigchld(int sig) {
    // Clean up child processes that have terminated
    while (waitpid(-1, NULL, WNOHANG) > 0) {
        printf("Child process terminated and cleaned up\n");
    }
}

int main(int argc, char *argv[]) {
    int listensock, newsock;
    struct sockaddr_in servaddr;
    char buffer[256];  // Increased buffer size for better data handling
    pid_t pid;
    int nchildren = 5;  // Default number of child processes
    int x, nread;

    if (argc > 1) {
        nchildren = atoi(argv[1]);
    }

    listensock = socket(AF_INET, SOCK_STREAM, 0);
    if (listensock < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    if (setsockopt(listensock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt failed");
        close(listensock);
        exit(EXIT_FAILURE);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);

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

    signal(SIGCHLD, handle_sigchld);

    for (x = 0; x < nchildren; x++) {
        if ((pid = fork()) == 0) {  // Child process
            close(listensock); // Close listening socket in the child
            while (1) {
                newsock = accept(listensock, NULL, NULL);
                if (newsock < 0) {
                    perror("accept failed");
                    continue;
                }
                printf("Client connected to child process %d.\n", getpid());

                while ((nread = read(newsock, buffer, sizeof(buffer) - 1)) > 0) {
                    buffer[nread] = '\0';
                    printf("Received: %s\n", buffer);
                    write(newsock, buffer, nread);
                }

                printf("Client disconnected from child process %d.\n", getpid());
                close(newsock);
            }
            exit(0);
        } else if (pid > 0) {
            // Parent process
            close(newsock); // Ensure parent doesn't keep client sockets open
        } else {
            perror("fork failed");
            close(listensock);
            exit(EXIT_FAILURE);
        }
    }

    // Parent should also close listening socket if it's no longer needed
    close(listensock);
    for (x = 0; x < nchildren; x++) {
        wait(NULL);  // Wait for all child processes to exit
    }

    return 0;
}

