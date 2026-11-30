#include "sort.h"

int selection_sort_queue(Queue *q) {
    if (q == NULL) return -1;
    if (q->size < 2) return 0;

    Node *cur = q->head;
    while (cur != NULL && cur->next != NULL) {
        Node *min_node = cur;
        for (Node *scan = cur->next; scan != NULL; scan = scan->next) {
            if (min_node->value > scan->value)
                min_node = scan;
        }
        if (min_node != cur) {
            queue_swap_nodes(q, cur, min_node);
            cur = min_node->next;
        } else {
            cur = cur->next;
        }
    }
    return 0;
}
