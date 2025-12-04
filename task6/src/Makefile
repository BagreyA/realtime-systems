CC = gcc
CFLAGS = -O2 -Wall

all: jitter_benchmark

jitter_benchmark: jitter_benchmark.c
	$(CC) $(CFLAGS) -o jitter_benchmark jitter_benchmark.c -lm

clean:
	rm -f jitter_benchmark
