CC = clang
OBJS = main.o queue.o sort.o file_io.o benchmark.o ui.o

.PHONY: all clean

all: laba3

laba3: $(OBJS)
	$(CC) -o laba3 $(OBJS)

main.o: main.c file_io.h queue.h ui.h
	$(CC) -c main.c -o main.o

queue.o: queue.c queue.h
	$(CC) -c queue.c -o queue.o

sort.o: sort.c sort.h queue.h
	$(CC) -c sort.c -o sort.o

file_io.o: file_io.c file_io.h sort.h queue.h
	$(CC) -c file_io.c -o file_io.o

benchmark.o: benchmark.c benchmark.h file_io.h sort.h queue.h
	$(CC) -c benchmark.c -o benchmark.o

ui.o: ui.c ui.h benchmark.h file_io.h queue.h sort.h
	$(CC) -c ui.c -o ui.o

clean:
	rm -f laba3 $(OBJS)
