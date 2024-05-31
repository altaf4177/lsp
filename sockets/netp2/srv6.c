/*
 * Copyright (c) 2024 Techveda
 * Author: Raghu Bharadwaj
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */


#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

#define PORT 8080
#define NUM_CHILDREN 3
#define NUM_THREADS_PER_CHILD 4
#define BUFFER_SIZE 1024

void handle_connection(int sock);
void *thread_function(void *arg);

void sigchld_handler(int sig) {
    // Clean up child processes that have terminated
    while (waitpid(-1, NULL, WNOHANG) > 0) ;
}

int main(int argc, char *argv[]) {
    int listensock, newsock, status;
    struct sockaddr_in servaddr;
    pid_t pid;
    pthread_t threads[NUM_THREADS_PER_CHILD];
    int i, j;

    signal(SIGCHLD, sigchld_handler);

    listensock = socket(AF_INET, SOCK_STREAM, 0);
    if (listensock < 0) {
        perror("socket");
        exit(1);
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(PORT);

    if (bind(listensock, (struct sockaddr *) &servaddr, sizeof(servaddr)) < 0) {
        perror("bind");
        close(listensock);
        exit(1);
    }

    if (listen(listensock, 10) < 0) {
        perror("listen");
        close(listensock);
        exit(1);
    }

    // Fork child processes
    for (i = 0; i < NUM_CHILDREN; i++) {
        pid = fork();
        if (pid == 0) {  // Child process
            for (j = 0; j < NUM_THREADS_PER_CHILD; j++) {
                if (pthread_create(&threads[j], NULL, thread_function, (void *)(intptr_t)listensock) != 0) {
                    perror("pthread_create");
                    close(listensock);
                    exit(1);
                }
            }

            // Wait for all threads to complete
            for (j = 0; j < NUM_THREADS_PER_CHILD; j++) {
                pthread_join(threads[j], NULL);
            }
            exit(0);  // Child exits after threads are done
        }
    }

    // Parent waits for all child processes to terminate
    while ((pid = wait(&status)) > 0);
    close(listensock);
    return 0;
}

void *thread_function(void *arg) {
    int listensock = (int)(intptr_t)arg;
    int sock;
    struct sockaddr_in client;
    socklen_t len = sizeof(client);

    while (1) {
        sock = accept(listensock, (struct sockaddr *)&client, &len);
        if (sock < 0) {
            perror("accept");
            continue;
        }
        handle_connection(sock);
    }

    return NULL;
}

void handle_connection(int sock) {
    char buffer[BUFFER_SIZE];
    int nread;

    nread = read(sock, buffer, BUFFER_SIZE - 1);
    if (nread > 0) {
        buffer[nread] = '\0';
        printf("Received: %s\n", buffer);
        write(sock, buffer, nread);
    }

    close(sock);
}