#ifndef SEM1LABA3_QUEUE_H
#define SEM1LABA3_QUEUE_H

typedef struct Node {
    int value;
    struct Node *next;
} Node;

typedef struct {
    Node *head;
    Node *tail;
} Queue;

void queue_init(Queue *q);
int queue_is_empty(Queue *q);
int queue_size(Queue *q);
void queue_clear(Queue *q);
int queue_enqueue(Queue *q, int value);
int queue_dequeue(Queue *q, int *out);
int queue_copy(Queue *src, Queue *dst);
Node *queue_take_node(Queue *q);
void queue_put_node(Queue *q, Node *node);

#endif
