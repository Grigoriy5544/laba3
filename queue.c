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

int queue_copy(const Queue *src, Queue *dst) {
    if (src == NULL || dst == NULL) return -1;
    if (src == dst) return 0;

    Queue tmp;
    queue_init(&tmp);

    const Node *p = src->head;
    while (p != NULL) {
        if (queue_enqueue(&tmp, p->value) != 0) {
            queue_clear(&tmp);
            return -1;
        }
        p = p->next;
    }

    queue_clear(dst);
    *dst = tmp;
    return 0;
}

static Node *get_node_at(const Queue *q, size_t index) {
    if (q == NULL || index >= q->size) return NULL;

    Node *node = NULL;
    if (index < q->size / 2) {
        node = q->head;
        for (size_t i = 0; i < index; i++)
            node = node->next;
    } else {
        node = q->tail;
        for (size_t i = q->size - 1; i > index; i--)
            node = node->prev;
    }
    return node;
}

// вставка элемента в очередь по index
int queue_insert_at(Queue *q, size_t index, long long value) {
    if (q == NULL || index > q->size) return -1;

    if (index == q->size) return queue_enqueue(q, value);

    Node *node = malloc(sizeof(Node));
    if (node == NULL) return -1;
    node->value = value;

    if (index == 0) {
        node->prev = NULL;
        node->next = q->head;
        q->head->prev = node;
        q->head = node;
        q->size++;
        return 0;
    }

    Node *target = get_node_at(q, index);
    if (target == NULL) {
        free(node);
        return -1;
    }
    Node *prev_node = target->prev;
    node->prev = prev_node;
    node->next = target;
    prev_node->next = node;
    target->prev = node;
    q->size++;
    return 0;
}

// удаление элемента из очереди по index
int queue_remove_at(Queue *q, size_t index, long long *out) {
    if (q == NULL || queue_is_empty(q) || index >= q->size) return -1;

    if (index == 0) return queue_dequeue(q, out);

    Node *target = get_node_at(q, index);
    if (target == NULL) return -1;
    if (out != NULL) *out = target->value;
    target->prev->next = target->next;
    if (target->next != NULL) target->next->prev = target->prev;
    else q->tail = target->prev;
    free(target);
    q->size--;
    return 0;
}

// изменение value элемента в очереди по index
int queue_edit_at(Queue *q, size_t index, long long new_value) {
    if (q == NULL || queue_is_empty(q) || index >= q->size) return -1;

    Node *target = get_node_at(q, index);
    if (target == NULL) return -1;
    target->value = new_value;

    return 0;
}

// меняет два узла местами
void queue_swap_nodes(Queue *q, Node *a, Node *b) {
    if (q == NULL || a == NULL || b == NULL || a == b) return;

    Node *tmp_prev = a->prev;
    Node *tmp_next = a->next;
    a->prev = b->prev;
    a->next = b->next;
    b->prev = tmp_prev;
    b->next = tmp_next;

    if (a->prev == a) {
        a->prev = b;
        b->next = a;
    } else if (b->prev == b) {
        b->prev = a;
        a->next = b;
    }

    if (a->prev != NULL) a->prev->next = a;
    else q->head = a;
    if (a->next != NULL) a->next->prev = a;
    else q->tail = a;
    if (b->prev != NULL) b->prev->next = b;
    else q->head = b;
    if (b->next != NULL) b->next->prev = b;
    else q->tail = b;
}
