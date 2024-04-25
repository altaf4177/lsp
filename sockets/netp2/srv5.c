#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

#define PORT 8000
#define BUFFER_SIZE 256

void *thread_proc(void *arg);

int main(int argc, char *argv[]) {
    struct sockaddr_in servaddr;
    int listensock;
    int result;
    int nchildren = 5; // Default number of child threads
    pthread_t *threads;

    if (argc > 1) {
        nchildren = atoi(argv[1]);
    }

    listensock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listensock < 0) {
        perror("server socket creation failed");
        return 1;
    }

    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listensock, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("server bind failed");
        close(listensock);
        return 1;
    }

    if (listen(listensock, 5) < 0) {
        perror("server listen failed");
        close(listensock);
        return 1;
    }

    threads = malloc(nchildren * sizeof(pthread_t));
    if (threads == NULL) {
        perror("Failed to allocate memory for thread handles");
        close(listensock);
        return 1;
    }

    for (int x = 0; x < nchildren; x++) {
        if (pthread_create(&threads[x], NULL, thread_proc, (void *)(intptr_t)listensock) != 0) {
            perror("Thread creation failed");
            close(listensock);
            free(threads);
            return 1;
        }
    }

    // Join threads
    for (int x = 0; x < nchildren; x++) {
        pthread_join(threads[x], NULL);
    }

    free(threads);
    close(listensock);
    return 0;
}

void *thread_proc(void *arg) {
    int listensock = (int)(intptr_t)arg;
    int sock;
    char buffer[BUFFER_SIZE];
    int nread;

    while (1) {
        sock = accept(listensock, NULL, NULL);
        if (sock < 0) {
            perror("accept failed");
            continue;
        }

        printf("Client connected to thread %lu.\n", (unsigned long)pthread_self());

        while ((nread = read(sock, buffer, BUFFER_SIZE - 1)) > 0) {
            buffer[nread] = '\0';
            printf("Received: %s\n", buffer);
            write(sock, buffer, nread);
        }

        close(sock);
        printf("Client disconnected from thread %lu.\n", (unsigned long)pthread_self());
    }

    return NULL;
}

