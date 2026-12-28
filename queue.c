#include "queue.h"
#include <stdlib.h>

typedef struct Elem {
    int value;
    struct Elem *next;
} Elem;

int queue_enqueue(Queue *q, int value) {
    if (q == NULL)
        return -1;

    Elem *p = calloc(1, sizeof(Elem));
    if (p == NULL)
        return -1;

    p->value = value;
    p->next = NULL;
    if (q->BegQ == NULL)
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

int queue_insert_at(Queue *q, int index, int value) {
    if (q == NULL || index < 0)
        return -1;

    Elem *previous = NULL;
    Elem *current = q->BegQ;
    while (index > 0) {
        if (current == NULL)
            return -1;
        previous = current;
        current = current->next;
        index--;
    }
    if (current == NULL)
        return queue_enqueue(q, value);

    Elem *p = calloc(1, sizeof(Elem));
    if (p == NULL)
        return -1;
    p->value = value;
    p->next = current;
    if (previous == NULL)
        q->BegQ = p;
    else
        previous->next = p;
    return 0;
}

int queue_remove_at(Queue *q, int index) {
    if (q == NULL || q->BegQ == NULL || index < 0)
        return -1;
    if (index == 0) {
        queue_dequeue(q);
        return 0;
    }

    Elem *previous = q->BegQ;
    while (index > 1) {
        if (previous->next == NULL)
            return -1;
        previous = previous->next;
        index--;
    }
    Elem *p = previous->next;
    if (p == NULL)
        return -1;
    previous->next = p->next;
    if (p == q->EndQ)
        q->EndQ = previous;
    free(p);
    return 0;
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
