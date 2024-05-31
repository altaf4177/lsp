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
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>

#define MAX_SUBS 10
#define REGISTRATION_TIMEOUT 5  // Registration timeout in seconds

int main() {
    int pub_sockfd = ipc_publisher_init();
    int reg_sockfd = ipc_registration_init();
    if (pub_sockfd < 0 || reg_sockfd < 0) {
        fprintf(stderr, "Failed to initialize publisher or registration socket\n");
        return 1;
    }

    char *sub_paths[MAX_SUBS];
    int num_subs = 0;

    fd_set read_fds;
    struct timeval timeout;
    timeout.tv_sec = REGISTRATION_TIMEOUT;
    timeout.tv_usec = 0;

    // Receive subscriber registrations
    char buffer[BUFFER_SIZE];
    while (num_subs < MAX_SUBS) {
        FD_ZERO(&read_fds);
        FD_SET(reg_sockfd, &read_fds);

        int ret = select(reg_sockfd + 1, &read_fds, NULL, NULL, &timeout);
        if (ret > 0 && FD_ISSET(reg_sockfd, &read_fds)) {
            int bytes_received = recvfrom(reg_sockfd, buffer, BUFFER_SIZE, 0, NULL, NULL);
            if (bytes_received > 0) {
                buffer[bytes_received] = '\0';
                sub_paths[num_subs] = strdup(buffer);
                num_subs++;
                printf("Registered subscriber: %s\n", buffer);
            }
        } else {
            break;  // Timeout or no more registrations
        }
    }

    const char *messages[] = {
        "Message 1 from publisher",
        "Message 2 from publisher",
        "Message 3 from publisher"
    };

    for (int i = 0; i < 3; ++i) {
        ipc_publish(pub_sockfd, (const char **)sub_paths, num_subs, messages[i]);
        printf("Published: %s\n", messages[i]);
        sleep(1);
    }

    for (int i = 0; i < num_subs; ++i) {
        free(sub_paths[i]);
    }

    ipc_close(pub_sockfd);
    ipc_close(reg_sockfd);
    unlink(REGISTRATION_SOCKET_PATH);

    return 0;
}
