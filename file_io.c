#include "file_io.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_CAPACITY 64
#define NUMBER_SPACE sizeof("-2147483648 ")

int parse_number(char *text, char **end, int *value) {
    errno = 0;
    long long parsed = strtoll(text, end, 10);
    if (*end == text || errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
        return 0;
    *value = (int) parsed;
    return 1;
}

int parse_single_number(char *line, int *value) {
    char *end;
    if (!parse_number(line, &end, value))
        return 0;

    while (isspace((unsigned char) *end))
        end++;
    return *end == '\0';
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

char *queue_to_string(Queue *q) {
    Queue tmp = {0};
    size_t capacity = INITIAL_CAPACITY;
    size_t length = 0;
    char *text = calloc(capacity, sizeof(char));
    if (text == NULL)
        return NULL;

    while (!queue_is_empty(q)) {
        int value = queue_dequeue(q);
        if (queue_enqueue(&tmp, value) != 0) {
            queue_clear(&tmp);
            free(text);
            return NULL;
        }

        if (capacity - length < NUMBER_SPACE) {
            char *larger = NULL;
            if (capacity <= SIZE_MAX / 2)
                larger = realloc(text, capacity * 2);
            if (larger == NULL) {
                queue_clear(&tmp);
                free(text);
                return NULL;
            }
            text = larger;
            capacity *= 2;
        }

        char separator = queue_is_empty(q) ? '\n' : ' ';
        int written = snprintf(text + length, capacity - length, "%d%c", value, separator);
        if (written < 0 || (size_t) written >= capacity - length) {
            queue_clear(&tmp);
            free(text);
            return NULL;
        }
        length += (size_t) written;
    }
    *q = tmp;
    return text;
}

int file_write_row(char *path, char *row) {
    FILE *fp = fopen(path, "w");
    if (fp == NULL)
        return -1;

    int result = fputs(row, fp);
    if (fclose(fp) != 0 || result == EOF)
        return -1;
    return 0;
}
