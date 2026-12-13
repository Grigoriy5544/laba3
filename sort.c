#include "sort.h"
#include <time.h>

void move_nodes(Queue *src, Queue *dst, size_t count) {
    for (size_t i = 0; i < count; i++)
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
    for (size_t count = queue_size(q); count > 0; count--) {
        Node *min = q->head;
        for (Node *node = min->next; node != NULL; node = node->next) {
            if (node->value < min->value)
                min = node;
        }

        for (size_t i = 0; i < count; i++) {
            Node *node = queue_take_node(q);
            queue_put_node(node == min ? &sorted : q, node);
        }
    }

    drain(&sorted, q);
    return 0;
}

Node *node_at(Queue *q, size_t index) {
    Node *node = q->head;
    for (size_t i = 0; i < index; i++)
        node = node->next;
    return node;
}

void reverse_queue(Queue *q) {
    if (queue_size(q) < 2)
        return;

    Queue front = {0};
    move_nodes(q, &front, queue_size(q) / 2);
    reverse_queue(&front);
    reverse_queue(q);
    drain(&front, q);
}

Node *take_from_end(Queue *near, Queue *far) {
    if (queue_is_empty(near)) {
        Queue retained = {0};
        move_nodes(far, &retained, queue_size(far) / 2);
        reverse_queue(far);
        drain(far, near);
        drain(&retained, far);
    }
    return queue_take_node(near);
}

void partition(Queue *q, Queue *lower) {
    size_t remaining = queue_size(q);
    long long pivot = node_at(q, (remaining - 1) / 2)->value;
    Queue left_scan = {0};
    Queue upper_reversed = {0};
    move_nodes(q, &left_scan, remaining / 2);
    reverse_queue(q);

    Node *left = NULL;
    while (remaining > 1) {
        if (left == NULL)
            left = take_from_end(&left_scan, q);
        if (left->value < pivot) {
            queue_put_node(lower, left);
            remaining--;
            left = NULL;
            continue;
        }

        Node *right = take_from_end(q, &left_scan);
        if (right->value > pivot) {
            queue_put_node(&upper_reversed, right);
            remaining--;
            continue;
        }

        queue_put_node(lower, right);
        queue_put_node(&upper_reversed, left);
        remaining -= 2;
        left = NULL;
    }

    if (remaining == 1) {
        if (left == NULL)
            left = take_from_end(&left_scan, q);
        queue_put_node(left->value <= pivot ? lower : &upper_reversed, left);
    }

    reverse_queue(&upper_reversed);
    drain(&upper_reversed, q);
}

void quicksort_hoare_range(Queue *q) {
    Queue prefix = {0};
    Queue suffix_reversed = {0};
    while (queue_size(q) > 1) {
        Queue left = {0};
        partition(q, &left);

        if (queue_size(&left) <= queue_size(q)) {
            quicksort_hoare_range(&left);
            drain(&left, &prefix);
        } else {
            quicksort_hoare_range(q);
            reverse_queue(q);
            drain(q, &suffix_reversed);
            drain(&left, q);
        }
    }
    drain(q, &prefix);
    reverse_queue(&suffix_reversed);
    drain(&suffix_reversed, &prefix);
    drain(&prefix, q);
}

int quicksort_hoare_queue(Queue *q) {
    if (q == NULL)
        return -1;
    quicksort_hoare_range(q);
    return 0;
}

double get_monotonic_time_sec(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return -1.0;
    return (double) ts.tv_sec + (double) ts.tv_nsec * 1e-9;
}
