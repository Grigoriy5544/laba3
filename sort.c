#include "sort.h"
#include <time.h>

int selection_sort_queue(Queue *q) {
    if (q == NULL) return -1;
    if (q->size < 2) return 0;

    Node *cur = q->head;
    while (cur->next != NULL) {
        Node *min_node = cur;
        for (Node *scan = cur->next; scan != NULL; scan = scan->next) {
            if (min_node->value > scan->value)
                min_node = scan;
        }
        if (min_node != cur) {
            queue_swap_nodes(q, cur, min_node);
            cur = min_node->next;
        } else
            cur = cur->next;
    }
    return 0;
}

static void quicksort_hoare_range(Queue *q, Node *low, Node *high, long long l, long long r) {
    while (l < r) {
        Node *before_l = low->prev;
        Node *after_r = high->next;

        Node *mid_node = low;
        long long mid_offset = (r - l) / 2;
        for (long long k = 0; k < mid_offset; k++)
            mid_node = mid_node->next;

        long long pivot = mid_node->value;

        long long i = l;
        long long j = r;
        Node *pi = low;
        Node *pj = high;

        while (1) {
            while (pi->value < pivot) {
                pi = pi->next;
                i++;
            }
            while (pj->value > pivot) {
                pj = pj->prev;
                j--;
            }
            if (i >= j)
                break;

            queue_swap_nodes(q, pi, pj);

            Node *tmp = pi;
            pi = pj;
            pj = tmp;

            pi = pi->next;
            i++;
            pj = pj->prev;
            j--;
        }

        Node *new_low = (before_l != NULL) ? before_l->next : q->head;
        Node *new_high = (after_r != NULL) ? after_r->prev : q->tail;
        Node *left_end = pj;
        Node *right_start = pj->next;

        long long left_len = j - l + 1;
        long long right_len = r - j;
        if (left_len < right_len) {
            if (l < j)
                quicksort_hoare_range(q, new_low, left_end, l, j);

            low = right_start;
            high = new_high;
            l = j + 1;
        } else {
            if (j + 1 < r)
                quicksort_hoare_range(q, right_start, new_high, j + 1, r);

            low = new_low;
            high = left_end;
            r = j;
        }
    }
}

int quicksort_hoare_queue(Queue *q) {
    if (q == NULL) return -1;
    if (q->size < 2) return 0;

    quicksort_hoare_range(q, q->head, q->tail, 0, (long long) q->size - 1);
    return 0;
}

double get_monotonic_time_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double) ts.tv_sec + (double) ts.tv_nsec * 1e-9;
}