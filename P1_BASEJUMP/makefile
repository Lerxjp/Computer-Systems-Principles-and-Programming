CC = gcc

#Define CFLAGS for compilation here
CFLAGS = -Wall -pedantic -std=gnu99 -Wextra -I/[location for the required included libraries]
DEBUG = -g

#Define LDFLAGS and libraries
LDFLAGS = -L/[Libraries]
LDLIBS = -l[Librariy folder] -ltinyexpr -lm

#Set the default target
.DEFAULT_GOAL: basejump

#Specify which targets do not generate output files
.PHONY: debug clean

#Debug target(adds - g)
debug: CFLAGS += $(DEBUG)
debug: basejump

#Object file for basejump
basejump.o: basejump.c
#Compile source to object file
	$(CC) $(CFLAGS) -c $^ -o $@

#Define final executable target
basejump: basejump.o
#Link object file into executable
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS) $(LDLIBS)

#Define clean
clean:
	rm -f basejump *.o
