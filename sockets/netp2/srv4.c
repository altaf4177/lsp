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
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

void *thread_proc(void *arg);

int main(int argc, char *argv[]) {
    struct sockaddr_in servaddr;
    int listensock, newsock;
    pthread_t thread_id;
    int val = 1;

    // Create listening socket
    listensock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listensock < 0) {
        perror("server2: socket");
        return 1;
    }

    // Set socket options
    if (setsockopt(listensock, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val)) < 0) {
        perror("server2: setsockopt");
        close(listensock);
        return 1;
    }

    // Configure server address
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(8000);
    servaddr.sin_addr.s_addr = INADDR_ANY;

    // Bind socket
    if (bind(listensock, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("exserver4: bind");
        close(listensock);
        return 1;
    }

    // Start listening
    if (listen(listensock, 5) < 0) {
        perror("exserver4: listen");
        close(listensock);
        return 1;
    }

    // Main server loop
    while (1) {
        newsock = accept(listensock, NULL, NULL);
        if (newsock < 0) {
            perror("exserver4: accept");
            continue;  // Continue accepting other connections
        }

        // Create a new thread for each connection
        if (pthread_create(&thread_id, NULL, thread_proc, (void *)(intptr_t)newsock) != 0) {
            perror("Could not create thread");
            close(newsock);
            continue;
        }

        pthread_detach(thread_id);  // Allow thread resources to be reclaimed once it finishes
    }

    close(listensock);
    return 0;
}

void *thread_proc(void *arg) {
    int sock = (int)(intptr_t)arg;
    char buffer[256];  // Increased buffer size
    int nread;

    printf("Thread %lu for connection started.\n", (unsigned long)pthread_self());

    nread = read(sock, buffer, sizeof(buffer) - 1);
    if (nread > 0) {
        buffer[nread] = '\0';
        printf("Received: %s\n", buffer);
        write(sock, buffer, nread);
    } else {
        perror("Read error");
    }

    printf("Thread %lu for connection finished.\n", (unsigned long)pthread_self());
    close(sock);
    return NULL;
}