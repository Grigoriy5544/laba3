#include "sort.h"
#include <stddef.h>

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

int split_queue(Queue *q, Queue *right, int *pivot) {
    Queue left = {0};
    int odd = 1;
    while (!queue_is_empty(q)) {
        int value = queue_dequeue(q);
        if (queue_enqueue(right, value) != 0) {
            queue_clear(&left);
            return -1;
        }

        if (odd) {
            int middle = queue_dequeue(right);
            if (pivot != NULL)
                *pivot = middle;
            if (queue_enqueue(&left, middle) != 0) {
                queue_clear(&left);
                return -1;
            }
        }
        odd = !odd;
    }
    *q = left;
    return reverse_queue(right);
}

int scan_value(Queue *side, Queue *other, int *value) {
    if (queue_is_empty(side)) {
        if (queue_is_empty(other))
            return 0;
        if (split_queue(other, side, NULL) != 0)
            return -1;
        if (queue_is_empty(side))
            side = other;
    }
    *value = queue_dequeue(side);
    return 1;
}

int partition(Queue *left, Queue *right, Queue *lower, Queue *upper, int pivot) {
    int x, y, status;
    while ((status = scan_value(left, right, &x)) == 1) {
        if (x < pivot) {
            if (queue_enqueue(lower, x) != 0)
                return -1;
            continue;
        }

        while ((status = scan_value(right, left, &y)) == 1) {
            if (y <= pivot) {
                if (queue_enqueue(lower, y) != 0)
                    return -1;
                break;
            }
            if (queue_enqueue(upper, y) != 0)
                return -1;
        }
        if (status < 0)
            return -1;

        if (status == 0 && x == pivot) {
            if (queue_enqueue(lower, x) != 0)
                return -1;
        } else if (queue_enqueue(upper, x) != 0) {
            return -1;
        }
    }
    if (status < 0)
        return -1;
    return reverse_queue(upper);
}

int quicksort_hoare(Queue *q) {
    if (q == NULL)
        return -1;
    if (queue_is_empty(q))
        return 0;

    Queue right = {0}, lower = {0}, upper = {0};
    int pivot = 0;
    if (split_queue(q, &right, &pivot) != 0) {
        queue_clear(&right);
        return -1;
    }
    if (queue_is_empty(&right))
        return 0;

    if (partition(q, &right, &lower, &upper, pivot) != 0 ||
        quicksort_hoare(&lower) != 0 || quicksort_hoare(&upper) != 0) {
        queue_clear(&right);
        queue_clear(&lower);
        queue_clear(&upper);
        return -1;
    }

    *q = lower;
    while (!queue_is_empty(&upper)) {
        int value = queue_dequeue(&upper);
        if (queue_enqueue(q, value) != 0) {
            queue_clear(&upper);
            return -1;
        }
    }
    return 0;
}
