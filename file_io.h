#ifndef SEM1LABA3_FILE_IO_H
#define SEM1LABA3_FILE_IO_H
#include <stdio.h>
#include "queue.h"

int read_line(FILE *stream, char **line);
char *parse_number(char *text, int *value);
int parse_sequence(char *line, Queue *q);
char *queue_to_string(Queue *q);
int file_read_queue(char *path, Queue *q);

#endif
