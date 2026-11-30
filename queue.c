#include "queue.h"

#include <stdlib.h>


void queue_init(Queue *q) {
    if (q != NULL) {
        q->head = NULL;
        q->tail = NULL;
        q->size = 0;
    }
}

int queue_is_empty(const Queue *q) {
    if (q == NULL || q->head == NULL || q->size == 0) return 1;
    return 0;
}

void queue_clear(Queue *q) {
    if (q == NULL) return;

    Node *p = q->head;

    while (p != NULL) {
        Node *next = p->next;
        free(p);
        p = next;
    }

    q->head = NULL;
    q->tail = NULL;
    q->size = 0;
}