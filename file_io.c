#include "file_io.h"
#include "sort.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOKEN_BUF_SIZE 64

int file_write_queue(char *path, Queue *q) {
    if (path == NULL || q == NULL)
        return -1;

    FILE *fp = fopen(path, "w");
    if (fp == NULL)
        return -1;

    int status = 0;
    for (Node *node = q->head; node != NULL; node = node->next) {
        if (fprintf(fp, "%s%d", node == q->head ? "" : " ", node->value) < 0) {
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

int parse_and_enqueue_token(char *token, Queue *q) {
    char *endptr = NULL;
    errno = 0;
    long long val = strtoll(token, &endptr, 10);
    if (errno == ERANGE || val < INT_MIN || val > INT_MAX || endptr == token || *endptr != '\0') {
        return -1;
    }
    return queue_enqueue(q, (int) val);
}

int file_read_queue(char *path, Queue *q) {
    if (path == NULL || q == NULL)
        return -1;

    FILE *fp = fopen(path, "r");
    if (fp == NULL)
        return -1;

    Queue tmp;
    queue_init(&tmp);

    char token[TOKEN_BUF_SIZE];
    int len = 0;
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

char *file_make_sorted_path(char *path) {
    if (path == NULL || *path == '\0')
        return NULL;

    char suffix[] = ".sorted";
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

int queues_match(Queue *first, Queue *second) {
    Node *left = first->head;
    Node *right = second->head;
    while (left != NULL && right != NULL) {
        if (left->value != right->value)
            return 0;
        left = left->next;
        right = right->next;
    }
    return left == NULL && right == NULL;
}

void print_queue_inline(Queue *q) {
    for (Node *cur = q->head; cur != NULL; cur = cur->next) {
        printf("%d", cur->value);
        if (cur->next != NULL) {
            printf(" ");
        }
    }
    printf("\n");
}

int file_handle_cli_view(char *path) {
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
