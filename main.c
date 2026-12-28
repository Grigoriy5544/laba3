#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"

#define RESULT_FILE "result.txt"
#define REPORT "Исходный ряд: %sПрямой выбор: %sХоар: %s" \
               "Время прямого выбора: %.3f мс\nВремя Хоара: %.3f мс\n"

int main(int argc, char *argv[]) {
    if (argc == 2 && strcmp(argv[1], "--benchmark") == 0) {
        if (benchmark_run_all() != 0) {
            fputs("Не удалось завершить сравнение сортировок.\n", stderr);
            return 1;
        }
        printf("Замеры сохранены в %s.\n", CSV_FILE);
        return 0;
    }

    char *path = NULL;
    if (argc != 1) {
        if (argc != 3 || strcmp(argv[1], "--file") != 0 ||
            argv[2][0] == '\0' || argv[2][0] == '-') {
            fprintf(stderr, "Запуск: %s [--file <путь> | --benchmark]\n", argv[0]);
            return 1;
        }
        path = argv[2];
        if (strcmp(path, RESULT_FILE) == 0) {
            fputs("Входной файл совпадает с файлом результата.\n", stderr);
            return 1;
        }
    }

    while (1) {
        Queue selection = {0}, quick = {0};
        if (path != NULL) {
            if (file_read_queue(path, &selection) != 0) {
                fprintf(stderr, "Не удалось прочитать ряд из файла '%s'.\n", path);
                return 1;
            }
        } else {
            printf("Введите целые числа через пробел: ");
            fflush(stdout);
            char *line = NULL;
            int st = read_line(stdin, &line);
            if (st == 0)
                return 0;
            if (st == 1)
                st = parse_sequence(line, &selection);
            free(line);
            if (st != 0 || selection.BegQ == NULL) {
                while (selection.BegQ != NULL)
                    queue_dequeue(&selection);
                if (st < 0) {
                    fputs("Ошибка чтения или нехватка памяти.\n", stderr);
                    return 1;
                }
                puts("Некорректный ряд. Введите целые числа через пробел.");
                continue;
            }
        }

        char *orig = queue_to_string(&selection);
        int res = orig == NULL ? -1 : parse_sequence(orig, &quick);
        double start = get_time();
        if (res == 0)
            res = selection_sort(&selection);
        double middle = get_time();
        if (res == 0)
            res = quicksort_hoare(&quick);
        double finish = get_time();

        char *first = NULL, *second = NULL;
        if (res == 0) {
            first = queue_to_string(&selection);
            second = queue_to_string(&quick);
        }
        while (selection.BegQ != NULL)
            queue_dequeue(&selection);
        while (quick.BegQ != NULL)
            queue_dequeue(&quick);

        if (first == NULL || second == NULL) {
            fputs("Не удалось подготовить результат.\n", stderr);
            res = -1;
        } else {
            double selection_ms = (middle - start) * 1000;
            double quick_ms = (finish - middle) * 1000;
            printf(REPORT, orig, first, second, selection_ms, quick_ms);
            FILE *out = fopen(RESULT_FILE, "w");
            if (out == NULL) {
                res = -1;
            } else {
                int written = fprintf(out, REPORT, orig, first, second, selection_ms, quick_ms);
                if (fclose(out) != 0 || written < 0)
                    res = -1;
            }
            if (res != 0)
                fprintf(stderr, "Не удалось записать %s.\n", RESULT_FILE);
            else
                printf("Результаты сохранены в %s.\n", RESULT_FILE);
        }
        free(orig);
        free(first);
        free(second);
        if (res != 0)
            return 1;
        if (path != NULL)
            return 0;

        while (1) {
            printf("Повторить работу? (1 — да, 0 — нет): ");
            fflush(stdout);
            char *line = NULL;
            int st = read_line(stdin, &line);
            if (st == 0)
                return 0;
            if (st < 0) {
                fputs("Ошибка чтения.\n", stderr);
                return 1;
            }
            int answer;
            char *end = st == 1 ? parse_number(line, &answer) : NULL;
            int valid = end != NULL && *end == '\0' && (answer == 0 || answer == 1);
            free(line);
            if (valid) {
                if (answer == 0)
                    return 0;
                break;
            }
            puts("Введите 1 или 0.");
        }
    }
}
