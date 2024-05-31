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
#include <pthread.h>

#define MAX_SUBS 10
#define REGISTRATION_SOCKET_PATH "/tmp/registration_socket"

typedef struct {
    char *sub_paths[MAX_SUBS];
    int num_subs;
    int pub_sockfd;
    int reg_sockfd;
    pthread_mutex_t mutex;
} publisher_data_t;

void *registration_thread_func(void *arg) {
    publisher_data_t *data = (publisher_data_t *)arg;
    char buffer[BUFFER_SIZE];

    while (1) {
        int bytes_received = recvfrom(data->reg_sockfd, buffer, BUFFER_SIZE, 0, NULL, NULL);
        if (bytes_received > 0) {
            buffer[bytes_received] = '\0';
            pthread_mutex_lock(&data->mutex);
            if (data->num_subs < MAX_SUBS) {
                data->sub_paths[data->num_subs] = strdup(buffer);
                data->num_subs++;
                printf("Registered subscriber: %s\n", buffer);
            } else {
                printf("Maximum number of subscribers reached\n");
            }
            pthread_mutex_unlock(&data->mutex);
        }
    }
    return NULL;
}

void *publishing_thread_func(void *arg) {
    publisher_data_t *data = (publisher_data_t *)arg;
    const char *messages[] = {
        "Message 1 from publisher",
        "Message 2 from publisher",
        "Message 3 from publisher"
    };

    for (int i = 0; i < 3; ++i) {
        pthread_mutex_lock(&data->mutex);
        ipc_publish(data->pub_sockfd, (const char **)data->sub_paths, data->num_subs, messages[i]);
        pthread_mutex_unlock(&data->mutex);
        printf("Published: %s\n", messages[i]);
        sleep(1);
    }

    return NULL;
}

int main() {
    publisher_data_t data;
    data.num_subs = 0;
    data.pub_sockfd = ipc_publisher_init();
    data.reg_sockfd = ipc_registration_init();
    if (data.pub_sockfd < 0 || data.reg_sockfd < 0) {
        fprintf(stderr, "Failed to initialize publisher or registration socket\n");
        return 1;
    }
    pthread_mutex_init(&data.mutex, NULL);

    pthread_t registration_thread, publishing_thread;
    pthread_create(&registration_thread, NULL, registration_thread_func, &data);
    pthread_create(&publishing_thread, NULL, publishing_thread_func, &data);

    pthread_join(publishing_thread, NULL);
    pthread_cancel(registration_thread);
    pthread_join(registration_thread, NULL);

    for (int i = 0; i < data.num_subs; ++i) {
        free(data.sub_paths[i]);
    }

    ipc_close(data.pub_sockfd);
    ipc_close(data.reg_sockfd);
    unlink(REGISTRATION_SOCKET_PATH);

    pthread_mutex_destroy(&data.mutex);

    return 0;
}
