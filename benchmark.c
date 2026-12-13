#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define BENCH_REPEATS 3

int BENCH_SIZES[] = {
    100, 500, 1000, 2000, 2500, 4000, 5000, 7500, 9000, 10000
};
#define BENCH_COUNT ((int) (sizeof(BENCH_SIZES) / sizeof(BENCH_SIZES[0])))

int is_sorted_and_valid(Queue *q, int expected) {
    int count = 0;
    Node *last = NULL;
    for (Node *cur = q->head; cur != NULL; cur = cur->next) {
        if (count >= expected) return 0;
        if (cur->next != NULL && cur->value > cur->next->value) return 0;
        last = cur;
        count++;
    }
    return (last == q->tail && count == expected && (size_t) count == queue_size(q));
}

int measure_algorithm(Queue *base, int count, int is_hoare, double *out_ms) {
    double total_sec = 0.0;

    for (int r = 0; r < BENCH_REPEATS; r++) {
        Queue copy;
        queue_init(&copy);
        if (queue_copy(base, &copy) != 0) {
            queue_clear(&copy);
            return -1;
        }

        double t0 = get_monotonic_time_sec();
        int res = is_hoare ? quicksort_hoare_queue(&copy) : selection_sort_queue(&copy);
        double t1 = get_monotonic_time_sec();

        if (t0 < 0.0 || t1 < t0 || res != 0 || !is_sorted_and_valid(&copy, count)) {
            queue_clear(&copy);
            return -1;
        }

        total_sec += (t1 - t0);
        queue_clear(&copy);
    }

    *out_ms = total_sec * 1000.0 / BENCH_REPEATS;
    return 0;
}

int write_benchmark(FILE *csv) {
    if (fputs("N,selection_sort_ms,hoare_quicksort_ms\n", csv) == EOF)
        return -1;

    printf("\n%-10s | %-20s | %-20s | %-12s\n",
           "N", "Прямой выбор (мс)", "Хоара (мс)", "Ускорение");
    printf("----------------------------------------------------------------------\n");

    for (int i = 0; i < BENCH_COUNT; i++) {
        int n = BENCH_SIZES[i];
        char path[128];
        snprintf(path, sizeof(path), "data/test_%d.txt", n);

        Queue base;
        queue_init(&base);
        if (file_read_queue(path, &base) != 0) {
            fprintf(stderr, "Не удалось прочитать файл %s.\n", path);
            return -1;
        }
        size_t count = queue_size(&base);
        if (count != (size_t) n) {
            fprintf(stderr, "%s: ожидалось %d чисел, прочитано %zu.\n", path, n, count);
            queue_clear(&base);
            return -1;
        }

        double sel_ms = 0.0;
        double hoare_ms = 0.0;

        if (measure_algorithm(&base, n, 0, &sel_ms) != 0 ||
            measure_algorithm(&base, n, 1, &hoare_ms) != 0) {
            queue_clear(&base);
            return -1;
        }
        queue_clear(&base);

        double speedup = (hoare_ms > 1e-6) ? (sel_ms / hoare_ms) : 0.0;
        printf("%-10d | %-20.4f | %-20.4f | %.2fx\n",
               n, sel_ms, hoare_ms, speedup);
        if (fprintf(csv, "%d,%.6f,%.6f\n", n, sel_ms, hoare_ms) < 0)
            return -1;
    }
    return 0;
}

int benchmark_run_all(void) {
    char temporary[] = "benchmark_results.XXXXXX";
    int fd = mkstemp(temporary);
    if (fd < 0)
        return -1;

    FILE *csv = fdopen(fd, "w");
    if (csv == NULL) {
        close(fd);
        remove(temporary);
        return -1;
    }

    int result = write_benchmark(csv);
    if (fclose(csv) != 0)
        result = -1;
    if (result != 0 || rename(temporary, "benchmark_results.csv") != 0) {
        remove(temporary);
        return -1;
    }

    printf("\nТаблица замеров сохранена в 'benchmark_results.csv'.\n");
    return 0;
}
