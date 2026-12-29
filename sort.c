#include "sort.h"
#include <stddef.h>

int selection_sort(Queue *q) {
    if (q == NULL)
        return -1;

    Queue sorted = {0};
    Queue pending = {0};
    int st = 0;

    while (st == 0 && q->BegQ != NULL) {
        int first = queue_dequeue(q);
        int minimum = first;

        while (st == 0 && q->BegQ != NULL) {
            int value = queue_dequeue(q);
            if (value < minimum)
                minimum = value;
            st = queue_enqueue(&pending, value);
        }

        if (st == 0)
            st = queue_enqueue(&sorted, minimum);



        int swapped = first == minimum;
        while (pending.BegQ != NULL) {
            int value = queue_dequeue(&pending);
            if (st != 0)
                continue;
            if (!swapped && value == minimum) {
                value = first;
                swapped = 1;
            }
            st = queue_enqueue(q, value);
        }
    }

    while (sorted.BegQ != NULL) {
        int value = queue_dequeue(&sorted);
        if (st == 0)
            st = queue_enqueue(q, value);
    }
    return st;
}

int quicksort_hoare(Queue *q) {
    if (q == NULL)
        return -1;
    if (q->BegQ == q->EndQ)
        return 0;

    Queue lower = {0};
    Queue equal = {0};
    Queue upper = {0};
    int pivot = queue_dequeue(q);
    int st = queue_enqueue(&equal, pivot);

    while (st == 0 && q->BegQ != NULL) {
        int value = queue_dequeue(q);
        if (value < pivot)
            st = queue_enqueue(&lower, value);
        else if (value > pivot)
            st = queue_enqueue(&upper, value);
        else
            st = queue_enqueue(&equal, value);
    }

    if (st == 0)
        st = quicksort_hoare(&lower);
    if (st == 0)
        st = quicksort_hoare(&upper);

    while (lower.BegQ != NULL) {
        int value = queue_dequeue(&lower);
        if (st == 0)
            st = queue_enqueue(q, value);
    }
    while (equal.BegQ != NULL) {
        int value = queue_dequeue(&equal);
        if (st == 0)
            st = queue_enqueue(q, value);
    }
    while (upper.BegQ != NULL) {
        int value = queue_dequeue(&upper);
        if (st == 0)
            st = queue_enqueue(q, value);
    }
    return st;
}
