#include "ui.h"
#include "queue.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

static int parse_sequence(char *line, Queue *q) {
    while (*line != '\0') {
        if (isspace((unsigned char) *line)) {
            line++;
            continue;
        }

        char *end;
        errno = 0;
        long long value = strtoll(line, &end, 10);
        if (end == line || errno == ERANGE ||
            (*end != '\0' && !isspace((unsigned char) *end))) {
            return 1;
        }

        if (queue_enqueue(q, value) != 0)
            return -1;
        line = end;
    }

    return queue_is_empty(q) ? 1 : 0;
}

static void print_queue_inline(Queue *q) {
    for (Node *node = q->head; node != NULL; node = node->next) {
        printf("%s%lld", node == q->head ? "" : " ", node->value);
    }
    putchar('\n');
}

static void print_queue_numbered(Queue *q) {
    size_t number = 1;
    for (Node *node = q->head; node != NULL; node = node->next) {
        printf("%zu. %lld\n", number, node->value);
        number++;
    }
}

int ui_run_interactive(void) {
    Queue q;
    queue_init(&q);

    char *line = NULL;
    size_t capacity = 0;
    int result = 0;

    while (1) {
        printf("Введите целые числа через пробел: ");
        fflush(stdout);

        ssize_t length = getline(&line, &capacity, stdin);
        if (length < 0) {
            if (!feof(stdin) || ferror(stdin)) {
                fprintf(stderr, "Не удалось прочитать строку.\n");
                result = 1;
            }
            break;
        }

        int status = 1;
        if (memchr(line, '\0', (size_t) length) == NULL)
            status = parse_sequence(line, &q);

        if (status == 0) {
            puts("Ряд:");
            print_queue_inline(&q);
            puts("Элементы по номерам:");
            print_queue_numbered(&q);
            break;
        }

        queue_clear(&q);
        if (status == -1) {
            fprintf(stderr, "Не удалось добавить число в очередь.\n");
            result = 1;
            break;
        }
        puts("Некорректный ряд. Введите целые числа через пробел.");
    }

    free(line);
    queue_clear(&q);
    return result;
}
