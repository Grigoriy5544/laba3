#include "queue.h"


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
