#include "sort.h"
#include <time.h>

void move_nodes(Queue *src, Queue *dst, int count) {
    for (int i = 0; i < count; i++)
        queue_put_node(dst, queue_take_node(src));
}

void drain(Queue *src, Queue *dst) {
    Node *node;
    while ((node = queue_take_node(src)) != NULL)
        queue_put_node(dst, node);
}

int selection_sort_queue(Queue *q) {
    if (q == NULL)
        return -1;

    Queue sorted = {0};
    int count = queue_size(q);
    if (count < 0)
        return -1;
    for (; count > 0; count--) {
        Node *min = q->head;
        for (Node *node = min->next; node != NULL; node = node->next) {
            if (node->value < min->value)
                min = node;
        }

        for (int i = 0; i < count; i++) {
            Node *node = queue_take_node(q);
            queue_put_node(node == min ? &sorted : q, node);
        }
    }

    drain(&sorted, q);
    return 0;
}

void reverse_queue(Queue *q, int count) {
    if (count < 2)
        return;

    Queue front = {0};
    int half = count / 2;
    move_nodes(q, &front, half);
    reverse_queue(&front, half);
    reverse_queue(q, count - half);
    drain(&front, q);
}

Node *take_from_end(Queue *near, Queue *far, int available) {
    if (queue_is_empty(near)) {
        Queue retained = {0};
        int keep = available / 2;
        move_nodes(far, &retained, keep);
        reverse_queue(far, available - keep);
        drain(far, near);
        drain(&retained, far);
    }
    return queue_take_node(near);
}

int partition(Queue *q, Queue *lower, int count) {
    int remaining = count;
    int lower_count = 0;
    Queue left_scan = {0};
    Queue upper_reversed = {0};
    move_nodes(q, &left_scan, (count - 1) / 2);
    int pivot = q->head->value;
    if (count % 2 == 0)
        queue_put_node(&left_scan, queue_take_node(q));
    reverse_queue(q, count - count / 2);

    Node *left = NULL;
    while (remaining > 1) {
        if (left == NULL)
            left = take_from_end(&left_scan, q, remaining);
        if (left->value < pivot) {
            queue_put_node(lower, left);
            lower_count++;
            remaining--;
            left = NULL;
            continue;
        }

        Node *right = take_from_end(q, &left_scan, remaining - 1);
        if (right->value > pivot) {
            queue_put_node(&upper_reversed, right);
            remaining--;
            continue;
        }

        queue_put_node(lower, right);
        lower_count++;
        queue_put_node(&upper_reversed, left);
        remaining -= 2;
        left = NULL;
    }

    if (remaining == 1) {
        if (left == NULL)
            left = take_from_end(&left_scan, q, remaining);
        if (left->value <= pivot) {
            queue_put_node(lower, left);
            lower_count++;
        } else {
            queue_put_node(&upper_reversed, left);
        }
    }

    reverse_queue(&upper_reversed, count - lower_count);
    drain(&upper_reversed, q);
    return lower_count;
}

void quicksort_hoare_range(Queue *q, int count) {
    Queue prefix = {0};
    Queue suffix_reversed = {0};
    int suffix_count = 0;
    while (count > 1) {
        Queue left = {0};
        int left_count = partition(q, &left, count);
        int right_count = count - left_count;

        if (left_count <= right_count) {
            quicksort_hoare_range(&left, left_count);
            drain(&left, &prefix);
            count = right_count;
        } else {
            quicksort_hoare_range(q, right_count);
            reverse_queue(q, right_count);
            drain(q, &suffix_reversed);
            suffix_count += right_count;
            drain(&left, q);
            count = left_count;
        }
    }
    drain(q, &prefix);
    reverse_queue(&suffix_reversed, suffix_count);
    drain(&suffix_reversed, &prefix);
    drain(&prefix, q);
}

int quicksort_hoare_queue(Queue *q) {
    if (q == NULL)
        return -1;
    int count = queue_size(q);
    if (count < 0)
        return -1;
    quicksort_hoare_range(q, count);
    return 0;
}

double get_monotonic_time_sec(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return -1.0;
    return (double) ts.tv_sec + (double) ts.tv_nsec * 1e-9;
}
