#include "queue.h"
#include <stdlib.h>

typedef struct Elem {
    int value;
    struct Elem *next;
} Elem;

int queue_is_empty(Queue *q) {
    return q == NULL || q->BegQ == NULL;
}

int queue_enqueue(Queue *q, int value) {
    if (q == NULL)
        return -1;

    Elem *p = calloc(1, sizeof(Elem));
    if (p == NULL)
        return -1;

    p->value = value;
    p->next = NULL;
    if (queue_is_empty(q))
        q->BegQ = p;
    else
        q->EndQ->next = p;
    q->EndQ = p;
    return 0;
}

int queue_dequeue(Queue *q) {
    Elem *p = q->BegQ;
    int value = p->value;
    q->BegQ = p->next;
    if (q->BegQ == NULL)
        q->EndQ = NULL;
    free(p);
    return value;
}

void queue_clear(Queue *q) {
    while (!queue_is_empty(q))
        queue_dequeue(q);
}

int queue_set_at(Queue *q, int index, int value) {
    if (q == NULL || index < 0)
        return -1;

    Elem *element = q->BegQ;
    while (element != NULL && index > 0) {
        element = element->next;
        index--;
    }
    if (element == NULL)
        return -1;

    element->value = value;
    return 0;
}
