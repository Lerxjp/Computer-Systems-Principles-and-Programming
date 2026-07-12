CC = gcc
CFLAGS = -g -Wall -Wextra -pedantic -std=gnu99 -I/included libraries

DEBUG = -g

LDFLAGS = -L/library flags

LDLIBS = -llibrary

TARGET = cshell

.DEFAULT_GOAL := $(TARGET)

.PHONY: all debug clean

all: $(TARGET)

$(TARGET): cshell.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	rm -f $(TARGET) 
