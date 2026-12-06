#include "file_io.h"
#include "sort.h"
#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOKEN_BUF_SIZE 64

int file_write_queue(const char *path, const Queue *q) {
    if (path == NULL || q == NULL)
        return -1;

    FILE *fp = fopen(path, "w");
    if (fp == NULL)
        return -1;

    int status = 0;
    for (const Node *node = q->head; node != NULL; node = node->next) {
        const char *separator = (node == q->head) ? "" : " ";
        if (fprintf(fp, "%s%lld", separator, node->value) < 0) {
            status = -1;
            break;
        }
    }

    if (status == 0 && fputc('\n', fp) == EOF)
        status = -1;
    if (fclose(fp) != 0)
        status = -1;

    return status;
}

static int parse_and_enqueue_token(const char *token, Queue *q) {
    char *endptr = NULL;
    errno = 0;
    long long val = strtoll(token, &endptr, 10);
    if (errno == ERANGE || endptr == token || *endptr != '\0') {
        return -1;
    }
    return queue_enqueue(q, val);
}

int file_read_queue(const char *path, Queue *q) {
    if (path == NULL || q == NULL)
        return -1;

    FILE *fp = fopen(path, "r");
    if (fp == NULL)
        return -1;

    Queue tmp;
    queue_init(&tmp);

    char token[TOKEN_BUF_SIZE];
    size_t len = 0;
    int ch;

    while ((ch = fgetc(fp)) != EOF) {
        if (isspace((unsigned char) ch)) {
            if (len > 0) {
                token[len] = '\0';
                if (parse_and_enqueue_token(token, &tmp) != 0) {
                    fclose(fp);
                    queue_clear(&tmp);
                    return -1;
                }
                len = 0;
            }
        } else {
            if (ch == '\0' || len + 1 >= TOKEN_BUF_SIZE) {
                fclose(fp);
                queue_clear(&tmp);
                return -1;
            }
            token[len++] = (char) ch;
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        queue_clear(&tmp);
        return -1;
    }

    if (len > 0) {
        token[len] = '\0';
        if (parse_and_enqueue_token(token, &tmp) != 0) {
            fclose(fp);
            queue_clear(&tmp);
            return -1;
        }
    }

    fclose(fp);

    if (queue_is_empty(&tmp)) {
        queue_clear(&tmp);
        return -1;
    }

    queue_clear(q);
    *q = tmp;
    return 0;
}

char *file_make_sorted_path(const char *path) {
    if (path == NULL || *path == '\0')
        return NULL;

    const char suffix[] = ".sorted";
    size_t len = strlen(path);
    if (len > SIZE_MAX - sizeof suffix)
        return NULL;

    char *sorted_path = malloc(len + sizeof suffix);
    if (sorted_path == NULL)
        return NULL;

    memcpy(sorted_path, path, len);
    memcpy(sorted_path + len, suffix, sizeof suffix);
    return sorted_path;
}

static int queues_match(const Queue *first, const Queue *second) {
    if (first->size != second->size)
        return 0;

    const Node *right = second->head;
    for (const Node *left = first->head; left != NULL; left = left->next) {
        if (left->value != right->value)
            return 0;
        right = right->next;
    }
    return 1;
}

static void print_queue_inline(const Queue *q) {
    for (const Node *cur = q->head; cur != NULL; cur = cur->next) {
        printf("%lld", cur->value);
        if (cur->next != NULL) {
            printf(" ");
        }
    }
    printf("\n");
}

int file_handle_cli_view(const char *path) {
    if (path == NULL)
        return -1;

    Queue original;
    queue_init(&original);
    if (file_read_queue(path, &original) != 0) {
        queue_clear(&original);
        return -1;
    }

    Queue sorted;
    queue_init(&sorted);
    if (queue_copy(&original, &sorted) != 0 || quicksort_hoare_queue(&sorted) != 0) {
        queue_clear(&original);
        queue_clear(&sorted);
        return -1;
    }

    Queue saved;
    queue_init(&saved);
    char *paired_path = file_make_sorted_path(path);
    int saved_matches = paired_path != NULL && file_read_queue(paired_path, &saved) == 0 &&
                        queues_match(&saved, &sorted);

    printf("Предыдущий введенный ряд (%s):\n", path);
    print_queue_inline(&original);

    if (saved_matches) {
        printf("\nОтсортированный ряд (%s):\n", paired_path);
        print_queue_inline(&saved);
    } else {
        printf("\nОтсортированный ряд (рассчитан из исходного файла):\n");
        print_queue_inline(&sorted);
    }

    free(paired_path);
    queue_clear(&saved);
    queue_clear(&original);
    queue_clear(&sorted);
    return 0;
}
