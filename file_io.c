#include "file_io.h"
#include "sort.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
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

int parse_sequence(char *line, Queue *q, int *count) {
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

        if (*count == INT_MAX || queue_enqueue(q, value) != 0)
            return -1;
        (*count)++;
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
    int count = 0;
    int status = 0;

    while ((length = getline(&line, &capacity, fp)) >= 0) {
        if (memchr(line, '\0', (size_t) length) || parse_sequence(line, &tmp, &count) != 0) {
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
    return count;
}

int write_row(FILE *fp, Queue *q, int count, int numbered) {
    for (int i = 0; i < count; i++) {
        if (queue_is_empty(q))
            return -1;
        int value = queue_dequeue(q);
        if (queue_enqueue(q, value) != 0)
            return -1;

        if (numbered)
            fprintf(fp, "%d. %d\n", i + 1, value);
        else
            fprintf(fp, "%s%d", i == 0 ? "" : " ", value);
    }
    if (!numbered)
        fputc('\n', fp);
    return ferror(fp) ? -1 : 0;
}

int print_queue_inline(Queue *q, int count) {
    return write_row(stdout, q, count, 0);
}

int print_queue_numbered(Queue *q, int count) {
    if (queue_is_empty(q)) {
        puts("Очередь пуста.");
        return 0;
    }
    return write_row(stdout, q, count, 1);
}

int file_write_queue(char *path, Queue *q, int count) {
    if (path == NULL || q == NULL)
        return -1;

    FILE *fp = fopen(path, "w");
    if (fp == NULL)
        return -1;

    int status = write_row(fp, q, count, 0);
    if (fclose(fp) != 0)
        return -1;
    return status;
}

char *file_make_sorted_path(char *path) {
    if (path == NULL || *path == '\0')
        return NULL;

    char suffix[] = ".sorted";
    size_t len = strlen(path);
    if (len > SIZE_MAX - sizeof suffix)
        return NULL;

    char *sorted_path = calloc(len + sizeof suffix, sizeof(char));
    if (sorted_path == NULL)
        return NULL;

    strcpy(sorted_path, path);
    strcat(sorted_path, suffix);
    return sorted_path;
}

int file_handle_cli_view(char *path) {
    Queue q = {0};
    int count = file_read_queue(path, &q);
    if (count < 0)
        return -1;

    printf("Предыдущий введенный ряд (%s):\n", path);
    int result = print_queue_inline(&q, count);
    if (result == 0)
        result = quicksort_hoare(&q, count);
    if (result == 0) {
        puts("\nОтсортированный ряд:");
        result = print_queue_inline(&q, count);
    }
    queue_clear(&q);
    return result;
}
