#include "queue.h"
#include <stdlib.h>

typedef struct Node {
    int value;
    struct Node *next;
} Node;

void queue_init(Queue *q) {
    if (q != NULL) {
        q->head = NULL;
        q->tail = NULL;
    }
}

int queue_is_empty(Queue *q) {
    return q == NULL || q->head == NULL;
}

int queue_enqueue(Queue *q, int value) {
    if (q == NULL)
        return -1;

    Node *node = calloc(1, sizeof(Node));
    if (node == NULL)
        return -1;

    node->value = value;
    node->next = NULL;
    if (queue_is_empty(q))
        q->head = node;
    else
        q->tail->next = node;
    q->tail = node;
    return 0;
}

int queue_dequeue(Queue *q, int *out) {
    if (queue_is_empty(q))
        return -1;

    Node *first = q->head;
    if (out != NULL)
        *out = first->value;
    q->head = first->next;
    if (q->head == NULL)
        q->tail = NULL;
    free(first);
    return 0;
}

int queue_transfer(Queue *src, Queue *dst, int *out) {
    if (queue_is_empty(src) || dst == NULL)
        return -1;

    Node *first = src->head;
    src->head = first->next;
    if (src->head == NULL)
        src->tail = NULL;

    first->next = NULL;
    if (queue_is_empty(dst))
        dst->head = first;
    else
        dst->tail->next = first;
    dst->tail = first;

    if (out != NULL)
        *out = first->value;
    return 0;
}

void queue_clear(Queue *q) {
    while (!queue_is_empty(q))
        queue_dequeue(q, NULL);
}
