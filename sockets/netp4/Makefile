# Makefile for compiling for host and cross-compiling for QEMU ARM target

# Compiler setup
CC := gcc
CFLAGS := -Wall -O2

# Cross compiler setup
CROSS_COMPILE ?= arm-linux-
CC_ARM := $(CROSS_COMPILE)gcc
CFLAGS_ARM := $(CFLAGS)

# Source files
SOURCES := $(wildcard *.c)
OBJECTS := $(SOURCES:.c=.o)
OBJECTS_ARM := $(SOURCES:.c=_arm.o)

# Output binaries
BINARIES := $(SOURCES:.c=)
BINARIES_ARM := $(SOURCES:.c=_arm)

# Default target
all: host arm

# Host compilation
host: $(BINARIES)

$(BINARIES): %: %.c
	$(CC) $(CFLAGS) $< -o $@

# ARM compilation
arm: $(BINARIES_ARM)

$(BINARIES_ARM): %_arm: %.c
	$(CC_ARM) $(CFLAGS_ARM) $< -o $@

# Clean target
clean:
	rm -f $(BINARIES) $(BINARIES_ARM) $(OBJECTS) $(OBJECTS_ARM)

.PHONY: all host arm clean

