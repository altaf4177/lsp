#ifndef IPC_H
#define IPC_H

#include <stddef.h>  // Include the header for size_t

#define PUB_SUB_SOCKET_PATH "/tmp/pubsub_socket"
#define REGISTRATION_SOCKET_PATH "/tmp/registration_socket"
#define BUFFER_SIZE 256

// Function prototypes
int ipc_publisher_init();
int ipc_registration_init();
int ipc_subscriber_init(const char* sub_path);
int ipc_register_subscriber(int reg_sockfd, const char *sub_path);
int ipc_publish(int pub_sockfd, const char **sub_paths, int num_subs, const char *message);
int ipc_subscribe(int sub_sockfd, char *buffer, size_t size);
void ipc_close(int sockfd);

#endif // IPC_H

