#include "file_io.h"
#include "sort.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int parse_number(char *text, char **end, int *value) {
    errno = 0;
    long long parsed = strtoll(text, end, 10);
    if (*end == text || errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
        return 0;
    *value = (int) parsed;
    return 1;
}

int parse_sequence(char *line, Queue *q) {
    while (*line != '\0') {
        if (isspace((unsigned char) *line)) {
            line++;
            continue;
        }

        char *end;
        int value;
        if (!parse_number(line, &end, &value) ||
            (*end != '\0' && !isspace((unsigned char) *end))) {
            return 1;
        }

        if (queue_enqueue(q, value) != 0)
            return -1;
        line = end;
    }

    return 0;
}

int file_read_queue(char *path, Queue *q) {
    if (path == NULL || q == NULL)
        return -1;

    FILE *fp = fopen(path, "r");
    if (fp == NULL)
        return -1;

    Queue tmp = {0};
    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int status = 0;

    while ((length = getline(&line, &capacity, fp)) >= 0) {
        if (memchr(line, '\0', (size_t) length) || parse_sequence(line, &tmp) != 0) {
            status = -1;
            break;
        }
    }
    free(line);
    if (!feof(fp) || ferror(fp) || queue_is_empty(&tmp))
        status = -1;
    fclose(fp);

    if (status != 0) {
        queue_clear(&tmp);
        return -1;
    }
    queue_clear(q);
    *q = tmp;
    return 0;
}

int write_row(FILE *fp, Queue *q) {
    Queue tmp = {0};
    while (!queue_is_empty(q)) {
        int value = queue_dequeue(q);
        if (queue_enqueue(&tmp, value) != 0) {
            queue_clear(&tmp);
            return -1;
        }
        fprintf(fp, "%d", value);
        if (!queue_is_empty(q))
            fputc(' ', fp);
    }
    *q = tmp;
    fputc('\n', fp);
    return ferror(fp) ? -1 : 0;
}

int print_queue_inline(Queue *q) {
    return write_row(stdout, q);
}

int file_write_queue(char *path, Queue *q) {
    if (path == NULL || q == NULL)
        return -1;

    FILE *fp = fopen(path, "w");
    if (fp == NULL)
        return -1;

    int status = write_row(fp, q);
    if (fclose(fp) != 0)
        return -1;
    return status;
}

int file_handle_cli_view(char *path) {
    Queue q = {0};
    if (file_read_queue(path, &q) != 0)
        return -1;

    printf("Предыдущий введенный ряд (%s):\n", path);
    int result = print_queue_inline(&q);
    if (result == 0)
        result = quicksort_hoare(&q);
    if (result == 0) {
        puts("\nОтсортированный ряд:");
        result = print_queue_inline(&q);
    }
    queue_clear(&q);
    return result;
}
