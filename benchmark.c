#include "benchmark.h"
#include "file_io.h"
#include "queue.h"
#include "sort.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#define BENCH_SEED 20260301U
#define RAND_RANGE_MIN (-100000)
#define RAND_RANGE_MAX 100000

static const size_t BENCH_SIZES[] = {
    100, 500, 1000, 2500, 5000, 10000, 25000, 50000, 100000
};
#define BENCH_COUNT (sizeof(BENCH_SIZES) / sizeof(BENCH_SIZES[0]))

static int ensure_dir(const char *dir) {
    if (mkdir(dir, 0755) != 0 && errno != EEXIST) {
        return -1;
    }
    return 0;
}

static void build_dataset_path(size_t n, char *buf, size_t size) {
    snprintf(buf, size, "data/test_%zu.txt", n);
}

static int all_datasets_exist(void) {
    for (size_t i = 0; i < BENCH_COUNT; i++) {
        char path[128];
        build_dataset_path(BENCH_SIZES[i], path, sizeof(path));
        FILE *fp = fopen(path, "r");
        if (fp == NULL) {
            return 0;
        }
        fclose(fp);
    }
    return 1;
}

static int is_sorted_and_valid(const Queue *q) {
    if (q == NULL) return 0;
    if (q->size == 0) return (q->head == NULL && q->tail == NULL);

    size_t count = 0;
    const Node *prev = NULL;
    for (const Node *cur = q->head; cur != NULL; cur = cur->next) {
        if (cur->prev != prev) return 0;
        if (cur->next != NULL && cur->value > cur->next->value) return 0;
        prev = cur;
        count++;
    }
    return (prev == q->tail && count == q->size);
}

int benchmark_generate_datasets(void) {
    if (ensure_dir("data") != 0) {
        return -1;
    }

    srand(BENCH_SEED);
    long long span = (long long) RAND_RANGE_MAX - (long long) RAND_RANGE_MIN + 1;

    for (size_t i = 0; i < BENCH_COUNT; i++) {
        size_t n = BENCH_SIZES[i];
        char path[128];
        build_dataset_path(n, path, sizeof(path));

        FILE *fp = fopen(path, "w");
        if (fp == NULL) {
            return -1;
        }

        for (size_t j = 0; j < n; j++) {
            long long val = (long long) RAND_RANGE_MIN + ((long long) rand() % span);
            if (fprintf(fp, "%lld", val) < 0) {
                fclose(fp);
                return -1;
            }
            if (j + 1 < n && fputc(' ', fp) == EOF) {
                fclose(fp);
                return -1;
            }
        }

        if (fputc('\n', fp) == EOF || fclose(fp) != 0) {
            return -1;
        }
        printf("Создан тестовый файл: %s (%zu элементов)\n", path, n);
    }

    return 0;
}

static int measure_algorithm(const Queue *base, int is_hoare, int repeats, double *out_ms) {
    double total_sec = 0.0;

    for (int r = 0; r < repeats; r++) {
        Queue copy;
        queue_init(&copy);
        if (queue_copy(base, &copy) != 0) {
            queue_clear(&copy);
            return -1;
        }

        double t0 = get_monotonic_time_sec();
        int res = is_hoare ? quicksort_hoare_queue(&copy) : selection_sort_queue(&copy);
        double t1 = get_monotonic_time_sec();

        if (res != 0 || !is_sorted_and_valid(&copy)) {
            queue_clear(&copy);
            return -1;
        }

        total_sec += (t1 - t0);
        queue_clear(&copy);
    }

    *out_ms = (total_sec / (double) repeats) * 1000.0;
    return 0;
}

int benchmark_run_all(void) {
    if (!all_datasets_exist()) {
        if (benchmark_generate_datasets() != 0) {
            return -1;
        }
    }

    FILE *csv = fopen("benchmark_results.csv", "w");
    if (csv == NULL) {
        return -1;
    }
    fprintf(csv, "N,selection_sort_ms,hoare_quicksort_ms\n");

    printf("\n%-10s | %-20s | %-20s | %-12s\n",
           "N", "Прямой выбор (мс)", "Хоара (мс)", "Ускорение");
    printf("----------------------------------------------------------------------\n");

    for (size_t i = 0; i < BENCH_COUNT; i++) {
        size_t n = BENCH_SIZES[i];
        char path[128];
        build_dataset_path(n, path, sizeof(path));

        Queue base;
        queue_init(&base);
        if (file_read_queue(path, &base) != 0) {
            queue_clear(&base);
            fclose(csv);
            return -1;
        }

        int repeats = (n <= 5000) ? 3 : 1;
        double sel_ms = 0.0;
        double hoare_ms = 0.0;

        if (measure_algorithm(&base, 0, repeats, &sel_ms) != 0 ||
            measure_algorithm(&base, 1, repeats, &hoare_ms) != 0) {
            queue_clear(&base);
            fclose(csv);
            return -1;
        }
        queue_clear(&base);

        double speedup = (hoare_ms > 1e-6) ? (sel_ms / hoare_ms) : 0.0;
        printf("%-10zu | %-20.4f | %-20.4f | %.2fx\n",
               n, sel_ms, hoare_ms, speedup);
        fprintf(csv, "%zu,%.6f,%.6f\n", n, sel_ms, hoare_ms);
    }

    if (fclose(csv) != 0) {
        return -1;
    }

    printf("\nТаблица замеров сохранена в 'benchmark_results.csv'.\n");
    return 0;
}
