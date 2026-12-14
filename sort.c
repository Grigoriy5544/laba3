#include "sort.h"
#include <time.h>

int selection_sort(Queue *q) {
    if (q == NULL)
        return -1;

    Queue sorted = {0};
    while (!queue_is_empty(q)) {
        Queue best = {0};
        Queue rest = {0};
        int minimum;
        queue_transfer(q, &best, &minimum);

        Queue current = {0};
        int value;
        while (queue_transfer(q, &current, &value) == 0) {
            if (value < minimum) {
                queue_transfer(&best, &rest, NULL);
                queue_transfer(&current, &best, NULL);
                minimum = value;
            } else {
                queue_transfer(&current, &rest, NULL);
            }
        }
        queue_transfer(&best, &sorted, NULL);
        *q = rest;
    }
    *q = sorted;
    return 0;
}

void reverse_into(Queue *src, Queue *dst, int count) {
    if (count < 2) {
        if (count == 1)
            queue_transfer(src, dst, NULL);
        return;
    }

    Queue first = {0};
    int half = count / 2;
    for (int i = 0; i < half; i++)
        queue_transfer(src, &first, NULL);
    reverse_into(src, dst, count - half);
    reverse_into(&first, dst, half);
}

void refill(Queue *empty, Queue *other, int remaining) {
    Queue keep = {0};
    int half = remaining / 2;
    for (int i = 0; i < half; i++)
        queue_transfer(other, &keep, NULL);
    reverse_into(other, empty, remaining - half);
    *other = keep;
}

int partition(Queue *q, Queue *lower, int count) {
    Queue left = {0};
    Queue right = {0};
    Queue upper = {0};
    int pivot = 0;
    int middle = (count - 1) / 2;

    int i = 0;
    while (i < count && !queue_is_empty(q)) {
        if (i <= middle)
            queue_transfer(q, &left, &pivot);
        else
            queue_transfer(q, &right, NULL);
        i++;
    }
    if (i != count || !queue_is_empty(q)) {
        while (!queue_is_empty(&right))
            queue_transfer(&right, &left, NULL);
        while (!queue_is_empty(q))
            queue_transfer(q, &left, NULL);
        *q = left;
        return -1;
    }
    reverse_into(&right, q, count / 2);

    Queue a = {0};
    Queue b = {0};
    int remaining = count;
    int left_count = 0;
    int x = 0, y = 0;
    while (remaining > 0) {
        if (queue_is_empty(&left))
            refill(&left, q, remaining);
        queue_transfer(&left, &a, &x);
        remaining--;
        if (x < pivot) {
            queue_transfer(&a, lower, NULL);
            left_count++;
            continue;
        }

        // Задерживаем левый узел, пока справа не найдётся пара для обмена.
        while (remaining > 0) {
            if (queue_is_empty(q))
                refill(q, &left, remaining);
            queue_transfer(q, &b, &y);
            remaining--;
            if (y <= pivot)
                break;
            queue_transfer(&b, &upper, NULL);
        }

        if (!queue_is_empty(&b)) {
            queue_transfer(&b, lower, NULL);
            queue_transfer(&a, &upper, NULL);
            left_count++;
        } else if (x == pivot) {
            queue_transfer(&a, lower, NULL);
            left_count++;
        } else {
            queue_transfer(&a, &upper, NULL);
        }
    }

    reverse_into(&upper, q, count - left_count);
    return left_count;
}

int quicksort_range(Queue *q, int count, Queue *sorted) {
    Queue suffix = {0};
    int suffix_count = 0;
    while (count > 1) {
        Queue left = {0};
        int left_count = partition(q, &left, count);
        if (left_count < 0)
            return -1;
        int right_count = count - left_count;

        if (left_count <= right_count) {
            quicksort_range(&left, left_count, sorted);
            count = right_count;
        } else {
            Queue right_sorted = {0};
            quicksort_range(q, right_count, &right_sorted);
            reverse_into(&right_sorted, &suffix, right_count);
            suffix_count += right_count;
            *q = left;
            count = left_count;
        }
    }
    if (count == 1 && queue_transfer(q, sorted, NULL) != 0)
        return -1;
    reverse_into(&suffix, sorted, suffix_count);
    return 0;
}

int quicksort_hoare(Queue *q, int count) {
    if (q == NULL || count < 0)
        return -1;
    Queue sorted = {0};
    if (count == 0)
        return queue_is_empty(q) ? 0 : -1;
    if (quicksort_range(q, count, &sorted) != 0)
        return -1;
    if (!queue_is_empty(q)) {
        while (!queue_is_empty(q))
            queue_transfer(q, &sorted, NULL);
        *q = sorted;
        return -1;
    }
    *q = sorted;
    return 0;
}

double get_time(void) {
    return (double) clock() / CLOCKS_PER_SEC;
}
