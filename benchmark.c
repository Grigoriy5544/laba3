#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"
#include <stdio.h>

int run_test(FILE *csv, int n) {
    char path[64];
    snprintf(path, sizeof(path), "data/test_%d.txt", n);

    int repeats = 3;
    if (n <= 100)
        repeats = 100;
    else if (n <= 1000)
        repeats = 10;

    double selection = 0;
    double hoare = 0;
    for (int i = 0; i < repeats; i++) {
        Queue base = {0}, copy = {0};
        if (n <= 0 || file_read_queue(path, &base) != n || file_read_queue(path, &copy) != n) {
            fprintf(stderr, "Проверьте файл %s и количество чисел в нём.\n", path);
            queue_clear(&base);
            queue_clear(&copy);
            return -1;
        }

        double a = get_time();
        int selection_res = selection_sort(&base);
        double b = get_time();
        int hoare_res = quicksort_hoare(&copy, n);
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
    if (file_read_queue("data/sizes.txt", &sizes) < 0) {
        fputs("Не удалось прочитать data/sizes.txt.\n", stderr);
        return -1;
    }

    FILE *csv = fopen("benchmark_results.csv", "w");
    if (csv == NULL) {
        perror("benchmark_results.csv");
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
    puts("Замеры сохранены в benchmark_results.csv.");
    return 0;
}
