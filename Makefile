OBJS = main.o queue.o sort.o file_io.o benchmark.o
TARGET = ./laba3

.PHONY: all run

all: laba3

laba3: $(OBJS)
	clang -o laba3 $(OBJS)

main.o: main.c benchmark.h file_io.h queue.h sort.h
	clang -c main.c -o main.o

queue.o: queue.c queue.h
	clang -c queue.c -o queue.o

sort.o: sort.c sort.h queue.h
	clang -c sort.c -o sort.o

file_io.o: file_io.c file_io.h queue.h
	clang -c file_io.c -o file_io.o

benchmark.o: benchmark.c benchmark.h file_io.h sort.h queue.h
	clang -c benchmark.c -o benchmark.o