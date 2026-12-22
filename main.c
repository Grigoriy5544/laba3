#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"

#define ROW_FILE "row.txt"
#define SORTED_FILE ROW_FILE ".sorted"

enum {
    MENU_EXIT = 0, MENU_SHOW, MENU_ADD, MENU_DELETE,
    MENU_SELECTION, MENU_HOARE, MENU_BENCHMARK
};

void print_menu(void) {
    puts("\nМеню:");
    printf("%d. Показать очередь\n", MENU_SHOW);
    printf("%d. Добавить в хвост\n", MENU_ADD);
    printf("%d. Удалить из головы\n", MENU_DELETE);
    printf("%d. Сортировать прямым выбором и сохранить\n", MENU_SELECTION);
    printf("%d. Сортировать методом Хоара и сохранить\n", MENU_HOARE);
    printf("%d. Сравнить время сортировок на тестовых файлах\n", MENU_BENCHMARK);
    printf("%d. Завершить сеанс\n", MENU_EXIT);
}

char *read_line(char *prompt) {
    char *line = NULL;
    size_t capacity = 0;
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        long length = getline(&line, &capacity, stdin);
        if (length < 0) {
            free(line);
            return NULL;
        }
        if (memchr(line, '\0', (size_t) length) == NULL)
            return line;
        puts("Недопустимый символ во вводе.");
    }
}

int input_error(void) {
    if (feof(stdin) && !ferror(stdin))
        return 0;
    fputs("Не удалось прочитать строку.\n", stderr);
    return -1;
}

int read_number(char *prompt, int min, int max, int *value) {
    char *line;
    while ((line = read_line(prompt)) != NULL) {
        char *end = parse_number(line, value);
        int valid = end != NULL && *end == '\0';
        free(line);
        if (!valid)
            puts("Введите одно целое число в диапазоне int.");
        else if (*value < min || *value > max)
            printf("Введите целое число от %d до %d.\n", min, max);
        else
            return 1;
    }
    return input_error();
}

int read_sequence(Queue *q) {
    char *line;
    while ((line = read_line("Введите целые числа через пробел: ")) != NULL) {
        int result = parse_sequence(line, q);
        free(line);
        if (result == 0 && !queue_is_empty(q))
            return 1;

        queue_clear(q);
        if (result < 0) {
            fputs("Не удалось добавить число в очередь.\n", stderr);
            return -1;
        }
        puts("Некорректный ряд. Введите целые числа через пробел.");
    }
    return input_error();
}

char *sort_and_save(Queue *q, int choice, char *original) {
    if (file_write_row(ROW_FILE, original) != 0) {
        fprintf(stderr, "Не удалось записать файл %s.\n", ROW_FILE);
        return NULL;
    }

    int result = choice == MENU_HOARE ? quicksort_hoare(q) : selection_sort(q);
    if (result != 0) {
        fputs("Не удалось отсортировать ряд.\n", stderr);
        return NULL;
    }

    char *sorted = queue_to_string(q);
    if (sorted == NULL) {
        fputs("Не удалось подготовить результат.\n", stderr);
        return NULL;
    }
    if (file_write_row(SORTED_FILE, sorted) != 0) {
        fprintf(stderr, "Не удалось записать файл %s.\n", SORTED_FILE);
        free(sorted);
        return NULL;
    }
    return sorted;
}

int main(int argc, char *argv[]) {
    Queue q = {0};

    if (argc == 3 && strcmp(argv[1], "--file") == 0) {
        if (file_read_queue(argv[2], &q) != 0) {
            fprintf(stderr, "Не удалось прочитать ряд из файла '%s'.\n", argv[2]);
            return 1;
        }

        char *original = queue_to_string(&q);
        char *sorted = NULL;
        if (original != NULL && quicksort_hoare(&q) == 0)
            sorted = queue_to_string(&q);
        queue_clear(&q);

        if (sorted == NULL) {
            free(original);
            fputs("Не удалось подготовить результат.\n", stderr);
            return 1;
        }

        printf("Предыдущий введенный ряд (%s):\n%s\n", argv[2], original);
        printf("Отсортированный ряд:\n%s", sorted);
        free(original);
        free(sorted);
        return 0;
    }

    if (argc != 1) {
        fprintf(stderr, "Использование: %s [--file <путь>]\n", argv[0]);
        return 1;
    }

    int repeat = 1;
    while (repeat) {
        int status = read_sequence(&q);
        int choice = MENU_SHOW;
        char *row = NULL;
        char *sorted = NULL;

        while (status == 1 && sorted == NULL) {
            if (row == NULL || choice == MENU_ADD || choice == MENU_DELETE) {
                free(row);
                row = queue_to_string(&q);
            }
            if (row == NULL) {
                fputs("Не удалось подготовить ряд.\n", stderr);
                status = -1;
                break;
            }

            if (choice != MENU_BENCHMARK) {
                if (queue_is_empty(&q))
                    puts("Очередь пуста.");
                else
                    printf("Ряд:\n%s", row);
            }

            print_menu();
            status = read_number("Выберите действие: ", MENU_EXIT, MENU_BENCHMARK, &choice);
            if (status != 1 || choice == MENU_EXIT)
                break;

            switch (choice) {
                case MENU_SHOW:
                    break;
                case MENU_ADD: {
                    int value;
                    status = read_number("Значение элемента: ", INT_MIN, INT_MAX, &value);
                    if (status == 1 && queue_enqueue(&q, value) != 0)
                        fputs("Не удалось добавить элемент.\n", stderr);
                    break;
                }
                case MENU_DELETE:
                    if (!queue_is_empty(&q))
                        printf("С головы удалено: %d\n", queue_dequeue(&q));
                    break;
                case MENU_BENCHMARK:
                    if (benchmark_run_all() == 0)
                        printf("Замеры сохранены в %s.\n", CSV_FILE);
                    else
                        fputs("Не удалось завершить сравнение сортировок.\n", stderr);
                    break;
                case MENU_SELECTION:
                case MENU_HOARE:
                    if (queue_is_empty(&q))
                        break;
                    sorted = sort_and_save(&q, choice, row);
                    if (sorted == NULL)
                        status = -1;
                    break;
            }
        }

        free(row);
        queue_clear(&q);
        if (status != 1)
            return status < 0;
        if (sorted != NULL) {
            printf("Отсортированный ряд:\n%s", sorted);
            printf("Исходный ряд сохранён в %s, результат — в %s.\n", ROW_FILE, SORTED_FILE);
            free(sorted);
        }

        status = read_number("Повторить работу? (1 — да, 0 — нет): ", 0, 1, &repeat);
        if (status != 1)
            return status < 0;
    }
    return 0;
}
