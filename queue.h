#ifndef SEM1LABA3_QUEUE_H
#define SEM1LABA3_QUEUE_H
#include <stddef.h>

typedef struct Node {
    long long value;
    struct Node *next;
} Node;

typedef struct {
    Node *head;
    Node *tail;
    size_t size;
} Queue;

void queue_init(Queue *q);
int queue_is_empty(Queue *q);
size_t queue_size(Queue *q);
void queue_clear(Queue *q);
int queue_enqueue(Queue *q, long long value);
int queue_dequeue(Queue *q, long long *out);
int queue_copy(Queue *src, Queue *dst);
Node *queue_take_node(Queue *q);
void queue_put_node(Queue *q, Node *node);

#endif
