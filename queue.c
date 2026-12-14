#include "queue.h"

#include <stdlib.h>

void queue_init(Queue *q) {
    if (q != NULL) {
        q->head = NULL;
        q->tail = NULL;
    }
}

int queue_is_empty(Queue *q) {
    return q == NULL || q->head == NULL;
}

size_t queue_size(Queue *q) {
    if (q == NULL)
        return 0;

    size_t count = 0;
    for (Node *node = q->head; node != NULL; node = node->next)
        count++;
    return count;
}

void queue_put_node(Queue *q, Node *node) {
    node->next = NULL;
    if (q->tail != NULL)
        q->tail->next = node;
    else
        q->head = node;
    q->tail = node;
}

Node *queue_take_node(Queue *q) {
    if (queue_is_empty(q))
        return NULL;

    Node *node = q->head;
    q->head = node->next;
    if (q->head == NULL)
        q->tail = NULL;
    node->next = NULL;
    return node;
}

void queue_clear(Queue *q) {
    Node *node;
    while ((node = queue_take_node(q)) != NULL)
        free(node);
}

int queue_enqueue(Queue *q, long long value) {
    if (q == NULL)
        return -1;

    Node *node = malloc(sizeof(Node));
    if (node == NULL)
        return -1;

    node->value = value;
    queue_put_node(q, node);
    return 0;
}

int queue_dequeue(Queue *q, long long *out) {
    Node *node = queue_take_node(q);
    if (node == NULL)
        return -1;

    if (out != NULL)
        *out = node->value;
    free(node);
    return 0;
}

int queue_copy(Queue *src, Queue *dst) {
    if (src == NULL || dst == NULL)
        return -1;
    if (src == dst)
        return 0;

    Queue copy = {0};
    for (Node *node = src->head; node != NULL; node = node->next) {
        if (queue_enqueue(&copy, node->value) != 0) {
            queue_clear(&copy);
            return -1;
        }
    }

    queue_clear(dst);
    *dst = copy;
    return 0;
}
