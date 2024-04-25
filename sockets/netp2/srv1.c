#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>

int main(int argc, char *argv[]) {
    struct sockaddr_in servaddr;
    fd_set readset, testset;
    int listensock, newsock;
    char buffer[256];  // Increased buffer size for better data handling
    int result, nread;
    int x;

    listensock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listensock < 0) {
        perror("Error creating socket");
        return 1;
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(8000);
    servaddr.sin_addr.s_addr = INADDR_ANY;

    result = bind(listensock, (struct sockaddr *) &servaddr, sizeof(servaddr));
    if (result < 0) {
        perror("Error binding socket");
        close(listensock);
        return 1;
    }

    result = listen(listensock, 5);
    if (result < 0) {
        perror("Error listening on socket");
        close(listensock);
        return 1;
    }

    FD_ZERO(&readset);
    FD_SET(listensock, &readset);

    while (1) {
        testset = readset;
        result = select(FD_SETSIZE, &testset, NULL, NULL, NULL);
        if (result < 0) {
            perror("Error with select");
            close(listensock);
            return 1;
        }

        for (x = 0; x < FD_SETSIZE; x++) {
            if (FD_ISSET(x, &testset)) {
                if (x == listensock) {
                    newsock = accept(listensock, NULL, NULL);
                    if (newsock < 0) {
                        perror("Error accepting new connection");
                    } else {
                        FD_SET(newsock, &readset);
                        printf("New client connected on descriptor #%i\n", newsock);
                    }
                } else {
                    nread = read(x, buffer, sizeof(buffer) - 1);
                    if (nread <= 0) {
                        close(x);
                        FD_CLR(x, &readset);
                        printf("Client on descriptor #%i disconnected\n", x);
                    } else {
                        buffer[nread] = '\0';
                        printf("Received from %d: %s\n", x, buffer);
                        write(x, buffer, nread);
                    }
                }
            }
        }
    }
}

