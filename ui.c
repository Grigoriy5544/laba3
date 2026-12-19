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

#define ROW_FILE "row.txt"
#define SORTED_FILE ROW_FILE ".sorted"

enum {
    MENU_EXIT = 0,
    MENU_SHOW = 1,
    MENU_ADD = 2,
    MENU_DELETE = 3,
    MENU_EDIT = 4,
    MENU_SELECTION = 5,
    MENU_HOARE = 6,
    MENU_BENCHMARK = 7
};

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
    if (choice != MENU_ADD && queue_is_empty(q)) {
        puts("Очередь пуста.");
        return 1;
    }

    if (choice == MENU_DELETE) {
        int removed = queue_dequeue(q);
        (*count)--;
        printf("С головы удалено: %d\n", removed);
        return print_queue_numbered(q, *count) == 0 ? 1 : -1;
    }

    int position = 0;
    if (choice == MENU_EDIT) {
        int result = read_number("Номер элемента: ", 1, *count, &position);
        if (result != 1)
            return result;
    }

    int value;
    int result = read_number("Значение элемента: ", INT_MIN, INT_MAX, &value);
    if (result != 1)
        return result;

    if (choice == MENU_ADD) {
        if (*count == INT_MAX || queue_enqueue(q, value) != 0) {
            fputs("Не удалось добавить элемент.\n", stderr);
            return 1;
        }
        (*count)++;
    } else {
        for (int i = 0; i < *count; i++) {
            if (queue_is_empty(q))
                return -1;
            int current = queue_dequeue(q);
            if (i + 1 == position)
                current = value;
            if (queue_enqueue(q, current) != 0)
                return -1;
        }
    }
    return print_queue_numbered(q, *count) == 0 ? 1 : -1;
}

int sort_and_save(Queue *q, int count, int use_hoare) {
    if (queue_is_empty(q)) {
        puts("Очередь пуста.");
        return 1;
    }

    int result = -1;
    if (file_write_queue(ROW_FILE, q, count) != 0)
        fprintf(stderr, "Не удалось записать файл %s.\n", ROW_FILE);
    else if ((use_hoare ? quicksort_hoare(q, count) : selection_sort(q)) != 0)
        fputs("Не удалось отсортировать очередь.\n", stderr);
    else if (file_write_queue(SORTED_FILE, q, count) != 0)
        fprintf(stderr, "Не удалось записать файл %s.\n", SORTED_FILE);
    else {
        puts("Отсортированный ряд:");
        result = print_queue_inline(q, count);
        printf("Исходный ряд сохранён в %s, результат — в %s.\n", ROW_FILE, SORTED_FILE);
    }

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
        puts("\nМеню:");
        printf("%d. Показать очередь\n", MENU_SHOW);
        printf("%d. Добавить в хвост\n", MENU_ADD);
        printf("%d. Удалить из головы\n", MENU_DELETE);
        printf("%d. Изменить элемент по номеру\n", MENU_EDIT);
        printf("%d. Сортировать прямым выбором и сохранить\n", MENU_SELECTION);
        printf("%d. Сортировать методом Хоара и сохранить\n", MENU_HOARE);
        printf("%d. Сравнить время сортировок на тестовых файлах\n", MENU_BENCHMARK);
        printf("%d. Завершить сеанс\n", MENU_EXIT);

        int choice;
        int result = read_number("Выберите действие: ", MENU_EXIT, MENU_BENCHMARK, &choice);
        if (result != 1)
            return result;

        switch (choice) {
            case MENU_EXIT:
                return 1;
            case MENU_SHOW:
                if (show_queue(q, count) != 0)
                    return -1;
                break;
            case MENU_ADD:
            case MENU_DELETE:
            case MENU_EDIT:
                result = update_queue(q, choice, &count);
                if (result != 1)
                    return result;
                break;
            case MENU_SELECTION:
            case MENU_HOARE:
                result = sort_and_save(q, count, choice == MENU_HOARE);
                if (result == 0)
                    return 1;
                if (result < 0)
                    return -1;
                break;
            case MENU_BENCHMARK:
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
        Queue q = {0};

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
