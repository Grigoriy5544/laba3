#ifndef SEM1LABA3_FILE_IO_H
#define SEM1LABA3_FILE_IO_H
#include "queue.h"

char *grow_buffer(char *text, unsigned int *capacity);
char *parse_number(char *text, int *value);
int parse_sequence(char *line, Queue *q);
char *queue_to_string(Queue *q);
int file_write_row(char *path, char *row);
int file_read_queue(char *path, Queue *q);

#endif
