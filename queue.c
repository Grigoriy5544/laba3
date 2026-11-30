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

// добавление элемента в конец очереди
int queue_enqueue(Queue *q, long long value) {
    if (q == NULL) return -1;

    Node *node = malloc(sizeof(struct Node));
    if (node == NULL) return -1;

    node->value = value;
    node->prev = q->tail;
    node->next = NULL;

    if (q->tail != NULL) {
        q->tail->next = node;
    } else {
        q->head = node;
    }

    q->tail = node;
    q->size++;
    return 0;
}

// удаление элемента из начала очереди
int queue_dequeue(Queue *q, long long *out) {
    if (q == NULL || queue_is_empty(q)) return -1;

    Node *p = q->head;

    if (out != NULL) *out = p->value;

    q->head = p->next;
    if (q->head != NULL) q->head->prev = NULL;
    else q->tail = NULL;

    free(p);
    q->size--;
    return 0;
}
