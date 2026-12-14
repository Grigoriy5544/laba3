#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"
#include <stdio.h>

#define BENCH_REPEATS 3

double measure_algorithm(Queue *base, int use_hoare) {
    double total = 0;
    for (int i = 0; i < BENCH_REPEATS; i++) {
        Queue copy = {0};
        if (queue_copy(base, &copy) != 0)
            return -1;

        double start = get_monotonic_time_sec();
        int result = use_hoare ? quicksort_hoare_queue(&copy) : selection_sort_queue(&copy);
        double finish = get_monotonic_time_sec();
        queue_clear(&copy);

        if (result != 0 || start < 0 || finish < start)
            return -1;
        total += finish - start;
    }
    return total * 1000 / BENCH_REPEATS;
}

int run_test(FILE *csv, int n) {
    char path[64];
    snprintf(path, sizeof(path), "data/test_%d.txt", n);

    Queue base = {0};
    if (file_read_queue(path, &base) != 0 || queue_size(&base) != n) {
        fprintf(stderr, "Проверьте файл %s и количество чисел в нём.\n", path);
        queue_clear(&base);
        return -1;
    }

    double selection = measure_algorithm(&base, 0);
    double hoare = measure_algorithm(&base, 1);
    queue_clear(&base);
    if (selection < 0 || hoare < 0)
        return -1;

    double speedup = hoare > 0 ? selection / hoare : 0;
    printf("%-10d | %-17.4f | %-10.4f | %.2fx\n", n, selection, hoare, speedup);
    if (fprintf(csv, "%d,%.6f,%.6f\n", n, selection, hoare) < 0)
        return -1;
    return 0;
}

int benchmark_run_all(void) {
    Queue sizes = {0};
    if (file_read_queue("data/sizes.txt", &sizes) != 0) {
        fputs("Не удалось прочитать data/sizes.txt.\n", stderr);
        return -1;
    }

    FILE *csv = fopen("benchmark_results.tmp", "wx");
    if (csv == NULL) {
        perror("benchmark_results.tmp");
        queue_clear(&sizes);
        return -1;
    }

    puts("N          | Прямой выбор (мс) | Хоара (мс) | Ускорение");
    int result = 0;
    if (fputs("N,selection_sort_ms,hoare_quicksort_ms\n", csv) == EOF)
        result = -1;

    int n;
    while (result == 0 && queue_dequeue(&sizes, &n) == 0)
        result = run_test(csv, n);
    queue_clear(&sizes);

    if (fclose(csv) != 0 || result != 0 || rename("benchmark_results.tmp", "benchmark_results.csv") != 0) {
        remove("benchmark_results.tmp");
        return -1;
    }
    puts("Замеры сохранены в benchmark_results.csv.");
    return 0;
}
