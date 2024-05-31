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


#include "ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

// Initialize the publisher
int ipc_publisher_init() {
    int pub_sockfd;

    pub_sockfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (pub_sockfd < 0) {
        perror("socket");
        return -1;
    }

    return pub_sockfd;
}

// Initialize the registration socket for the publisher
int ipc_registration_init() {
    int reg_sockfd;
    struct sockaddr_un reg_addr;

    reg_sockfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (reg_sockfd < 0) {
        perror("socket");
        return -1;
    }

    memset(&reg_addr, 0, sizeof(struct sockaddr_un));
    reg_addr.sun_family = AF_UNIX;
    strncpy(reg_addr.sun_path, REGISTRATION_SOCKET_PATH, sizeof(reg_addr.sun_path) - 1);
    unlink(REGISTRATION_SOCKET_PATH);  // Remove any existing socket file

    if (bind(reg_sockfd, (struct sockaddr *)&reg_addr, sizeof(struct sockaddr_un)) < 0) {
        perror("bind");
        close(reg_sockfd);
        return -1;
    }

    return reg_sockfd;
}

// Initialize the subscriber
int ipc_subscriber_init(const char* sub_path) {
    int sub_sockfd;
    struct sockaddr_un sub_addr;

    sub_sockfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (sub_sockfd < 0) {
        perror("socket");
        return -1;
    }

    memset(&sub_addr, 0, sizeof(struct sockaddr_un));
    sub_addr.sun_family = AF_UNIX;
    strncpy(sub_addr.sun_path, sub_path, sizeof(sub_addr.sun_path) - 1);
    unlink(sub_path);  // Remove any existing socket file

    if (bind(sub_sockfd, (struct sockaddr *)&sub_addr, sizeof(struct sockaddr_un)) < 0) {
        perror("bind");
        close(sub_sockfd);
        return -1;
    }

    return sub_sockfd;
}

// Register a subscriber
int ipc_register_subscriber(int reg_sockfd, const char *sub_path) {
    struct sockaddr_un reg_addr;
    memset(&reg_addr, 0, sizeof(struct sockaddr_un));
    reg_addr.sun_family = AF_UNIX;
    strncpy(reg_addr.sun_path, REGISTRATION_SOCKET_PATH, sizeof(reg_addr.sun_path) - 1);

    int bytes_sent = sendto(reg_sockfd, sub_path, strlen(sub_path), 0, (struct sockaddr *)&reg_addr, sizeof(struct sockaddr_un));
    if (bytes_sent < 0) {
        perror("sendto");
        return -1;
    }
    return bytes_sent;
}

// Publish a message
int ipc_publish(int pub_sockfd, const char **sub_paths, int num_subs, const char *message) {
    struct sockaddr_un sub_addr;
    memset(&sub_addr, 0, sizeof(struct sockaddr_un));
    sub_addr.sun_family = AF_UNIX;

    for (int i = 0; i < num_subs; ++i) {
        strncpy(sub_addr.sun_path, sub_paths[i], sizeof(sub_addr.sun_path) - 1);
        int bytes_sent = sendto(pub_sockfd, message, strlen(message), 0, (struct sockaddr *)&sub_addr, sizeof(struct sockaddr_un));
        if (bytes_sent < 0) {
            perror("sendto");
            return -1;
        }
    }
    return 0;
}

// Subscribe to receive a message
int ipc_subscribe(int sub_sockfd, char *buffer, size_t size) {
    int bytes_received = recvfrom(sub_sockfd, buffer, size, 0, NULL, NULL);
    if (bytes_received < 0) {
        perror("recvfrom");
        return -1;
    }
    buffer[bytes_received] = '\0';
    return bytes_received;
}

// Close the socket
void ipc_close(int sockfd) {
    close(sockfd);
}