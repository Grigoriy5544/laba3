#include "sort.h"
#include <time.h>

int selection_sort(Queue *q) {
    if (q == NULL)
        return -1;

    Queue sorted = {0};
    while (!queue_is_empty(q)) {
        int min = queue_dequeue(q);
        Queue rest = {0};
        while (!queue_is_empty(q)) {
            int val = queue_dequeue(q);
            if (val < min) {
                int previous = min;
                min = val;
                val = previous;
            }
            if (queue_enqueue(&rest, val) != 0) {
                queue_clear(&rest);
                queue_clear(&sorted);
                return -1;
            }
        }
        *q = rest;
        if (queue_enqueue(&sorted, min) != 0) {
            queue_clear(&sorted);
            return -1;
        }
    }
    *q = sorted;
    return 0;
}

int reverse_queue(Queue *q) {
    if (queue_is_empty(q))
        return 0;
    int value = queue_dequeue(q);
    if (reverse_queue(q) != 0)
        return -1;
    return queue_enqueue(q, value);
}

int partition(Queue *q, Queue *upper, Queue *left, Queue *right, int count) {
    int pivot = 0;
    for (int i = 0; i < count; i++) {
        if (queue_is_empty(q))
            return -1;
        int value = queue_dequeue(q);
        if (i == (count - 1) / 2)
            pivot = value;
        if (queue_enqueue(left, value) != 0 || queue_enqueue(right, value) != 0)
            return -1;
    }
    if (!queue_is_empty(q) || reverse_queue(right) != 0)
        return -1;

    // Обе очереди содержат весь ряд. После встречи остатки будут дубликатами.
    // Освободившуюся q используем для левой части результата.
    int remaining = count;
    int left_count = 0;
    while (remaining > 0) {
        if (queue_is_empty(left))
            return -1;
        int x = queue_dequeue(left);
        remaining--;
        if (x < pivot) {
            if (queue_enqueue(q, x) != 0)
                return -1;
            left_count++;
            continue;
        }

        // Ищем справа пару для x, пока проходы не встретились.
        int paired = 0;
        while (remaining > 0) {
            if (queue_is_empty(right))
                return -1;
            int y = queue_dequeue(right);
            remaining--;
            if (y <= pivot) {
                if (queue_enqueue(q, y) != 0)
                    return -1;
                left_count++;
                paired = 1;
                break;
            }
            if (queue_enqueue(upper, y) != 0)
                return -1;
        }

        if (!paired && x == pivot) {
            if (queue_enqueue(q, x) != 0)
                return -1;
            left_count++;
        } else if (queue_enqueue(upper, x) != 0) {
            return -1;
        }
    }
    if (reverse_queue(upper) != 0)
        return -1;
    return left_count;
}

int quicksort_hoare(Queue *q, int count) {
    if (q == NULL || count < 0)
        return -1;
    if (count == 0)
        return queue_is_empty(q) ? 0 : -1;
    if (count == 1)
        return queue_is_empty(q) ? -1 : 0;

    Queue left = {0}, right = {0}, upper = {0};
    int cut = partition(q, &upper, &left, &right, count);
    queue_clear(&left);
    queue_clear(&right);

    if (cut <= 0 || cut >= count || quicksort_hoare(q, cut) != 0 ||
        quicksort_hoare(&upper, count - cut) != 0) {
        queue_clear(&upper);
        return -1;
    }

    while (!queue_is_empty(&upper)) {
        int value = queue_dequeue(&upper);
        if (queue_enqueue(q, value) != 0) {
            queue_clear(&upper);
            return -1;
        }
    }
    return 0;
}

double get_time(void) {
    return (double) clock() / CLOCKS_PER_SEC;
}
