CC = gcc
CFLAGS = -g -Wall -Wextra -pedantic -std=gnu99 -I/

DEBUG = -g

LDFLAGS = -L/

LDLIBS = -l -pthread

TARGETS = ratsclient ratsserver

.DEFAULT_GOAL := all

.PHONY: all clean

debug: CFLAGS += $(DEBUG)
debug: clean $(TARGETS)

all: $(TARGETS)

ratsclient: ratsclient.c
		$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS) $(LDLIBS)

ratsserver: ratsserver.c
		$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	rm -f $(TARGET)

