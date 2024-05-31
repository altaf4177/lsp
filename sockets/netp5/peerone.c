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
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#define PEER1_SOCKET_PATH "/tmp/peer1_socket"
#define PEER2_SOCKET_PATH "/tmp/peer2_socket"
#define BUFFER_SIZE 256
#define RETRY_DELAY 1
#define MAX_RETRIES 5

int main() {
    int sockfd;
    struct sockaddr_un peer1_addr, peer2_addr;
    char buffer[BUFFER_SIZE];
    int reuse = 1;

    // Create a socket
    sockfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    // Set the SO_REUSEADDR option
    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("setsockopt");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // Bind the socket to a file path for peer2
    memset(&peer2_addr, 0, sizeof(struct sockaddr_un));
    peer2_addr.sun_family = AF_UNIX;
    strncpy(peer2_addr.sun_path, PEER2_SOCKET_PATH, sizeof(peer2_addr.sun_path) - 1);
    unlink(PEER2_SOCKET_PATH);  // Remove any existing socket file
    if (bind(sockfd, (struct sockaddr *)&peer2_addr, sizeof(struct sockaddr_un)) < 0) {
        perror("bind");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // Prepare the address for peer1
    memset(&peer1_addr, 0, sizeof(struct sockaddr_un));
    peer1_addr.sun_family = AF_UNIX;
    strncpy(peer1_addr.sun_path, PEER1_SOCKET_PATH, sizeof(peer1_addr.sun_path) - 1);

    // Receive a message from peer1
    int bytes_received = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, NULL, NULL);
    if (bytes_received < 0) {
        perror("recvfrom");
    } else {
        buffer[bytes_received] = '\0';
        printf("Received message from peer1: %s\n", buffer);
    }

    // Send a response to peer1
    const char *response = "Hello from peer2!";
    if (sendto(sockfd, response, strlen(response), 0, (struct sockaddr *)&peer1_addr, sizeof(struct sockaddr_un)) < 0) {
        perror("sendto");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    printf("Response sent to peer1: %s\n", response);

    close(sockfd);
    unlink(PEER2_SOCKET_PATH);

    return 0;
}