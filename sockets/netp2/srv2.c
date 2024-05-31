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