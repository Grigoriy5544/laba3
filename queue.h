#ifndef SEM1LABA3_QUEUE_H
#define SEM1LABA3_QUEUE_H
#include <stddef.h>

typedef struct Node {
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
void queue_clear(Queue *q);
int queue_enqueue(Queue *q, long long value);
int queue_dequeue(Queue *q, long long *out);
int queue_copy(const Queue *src, Queue *dst);
int queue_insert_at(Queue *q, size_t index, long long value);
int queue_remove_at(Queue *q, size_t index, long long *out);
int queue_edit_at(Queue *q, size_t index, long long new_value);
void queue_swap_nodes(Queue *q, Node *a, Node *b);

#endif
