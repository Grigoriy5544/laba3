#ifndef SEM1LABA3_QUEUE_H
#define SEM1LABA3_QUEUE_H

typedef struct {
    struct Node *head;
    struct Node *tail;
} Queue;

void queue_init(Queue *q);
int queue_is_empty(Queue *q);
int queue_enqueue(Queue *q, int value);
int queue_dequeue(Queue *q, int *out);
int queue_transfer(Queue *src, Queue *dst, int *out);
void queue_clear(Queue *q);

#endif
