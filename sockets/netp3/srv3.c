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
#include <sys/socket.h>
#include <sys/types.h>
#include <string.h>
#include <netinet/in.h>

int main()
{
	int sockfd, retval, n, x;
	int nchildren = 10;
	pid_t pid;
	socklen_t clilen;
	struct sockaddr_in cliaddr, servaddr;
	char buf[10000];
	short cliport;
	char clihost[20];

	sockfd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sockfd < 0) {
		perror("sock:");
		exit(1);
	}
	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	servaddr.sin_port = htons(8000);

	retval = bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr));
	if (retval < 0) {
		perror("bind:");
		exit(2);
	}
	printf(" socket bound to port 8000\n");
	clilen = sizeof(struct sockaddr_in);
	for (x = 0; x < nchildren; x++) {
		if ((pid = fork()) == 0) {

			while (1) {
				printf(" before recvfrom\n");
				n = recvfrom(sockfd, buf, 10000, 0,
					     (struct sockaddr *)&cliaddr,
					     &clilen);
				printf(" rec'd %d bytes\n", n);
				buf[n] = '\0';
				printf(" msg from client = %s\n", buf);
				// return back the msg to client
				sendto(sockfd, buf, strlen(buf), 0,
				       (struct sockaddr *)&cliaddr, clilen);
			}
		}

		wait(NULL);
	}
}