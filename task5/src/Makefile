CC = gcc
CFLAGS = -O2 -Wall

all: task1 task2 task3

task1: task1_pagefaults.c
	$(CC) $(CFLAGS) task1_pagefaults.c -o task1

task2: task2_mlockall.c
	$(CC) $(CFLAGS) task2_mlockall.c -o task2

task3: task3_benchmark.c mempool.c
	$(CC) $(CFLAGS) task3_benchmark.c mempool.c -o task3

clean:
	rm -f task1 task2 task3
