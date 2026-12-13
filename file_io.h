#ifndef SEM1LABA3_FILE_IO_H
#define SEM1LABA3_FILE_IO_H
#include "queue.h"

int file_write_queue(const char *path, Queue *q);
int file_read_queue(char *path, Queue *q);
char *file_make_sorted_path(const char *path);
int file_handle_cli_view(char *path);

#endif
