#ifndef SEM1LABA3_QUEUE_H
#define SEM1LABA3_QUEUE_H

typedef struct {
    struct Elem *BegQ;
    struct Elem *EndQ;
} Queue;

int queue_enqueue(Queue *q, int value);
int queue_dequeue(Queue *q);

int queue_insert_at(Queue *q, int index, int value);
int queue_remove_at(Queue *q, int index);
int queue_set_at(Queue *q, int index, int value);

#endif
