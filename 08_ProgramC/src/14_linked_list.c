/*
 * Topic 14 - Linked list
 * ----------------------
 * Concepts:
 *   - Nodes allocated on the heap, each pointing to the next
 *   - Insert at front O(1), search O(n), delete needs the previous node
 *   - Pointer-to-pointer trick removes the "special case" for the head
 *   - Free every node exactly once
 *
 *   head
 *    |
 *    v
 *   +----+---+    +----+---+    +----+------+
 *   | 10 | o-+--->| 20 | o-+--->| 30 | NULL |
 *   +----+---+    +----+---+    +----+------+
 */
#include "topics.h"
#include <stdlib.h>

typedef struct Node {
    int value;
    struct Node *next;
} Node;

static int push_front(Node **head, int v)
{
    Node *n = malloc(sizeof *n);
    if (!n) return 0;
    n->value = v;
    n->next = *head;
    *head = n;
    return 1;
}

static int push_back(Node **head, int v)
{
    Node *n = malloc(sizeof *n);
    if (!n) return 0;
    n->value = v;
    n->next = NULL;
    while (*head) head = &(*head)->next;     /* walk to the last 'next' field */
    *head = n;
    return 1;
}

static int remove_value(Node **head, int v)
{
    while (*head) {
        if ((*head)->value == v) {
            Node *dead = *head;
            *head = dead->next;              /* works for head and middle nodes alike */
            free(dead);
            return 1;
        }
        head = &(*head)->next;
    }
    return 0;
}

static void reverse(Node **head)
{
    Node *prev = NULL, *cur = *head;
    while (cur) {
        Node *next = cur->next;
        cur->next = prev;
        prev = cur;
        cur = next;
    }
    *head = prev;
}

static int to_string(const Node *n, char *buf, size_t size)
{
    int used = 0;
    buf[0] = '\0';
    for (; n && (size_t)used < size; n = n->next)
        used += snprintf(buf + used, size - (size_t)used, "%d%s", n->value, n->next ? " -> " : "");
    return used;
}

static void free_list(Node **head)
{
    while (*head) {
        Node *next = (*head)->next;
        free(*head);
        *head = next;
    }
}

void topic_14_linked_list(void)
{
    Node *list = NULL;
    char buf[128];

    title("14 Linked list");
    push_back(&list, 20);
    push_back(&list, 30);
    push_front(&list, 10);
    to_string(list, buf, sizeof buf);
    printf("  built:    %s\n", buf);
    EXPECT(list && list->value == 10 && list->next->next->value == 30);

    remove_value(&list, 20);
    to_string(list, buf, sizeof buf);
    printf("  removed:  %s\n", buf);
    EXPECT(list->next->value == 30);

    push_back(&list, 40);
    reverse(&list);
    to_string(list, buf, sizeof buf);
    printf("  reversed: %s\n", buf);
    EXPECT(list->value == 40);

    free_list(&list);
    EXPECT(list == NULL);
}
