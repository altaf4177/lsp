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

#define SUB_PATH "/tmp/subscriber2_socket"

int main() {
    int sub_sockfd = ipc_subscriber_init(SUB_PATH);
    int reg_sockfd = ipc_publisher_init(); // Using the same function to create a socket
    if (sub_sockfd < 0 || reg_sockfd < 0) {
        fprintf(stderr, "Failed to initialize subscriber or registration socket\n");
        return 1;
    }

    ipc_register_subscriber(reg_sockfd, SUB_PATH);

    char buffer[BUFFER_SIZE];
    for (int i = 0; i < 3; ++i) {
        if (ipc_subscribe(sub_sockfd, buffer, BUFFER_SIZE) > 0) {
            printf("Received: %s\n", buffer);
        } else {
            printf("Failed to receive message\n");
        }
    }

    ipc_close(sub_sockfd);
    ipc_close(reg_sockfd);
    unlink(SUB_PATH);

    return 0;
}