#include "ui.h"
#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

int read_line(const char *prompt, char **line, size_t *capacity) {
    fputs(prompt, stdout);
    fflush(stdout);

    ssize_t length = getline(line, capacity, stdin);
    if (length < 0) {
        if (feof(stdin) && !ferror(stdin))
            return 0;
        fputs("Не удалось прочитать строку.\n", stderr);
        return -1;
    }

    if (memchr(*line, '\0', (size_t) length) != NULL)
        (*line)[0] = '\0';
    return 1;
}

int parse_number(char *text, char **end, long long *value) {
    errno = 0;
    *value = strtoll(text, end, 10);
    return *end != text && errno != ERANGE;
}

int parse_sequence(char *line, Queue *q) {
    while (*line != '\0') {
        if (isspace((unsigned char) *line)) {
            line++;
            continue;
        }

        char *end;
        long long value;
        if (!parse_number(line, &end, &value) ||
            (*end != '\0' && !isspace((unsigned char) *end))) {
            return 1;
        }

        if (queue_enqueue(q, value) != 0)
            return -1;
        line = end;
    }

    return queue_is_empty(q) ? 1 : 0;
}

int read_sequence(Queue *q) {
    char *line = NULL;
    size_t capacity = 0;
    int result;

    while ((result = read_line("Введите целые числа через пробел: ", &line, &capacity)) == 1) {
        int status = parse_sequence(line, q);
        if (status == 0)
            break;

        queue_clear(q);
        if (status == -1) {
            fputs("Не удалось добавить число в очередь.\n", stderr);
            result = -1;
            break;
        }
        puts("Некорректный ряд. Введите целые числа через пробел.");
    }

    free(line);
    return result;
}

int read_number(const char *prompt, long long min, long long max, long long *value) {
    char *line = NULL;
    size_t capacity = 0;
    int result;

    while ((result = read_line(prompt, &line, &capacity)) == 1) {
        char *end;
        if (parse_number(line, &end, value)) {
            while (isspace((unsigned char) *end))
                end++;
            if (*end == '\0' && *value >= min && *value <= max)
                break;
        }

        if (min == LLONG_MIN && max == LLONG_MAX)
            puts("Введите одно целое число в диапазоне long long.");
        else
            printf("Введите целое число от %lld до %lld.\n", min, max);
    }

    free(line);
    return result;
}

void print_queue_inline(Queue *q) {
    for (Node *node = q->head; node != NULL; node = node->next) {
        printf("%s%lld", node == q->head ? "" : " ", node->value);
    }
    putchar('\n');
}

void print_queue_numbered(Queue *q) {
    if (queue_is_empty(q)) {
        puts("Очередь пуста.");
        return;
    }

    size_t number = 1;
    for (Node *node = q->head; node != NULL; node = node->next) {
        printf("%zu. %lld\n", number, node->value);
        number++;
    }
}

int update_queue(Queue *q, long long choice) {
    size_t positions = q->size;
    if (choice == 2)
        positions++;
    if (positions == 0) {
        puts("Очередь пуста.");
        return 1;
    }

    long long position;
    int result = read_number("Номер элемента: ", 1, (long long) positions, &position);
    if (result != 1)
        return result;

    size_t index = (size_t) (position - 1);
    if (choice == 3) {
        if (queue_remove_at(q, index, NULL) != 0)
            fputs("Не удалось удалить элемент.\n", stderr);
        else
            print_queue_numbered(q);
        return 1;
    }

    long long value;
    result = read_number("Значение элемента: ", LLONG_MIN, LLONG_MAX, &value);
    if (result != 1)
        return result;

    if (choice == 2)
        result = queue_insert_at(q, index, value);
    else
        result = queue_edit_at(q, index, value);

    if (result != 0)
        fputs("Не удалось изменить очередь.\n", stderr);
    else
        print_queue_numbered(q);
    return 1;
}

int sort_and_save(Queue *q, int use_hoare) {
    if (queue_is_empty(q)) {
        puts("Очередь пуста.");
        return -1;
    }

    char *path = file_make_sorted_path("row.txt");
    if (path == NULL) {
        fputs("Не удалось подготовить имя файла результата.\n", stderr);
        return -1;
    }

    Queue sorted;
    queue_init(&sorted);
    int result = -1;

    if (queue_copy(q, &sorted) != 0) {
        fputs("Не удалось скопировать очередь.\n", stderr);
    } else if (file_write_queue("row.txt", q) != 0) {
        fputs("Не удалось записать файл row.txt.\n", stderr);
    } else if ((use_hoare ? quicksort_hoare_queue(&sorted) : selection_sort_queue(&sorted)) != 0) {
        fputs("Не удалось отсортировать очередь.\n", stderr);
    } else if (file_write_queue(path, &sorted) != 0) {
        fprintf(stderr, "Не удалось записать файл %s.\n", path);
    } else {
        puts("Отсортированный ряд:");
        print_queue_inline(&sorted);
        printf("Исходный ряд сохранён в row.txt, результат — в %s.\n", path);
        result = 0;
    }

    queue_clear(&sorted);
    free(path);
    return result;
}

int run_menu(Queue *q) {
    while (1) {
        puts("\nМеню:\n"
             "1. Показать очередь\n"
             "2. Вставить элемент\n"
             "3. Удалить элемент\n"
             "4. Изменить элемент\n"
             "5. Сортировать прямым выбором и сохранить\n"
             "6. Сортировать методом Хоара и сохранить\n"
             "7. Сравнить время сортировок на тестовых файлах\n"
             "0. Завершить сеанс");

        long long choice;
        int result = read_number("Выберите действие: ", 0, 7, &choice);
        if (result != 1)
            return result;

        switch (choice) {
            case 0:
                return 1;
            case 1:
                if (!queue_is_empty(q)) {
                    puts("Ряд:");
                    print_queue_inline(q);
                    puts("Элементы по номерам:");
                }
                print_queue_numbered(q);
                break;
            case 2:
            case 3:
            case 4:
                result = update_queue(q, choice);
                if (result != 1)
                    return result;
                break;
            case 5:
            case 6:
                if (sort_and_save(q, choice == 6) == 0)
                    return 1;
                break;
            case 7:
                puts("Сравнение может занять несколько секунд.");
                fflush(stdout);
                if (benchmark_run_all() != 0)
                    fputs("Не удалось завершить сравнение сортировок.\n", stderr);
                break;
        }
    }
}

int ui_run_interactive(void) {
    while (1) {
        Queue q;
        queue_init(&q);

        int result = read_sequence(&q);
        if (result == 1) {
            puts("Ряд:");
            print_queue_inline(&q);
            puts("Элементы по номерам:");
            print_queue_numbered(&q);
            result = run_menu(&q);
        }
        queue_clear(&q);

        if (result != 1)
            return result < 0;

        long long repeat;
        result = read_number("Повторить работу? (1 — да, 0 — нет): ", 0, 1, &repeat);
        if (result != 1 || repeat == 0)
            return result < 0;
    }
}
