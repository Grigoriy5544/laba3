#ifndef SEM1LABA3_FILE_IO_H
#define SEM1LABA3_FILE_IO_H
#include "queue.h"

int parse_number(char *text, char **end, int *value);
int parse_sequence(char *line, Queue *q, int *count);
int print_queue_inline(Queue *q, int count);
int print_queue_numbered(Queue *q, int count);
int file_write_queue(char *path, Queue *q, int count);
int file_read_queue(char *path, Queue *q);
char *file_make_sorted_path(char *path);
int file_handle_cli_view(char *path);

#endif
