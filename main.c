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
    MENU_EXIT = 0,
    MENU_SHOW,
    MENU_ADD,
    MENU_DELETE,
    MENU_SELECTION,
    MENU_HOARE,
    MENU_BENCHMARK
};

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

        printf("Предыдущий введенный ряд (%s):\n%s", argv[2], original);
        printf("\nОтсортированный ряд:\n%s", sorted);
        free(original);
        free(sorted);
        return 0;
    }

    if (argc != 1) {
        fprintf(stderr, "Использование: %s [--file <путь>]\n", argv[0]);
        return 1;
    }

    enum { INPUT_ROW, INPUT_MENU, INPUT_VALUE, INPUT_REPEAT } step = INPUT_ROW;
    char *line = NULL;
    size_t capacity = 0;
    int error = 0;

    while (1) {
        switch (step) {
            case INPUT_ROW:
                printf("Введите целые числа через пробел: ");
                break;
            case INPUT_MENU:
                puts("\nМеню:");
                printf("%d. Показать очередь\n", MENU_SHOW);
                printf("%d. Добавить в хвост\n", MENU_ADD);
                printf("%d. Удалить из головы\n", MENU_DELETE);
                printf("%d. Сортировать прямым выбором и сохранить\n", MENU_SELECTION);
                printf("%d. Сортировать методом Хоара и сохранить\n", MENU_HOARE);
                printf("%d. Сравнить время сортировок на тестовых файлах\n", MENU_BENCHMARK);
                printf("%d. Завершить сеанс\n", MENU_EXIT);
                printf("Выберите действие: ");
                break;
            case INPUT_VALUE:
                printf("Значение элемента: ");
                break;
            case INPUT_REPEAT:
                printf("Повторить работу? (1 — да, 0 — нет): ");
                break;
        }
        fflush(stdout);

        ssize_t length = getline(&line, &capacity, stdin);
        if (length < 0) {
            if (!feof(stdin) || ferror(stdin)) {
                fputs("Не удалось прочитать строку.\n", stderr);
                error = 1;
            }
            break;
        }
        if (memchr(line, '\0', (size_t) length) != NULL) {
            puts("Недопустимый символ во вводе.");
            continue;
        }

        int number;
        if (step != INPUT_ROW && !parse_single_number(line, &number)) {
            puts("Введите одно целое число в диапазоне int.");
            continue;
        }

        if (step == INPUT_REPEAT) {
            if (number == 0)
                break;
            if (number != 1) {
                puts("Введите 1 или 0.");
                continue;
            }
            queue_clear(&q);
            step = INPUT_ROW;
            continue;
        }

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
        }

        if (step == INPUT_VALUE && queue_enqueue(&q, number) != 0) {
            fputs("Не удалось добавить элемент.\n", stderr);
            continue;
        }

        int choice = step == INPUT_MENU ? number : MENU_SHOW;
        step = INPUT_MENU;
        switch (choice) {
            case MENU_EXIT:
                step = INPUT_REPEAT;
                continue;
            case MENU_SHOW:
                break;
            case MENU_ADD:
                step = INPUT_VALUE;
                continue;
            case MENU_DELETE:
                if (!queue_is_empty(&q))
                    printf("С головы удалено: %d\n", queue_dequeue(&q));
                break;
            case MENU_SELECTION:
            case MENU_HOARE: {
                if (queue_is_empty(&q)) {
                    puts("Очередь пуста.");
                    continue;
                }
                char *original = queue_to_string(&q);
                if (original == NULL || file_write_row(ROW_FILE, original) != 0) {
                    free(original);
                    fprintf(stderr, "Не удалось записать файл %s.\n", ROW_FILE);
                    error = 1;
                    break;
                }
                free(original);

                int result = choice == MENU_HOARE ? quicksort_hoare(&q) : selection_sort(&q);
                if (result != 0) {
                    fputs("Не удалось отсортировать ряд.\n", stderr);
                    error = 1;
                    break;
                }
                step = INPUT_REPEAT;
                break;
            }
            case MENU_BENCHMARK:
                if (benchmark_run_all() == 0)
                    printf("Замеры сохранены в %s.\n", CSV_FILE);
                else
                    fputs("Не удалось завершить сравнение сортировок.\n", stderr);
                continue;
            default:
                printf("Выберите пункт от %d до %d.\n", MENU_EXIT, MENU_BENCHMARK);
                continue;
        }

        if (error)
            break;
        if (queue_is_empty(&q)) {
            puts("Очередь пуста.");
            continue;
        }

        char *row = queue_to_string(&q);
        if (row == NULL) {
            fputs("Не удалось подготовить ряд.\n", stderr);
            error = 1;
            break;
        }
        if (step == INPUT_REPEAT) {
            if (file_write_row(SORTED_FILE, row) != 0) {
                free(row);
                fprintf(stderr, "Не удалось записать файл %s.\n", SORTED_FILE);
                error = 1;
                break;
            }
            printf("Отсортированный ряд:\n%s", row);
            printf("Исходный ряд сохранён в %s, результат — в %s.\n", ROW_FILE, SORTED_FILE);
        } else {
            printf("Ряд:\n%s", row);
        }
        free(row);
    }

    free(line);
    queue_clear(&q);
    return error;
}
