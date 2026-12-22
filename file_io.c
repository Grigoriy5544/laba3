#include "file_io.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    size_t capacity = 0;
    long length;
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
    size_t number_space = sizeof(int) * CHAR_BIT + 3;
    size_t capacity = 2 * number_space;
    size_t length = 0;
    char *text = calloc(capacity, sizeof(char));
    if (text == NULL)
        return NULL;

    while (!queue_is_empty(q)) {
        if (capacity - length < number_space) {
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

        int value = queue_dequeue(q);
        char separator = queue_is_empty(q) ? '\n' : ' ';
        int written = snprintf(text + length, number_space, "%d%c", value, separator);
        if (written < 0 || queue_enqueue(&tmp, value) != 0) {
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
