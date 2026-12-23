#include "file_io.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define INITIAL_CAPACITY 64

char *grow_buffer(char *text, unsigned int *capacity) {
    if (*capacity > UINT_MAX / 2)
        return NULL;

    unsigned int next = *capacity == 0 ? INITIAL_CAPACITY : *capacity * 2;
    char *larger = realloc(text, next);
    if (larger != NULL)
        *capacity = next;
    return larger;
}

char *parse_number(char *text, int *value) {
    char *end;
    errno = 0;
    long long number = strtoll(text, &end, 10);
    if (end == text || errno == ERANGE || number < INT_MIN || number > INT_MAX)
        return NULL;
    if (*end != '\0' && !isspace((unsigned char) *end))
        return NULL;

    *value = (int) number;
    while (isspace((unsigned char) *end))
        end++;
    return end;
}

int parse_sequence(char *line, Queue *q) {
    while (isspace((unsigned char) *line))
        line++;

    while (*line != '\0') {
        int value;
        line = parse_number(line, &value);
        if (line == NULL)
            return 1;
        if (queue_enqueue(q, value) != 0)
            return -1;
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
    unsigned int capacity = 0;
    unsigned int length = 0;
    int status = 0;
    int ch;
    while ((ch = fgetc(fp)) != EOF) {
        if (ch == '\0') {
            status = -1;
            break;
        }
        if (length + 1 >= capacity) {
            char *larger = grow_buffer(line, &capacity);
            if (larger == NULL) {
                status = -1;
                break;
            }
            line = larger;
        }
        line[length++] = (char) ch;
        if (ch == '\n') {
            line[length] = '\0';
            status = parse_sequence(line, &tmp);
            if (status != 0)
                break;
            length = 0;
        }
    }
    if (status == 0 && length > 0) {
        line[length] = '\0';
        status = parse_sequence(line, &tmp);
    }
    free(line);
    if (ferror(fp) || queue_is_empty(&tmp))
        status = -1;
    if (fclose(fp) != 0)
        status = -1;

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
    unsigned int number_space = sizeof(int) * CHAR_BIT + 3;
    unsigned int capacity = 2 * number_space;
    unsigned int length = 0;
    char *row = calloc(capacity, sizeof(char));
    if (row == NULL)
        return NULL;

    while (!queue_is_empty(q)) {
        if (capacity - length < number_space) {
            char *larger = grow_buffer(row, &capacity);
            if (larger == NULL) {
                queue_clear(&tmp);
                free(row);
                return NULL;
            }
            row = larger;
        }
        int value = queue_dequeue(q);
        char separator = queue_is_empty(q) ? '\n' : ' ';
        int written = snprintf(row + length, number_space, "%d%c", value, separator);
        if (written < 0 || queue_enqueue(&tmp, value) != 0) {
            queue_clear(&tmp);
            free(row);
            return NULL;
        }
        length += (unsigned int) written;
    }

    *q = tmp;
    return row;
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
