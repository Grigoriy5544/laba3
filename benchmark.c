#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"
#include <stdio.h>
#include <time.h>

#define PATH_SIZE 64
#define SIZES_FILE "data/sizes.txt"
#define CSV_FILE "benchmark_results.csv"

#define SMALL_SIZE 100
#define MEDIUM_SIZE 1000
#define SMALL_REPEATS 100
#define MEDIUM_REPEATS 10
#define LARGE_REPEATS 3

double get_time(void) {
    return (double) clock() / CLOCKS_PER_SEC;
}

int run_test(FILE *csv, int n) {
    char path[PATH_SIZE];
    snprintf(path, sizeof(path), "data/test_%d.txt", n);

    int repeats = LARGE_REPEATS;
    if (n <= SMALL_SIZE)
        repeats = SMALL_REPEATS;
    else if (n <= MEDIUM_SIZE)
        repeats = MEDIUM_REPEATS;

    double selection = 0;
    double hoare = 0;
    for (int i = 0; i < repeats; i++) {
        Queue base = {0}, copy = {0};
        if (n <= 0 || file_read_queue(path, &base) != 0 || file_read_queue(path, &copy) != 0) {
            fprintf(stderr, "Проверьте размер в списке тестов и содержимое файла %s.\n", path);
            queue_clear(&base);
            queue_clear(&copy);
            return -1;
        }

        double a = get_time();
        int selection_res = selection_sort(&base);
        double b = get_time();
        int hoare_res = quicksort_hoare(&copy);
        double c = get_time();

        queue_clear(&base);
        queue_clear(&copy);
        if (selection_res != 0 || hoare_res != 0)
            return -1;

        selection += b - a;
        hoare += c - b;
    }

    selection = selection * 1000 / repeats;
    hoare = hoare * 1000 / repeats;
    double speedup = hoare > 0 ? selection / hoare : 0;
    printf("%-10d | %-17.4f | %-10.4f | %.2fx\n", n, selection, hoare, speedup);
    if (fprintf(csv, "%d,%.6f,%.6f\n", n, selection, hoare) < 0)
        return -1;
    return 0;
}

int benchmark_run_all(void) {
    Queue sizes = {0};
    if (file_read_queue(SIZES_FILE, &sizes) != 0) {
        fprintf(stderr, "Не удалось прочитать %s.\n", SIZES_FILE);
        return -1;
    }

    FILE *csv = fopen(CSV_FILE, "w");
    if (csv == NULL) {
        perror(CSV_FILE);
        queue_clear(&sizes);
        return -1;
    }

    puts("Среднее время сортировки за несколько запусков");
    puts("N          | Прямой выбор (мс) | Хоара (мс) | Ускорение");
    int result = 0;
    if (fputs("N,selection_sort_ms,hoare_quicksort_ms\n", csv) == EOF)
        result = -1;

    while (result == 0 && !queue_is_empty(&sizes)) {
        int n = queue_dequeue(&sizes);
        result = run_test(csv, n);
    }
    queue_clear(&sizes);

    if (fclose(csv) != 0 || result != 0)
        return -1;
    printf("Замеры сохранены в %s.\n", CSV_FILE);
    return 0;
}
