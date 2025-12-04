CC=gcc
CFLAGS=-Wall -Wextra -std=gnu11 -g
LDLIBS=-lrt -lpthread

all: traffic_controller

traffic_controller: traffic_controller.c common.h
	$(CC) $(CFLAGS) -o $@ traffic_controller.c $(LDLIBS)

clean:
	rm -f traffic_controller

.PHONY: all clean
