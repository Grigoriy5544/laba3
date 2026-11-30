#ifndef SEM1LABA3_QUEUE_H
#define SEM1LABA3_QUEUE_H
#include <stddef.h>

typedef struct {
    long long value;
    struct Node *prev;
    struct Node *next;
} Node;

typedef struct {
    Node *head;
    Node *tail;
    size_t size;
} Queue;

void queue_init(Queue *q);
int queue_is_empty(const Queue *q);

#endif
