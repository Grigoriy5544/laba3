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
    MENU_SELECTION, MENU_HOARE, MENU_BENCHMARK, MENU_SET_AT
};

int main(int argc, char *argv[]) {
    Queue q = {0};

    if (argc > 1) {
        if (strcmp(argv[1], "--file") != 0) {
            fprintf(stderr, "Неожиданный аргумент '%s'. Запуск: %s [--file <путь>]\n",
                    argv[1], argv[0]);
            return 1;
        }
        if (argc < 3 || argv[2][0] == '\0') {
            fputs("После --file укажите путь к файлу.\n", stderr);
            return 1;
        }
        if (argv[2][0] == '-') {
            fprintf(stderr, "Вместо пути указан флаг '%s'. Если это имя файла, добавьте ./ перед ним.\n",
                    argv[2]);
            return 1;
        }
        if (argc > 3) {
            fprintf(stderr, "Лишний аргумент '%s'. После --file нужен один путь.\n"
                            "Путь с пробелами заключите в кавычки.\n", argv[3]);
            return 1;
        }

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

    enum { INPUT_ROW, INPUT_MENU, INPUT_VALUE, INPUT_SET_AT, INPUT_REPEAT } step = INPUT_ROW;
    char *line = NULL;
    unsigned int capacity = 0;
    char *row = NULL;
    int error = 0;

    while (1) {
        switch (step) {
            case INPUT_ROW:
                printf("Введите целые числа через пробел: ");
                break;
            case INPUT_MENU:
                printf("Выберите действие: ");
                break;
            case INPUT_VALUE:
                printf("Значение элемента: ");
                break;
            case INPUT_SET_AT:
                printf("Введите индекс от 0 и новое значение через пробел: ");
                break;
            case INPUT_REPEAT:
                printf("Повторить работу? (1 — да, 0 — нет): ");
                break;
        }
        fflush(stdout);

        unsigned int length = 0;
        int ch;
        while ((ch = getchar()) != EOF) {
            if (length + 1 >= capacity) {
                char *larger = grow_buffer(line, &capacity);
                if (larger == NULL) {
                    error = 1;
                    break;
                }
                line = larger;
            }
            line[length++] = (char) ch;
            if (ch == '\n')
                break;
        }
        if (error || ferror(stdin)) {
            fputs("Не удалось прочитать строку.\n", stderr);
            error = 1;
            break;
        }
        if (length == 0)
            break;
        line[length] = '\0';
        if (memchr(line, '\0', length) != NULL) {
            puts("Недопустимый символ во вводе.");
            continue;
        }

        int choice = MENU_SHOW;
        int changed = 0;
        if (step == INPUT_ROW) {
            int result = parse_sequence(line, &q);
            if (result < 0) {
                fputs("Не удалось добавить число в очередь.\n", stderr);
                error = 1;
                break;
            }
            if (result != 0 || queue_is_empty(&q)) {
                queue_clear(&q);
                puts("Некорректный ряд. Введите целые числа через пробел.");
                continue;
            }
            changed = 1;
        } else if (step == INPUT_SET_AT) {
            int index, value;
            char *end = parse_number(line, &index);
            if (end != NULL)
                end = parse_number(end, &value);
            if (end == NULL || *end != '\0') {
                puts("Введите два целых числа в диапазоне int.");
                continue;
            }
            if (queue_set_at(&q, index, value) != 0) {
                puts("Индекс вне границ очереди.");
                continue;
            }
            changed = 1;
        } else {
            int number;
            char *end = parse_number(line, &number);
            if (end == NULL || *end != '\0') {
                puts("Введите одно целое число в диапазоне int.");
                continue;
            }
            if (step == INPUT_REPEAT) {
                if (number == 0)
                    break;
                if (number == 1)
                    step = INPUT_ROW;
                else
                    puts("Введите целое число от 0 до 1.");
                continue;
            }
            if (step == INPUT_VALUE) {
                if (queue_enqueue(&q, number) != 0)
                    fputs("Не удалось добавить элемент.\n", stderr);
                else
                    changed = 1;
            } else {
                choice = number;
            }
        }

        switch (choice) {
            case MENU_EXIT:
                step = INPUT_REPEAT;
                break;
            case MENU_SHOW:
                break;
            case MENU_ADD:
                step = INPUT_VALUE;
                continue;
            case MENU_DELETE:
                if (!queue_is_empty(&q)) {
                    printf("С головы удалено: %d\n", queue_dequeue(&q));
                    changed = 1;
                }
                break;
            case MENU_SELECTION:
            case MENU_HOARE: {
                if (queue_is_empty(&q))
                    break;
                if (file_write_row(ROW_FILE, row) != 0) {
                    fprintf(stderr, "Не удалось записать файл %s.\n", ROW_FILE);
                    error = 1;
                    break;
                }
                int result = choice == MENU_HOARE ? quicksort_hoare(&q) : selection_sort(&q);
                if (result != 0) {
                    fputs("Не удалось отсортировать ряд.\n", stderr);
                    error = 1;
                    break;
                }
                changed = 1;
                step = INPUT_REPEAT;
                break;
            }
            case MENU_BENCHMARK:
                if (benchmark_run_all() == 0)
                    printf("Замеры сохранены в %s.\n", CSV_FILE);
                else
                    fputs("Не удалось завершить сравнение сортировок.\n", stderr);
                break;
            case MENU_SET_AT:
                if (!queue_is_empty(&q)) {
                    step = INPUT_SET_AT;
                    continue;
                }
                break;
            default:
                printf("Введите целое число от %d до %d.\n", MENU_EXIT, MENU_SET_AT);
                continue;
        }

        if (error)
            break;
        if (changed) {
            free(row);
            row = queue_to_string(&q);
            if (row == NULL) {
                fputs("Не удалось подготовить ряд.\n", stderr);
                error = 1;
                break;
            }
        }
        if (step == INPUT_REPEAT) {
            if (choice != MENU_EXIT) {
                if (file_write_row(SORTED_FILE, row) != 0) {
                    fprintf(stderr, "Не удалось записать файл %s.\n", SORTED_FILE);
                    error = 1;
                    break;
                }
                printf("Отсортированный ряд:\n%s", row);
                printf("Исходный ряд сохранён в %s, результат — в %s.\n", ROW_FILE, SORTED_FILE);
            }
            queue_clear(&q);
            free(row);
            row = NULL;
            continue;
        }
        if (choice != MENU_BENCHMARK) {
            if (queue_is_empty(&q))
                puts("Очередь пуста.");
            else
                printf("Ряд:\n%s", row);
        }

        puts("\nМеню:");
        printf("%d. Показать очередь\n", MENU_SHOW);
        printf("%d. Добавить в хвост\n", MENU_ADD);
        printf("%d. Удалить из головы\n", MENU_DELETE);
        printf("%d. Сортировать прямым выбором и сохранить\n", MENU_SELECTION);
        printf("%d. Сортировать методом Хоара и сохранить\n", MENU_HOARE);
        printf("%d. Сравнить время сортировок на тестовых файлах\n", MENU_BENCHMARK);
        printf("%d. Изменить элемент по индексу (операция вне FIFO)\n", MENU_SET_AT);
        printf("%d. Завершить сеанс\n", MENU_EXIT);
        step = INPUT_MENU;
    }

    free(line);
    free(row);
    queue_clear(&q);
    return error;
}
