#include "ui.h"
#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int read_line(char *prompt, char **line, size_t *capacity) {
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

int read_sequence(Queue *q, int *count) {
    char *line = NULL;
    size_t capacity = 0;
    int result;

    while ((result = read_line("Введите целые числа через пробел: ", &line, &capacity)) == 1) {
        *count = 0;
        int status = parse_sequence(line, q, count);
        if (status == 0 && !queue_is_empty(q))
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

int read_number(char *prompt, int min, int max, int *value) {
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

        if (min == INT_MIN && max == INT_MAX)
            puts("Введите одно целое число в диапазоне int.");
        else
            printf("Введите целое число от %d до %d.\n", min, max);
    }

    free(line);
    return result;
}

int update_queue(Queue *q, int choice, int *count) {
    if (choice != 2 && queue_is_empty(q)) {
        puts("Очередь пуста.");
        return 1;
    }

    if (choice == 3) {
        int removed;
        if (queue_dequeue(q, &removed) != 0)
            return -1;
        (*count)--;
        printf("С головы удалено: %d\n", removed);
        return print_queue_numbered(q, *count) == 0 ? 1 : -1;
    }

    int position = 0;
    if (choice == 4) {
        int result = read_number("Номер элемента: ", 1, *count, &position);
        if (result != 1)
            return result;
    }

    int value;
    int result = read_number("Значение элемента: ", INT_MIN, INT_MAX, &value);
    if (result != 1)
        return result;

    if (choice == 2) {
        if (*count == INT_MAX || queue_enqueue(q, value) != 0) {
            fputs("Не удалось добавить элемент.\n", stderr);
            return 1;
        }
        (*count)++;
    } else {
        for (int i = 0; i < *count; i++) {
            if (i + 1 == position) {
                if (queue_dequeue(q, NULL) != 0 || queue_enqueue(q, value) != 0)
                    return -1;
            } else if (queue_transfer(q, q, NULL) != 0) {
                return -1;
            }
        }
    }
    return print_queue_numbered(q, *count) == 0 ? 1 : -1;
}

int sort_and_save(Queue *q, int count, int use_hoare) {
    if (queue_is_empty(q)) {
        puts("Очередь пуста.");
        return 1;
    }

    char *path = file_make_sorted_path("row.txt");
    if (path == NULL) {
        fputs("Не удалось подготовить имя файла результата.\n", stderr);
        return 1;
    }

    int result = 1;
    if (file_write_queue("row.txt", q, count) != 0)
        fputs("Не удалось записать файл row.txt.\n", stderr);
    else if ((use_hoare ? quicksort_hoare(q, count) : selection_sort(q)) != 0)
        fputs("Не удалось отсортировать очередь.\n", stderr);
    else if (file_write_queue(path, q, count) != 0)
        fprintf(stderr, "Не удалось записать файл %s.\n", path);
    else {
        puts("Отсортированный ряд:");
        result = print_queue_inline(q, count);
        printf("Исходный ряд сохранён в row.txt, результат — в %s.\n", path);
    }

    free(path);
    return result;
}

int show_queue(Queue *q, int count) {
    if (!queue_is_empty(q)) {
        puts("Ряд:");
        if (print_queue_inline(q, count) != 0)
            return -1;
        puts("Элементы по номерам:");
    }
    return print_queue_numbered(q, count);
}

int run_menu(Queue *q, int count) {
    while (1) {
        puts("\nМеню:\n"
            "1. Показать очередь\n"
            "2. Добавить в хвост\n"
            "3. Удалить из головы\n"
            "4. Изменить элемент по номеру\n"
            "5. Сортировать прямым выбором и сохранить\n"
            "6. Сортировать методом Хоара и сохранить\n"
            "7. Сравнить время сортировок на тестовых файлах\n"
            "0. Завершить сеанс");

        int choice;
        int result = read_number("Выберите действие: ", 0, 7, &choice);
        if (result != 1)
            return result;

        switch (choice) {
            case 0:
                return 1;
            case 1:
                if (show_queue(q, count) != 0)
                    return -1;
                break;
            case 2:
            case 3:
            case 4:
                result = update_queue(q, choice, &count);
                if (result != 1)
                    return result;
                break;
            case 5:
            case 6:
                result = sort_and_save(q, count, choice == 6);
                if (result == 0)
                    return 1;
                if (result < 0)
                    return -1;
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

int ui_run(void) {
    while (1) {
        Queue q;
        queue_init(&q);

        int count = 0;
        int result = read_sequence(&q, &count);
        if (result == 1) {
            if (show_queue(&q, count) != 0)
                result = -1;
            else
                result = run_menu(&q, count);
        }
        queue_clear(&q);

        if (result != 1)
            return result < 0;

        int repeat;
        result = read_number("Повторить работу? (1 — да, 0 — нет): ", 0, 1, &repeat);
        if (result != 1 || repeat == 0)
            return result < 0;
    }
}
