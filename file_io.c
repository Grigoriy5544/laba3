#include "file_io.h"
#include "sort.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TOKEN_BUF_SIZE 64
#define PATH_BUF_SIZE 512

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
            if (len + 1 >= TOKEN_BUF_SIZE) {
                fclose(fp);
                queue_clear(&tmp);
                return -1;
            }
            token[len++] = (char) ch;
        }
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

static int build_paired_sorted_path(const char *orig_path, char *out_buf, size_t buf_size) {
    const char *slash = strrchr(orig_path, '/');
    const char *base = (slash != NULL) ? slash + 1 : orig_path;
    const char *paired_name = NULL;

    if (strcmp(base, "original.txt") == 0)
        paired_name = "sorted.txt";
    else if (strcmp(base, "input.txt") == 0)
        paired_name = "output.txt";
    else
        return 0;

    size_t dir_len = (size_t) (base - orig_path);
    if (dir_len + strlen(paired_name) + 1 > buf_size)
        return 0;

    memcpy(out_buf, orig_path, dir_len);
    strcpy(out_buf + dir_len, paired_name);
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

    char paired_path[PATH_BUF_SIZE];
    int loaded_from_pair = 0;

    if (build_paired_sorted_path(path, paired_path, sizeof(paired_path))) {
        if (file_read_queue(paired_path, &sorted) == 0 && sorted.size == original.size)
            loaded_from_pair = 1;
        else
            queue_clear(&sorted);
    }

    if (!loaded_from_pair) {
        if (queue_copy(&original, &sorted) != 0 || selection_sort_queue(&sorted) != 0) {
            queue_clear(&original);
            queue_clear(&sorted);
            return -1;
        }
    }

    printf("Предыдущий введенный ряд (%s):\n", path);
    print_queue_inline(&original);

    if (loaded_from_pair)
        printf("\nОтсортированный ряд (%s):\n", paired_path);
    else
        printf("\nОтсортированный ряд (сортировка прямым выбором):\n");

    print_queue_inline(&sorted);

    queue_clear(&original);
    queue_clear(&sorted);
    return 0;
}
