# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -g

# Target files
TARGETS = publisher subscriber subscriber2

# Object files
OBJS = ipc.o

# Default target
all: $(TARGETS)

# Build the IPC library object
ipc.o: ipc.c ipc.h
	$(CC) $(CFLAGS) -c ipc.c -o ipc.o

# Build the publisher program
publisher: publisher.c ipc.o
	$(CC) $(CFLAGS) publisher.c ipc.o -o publisher

# Build the subscriber program
subscriber: subscriber1.c ipc.o
	$(CC) $(CFLAGS) subscriber1.c ipc.o -o subscriber

# Build the second subscriber program
subscriber2: subscriber2.c ipc.o
	$(CC) $(CFLAGS) subscriber2.c ipc.o -o subscriber2

# Clean up the build files
clean:
	rm -f $(TARGETS) $(OBJS) /tmp/subscriber1_socket /tmp/subscriber2_socket /tmp/pubsub_socket /tmp/registration_socket

# PHONY targets
.PHONY: all clean

