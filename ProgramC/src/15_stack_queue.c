/*
 * Topic 15 - Stack and queue
 * --------------------------
 * Concepts:
 *   - Stack: LIFO (last in, first out): push / pop / peek. Used for undo, parsing, call stack.
 *   - Queue: FIFO (first in, first out). A ring buffer is the classic embedded queue
 *     (UART receive buffer, CAN message queue): fixed memory, no malloc.
 *
 *   Stack:  push 1,2,3 -> [1 2 3] <- top     pop -> 3
 *
 *   Ring buffer (capacity 4):
 *        head (read)      tail (write)
 *          v                v
 *        +----+----+----+----+
 *        | A  | B  | C  |    |    indexes wrap: (i + 1) % CAPACITY
 *        +----+----+----+----+
 */
#include "topics.h"
#include <string.h>

#define STACK_MAX 32
typedef struct { char data[STACK_MAX]; int top; } CharStack;

static int  push(CharStack *s, char c) { if (s->top == STACK_MAX) return 0; s->data[s->top++] = c; return 1; }
static int  pop(CharStack *s, char *c) { if (s->top == 0) return 0; *c = s->data[--s->top]; return 1; }

static int balanced(const char *text)
{
    CharStack s = { { 0 }, 0 };
    char c;
    for (; *text; text++) {
        if (*text == '(' || *text == '[' || *text == '{') {
            if (!push(&s, *text)) return 0;
        } else if (*text == ')' || *text == ']' || *text == '}') {
            char want = *text == ')' ? '(' : *text == ']' ? '[' : '{';
            if (!pop(&s, &c) || c != want) return 0;
        }
    }
    return s.top == 0;
}

#define RB_CAP 4
typedef struct { int buf[RB_CAP]; unsigned head, tail, count; } Ring;

static int rb_put(Ring *r, int v)
{
    if (r->count == RB_CAP) return 0;               /* full: caller decides (drop / overwrite) */
    r->buf[r->tail] = v;
    r->tail = (r->tail + 1) % RB_CAP;
    r->count++;
    return 1;
}

static int rb_get(Ring *r, int *v)
{
    if (r->count == 0) return 0;
    *v = r->buf[r->head];
    r->head = (r->head + 1) % RB_CAP;
    r->count--;
    return 1;
}

void topic_15_stack_queue(void)
{
    Ring r;
    int v, ok, order[6], n = 0, i;

    title("15 Stack and queue");

    sub("stack: balanced brackets");
    printf("  \"{a[b](c)}\" -> %d,  \"(]\" -> %d,  \"((\" -> %d\n", balanced("{a[b](c)}"), balanced("(]"), balanced("(("));
    EXPECT(balanced("{a[b](c)}") && !balanced("(]") && !balanced("(("));

    sub("ring buffer queue");
    memset(&r, 0, sizeof r);
    for (i = 1; i <= 4; i++) rb_put(&r, i);
    ok = rb_put(&r, 5);
    printf("  put 1..4, put 5 when full -> %s\n", ok ? "accepted" : "rejected");
    EXPECT(!ok);
    rb_get(&r, &v); order[n++] = v;
    rb_get(&r, &v); order[n++] = v;
    rb_put(&r, 5); rb_put(&r, 6);                    /* indexes wrap around */
    while (rb_get(&r, &v)) order[n++] = v;
    printf("  output order:");
    for (i = 0; i < n; i++) printf(" %d", order[i]);
    printf("\n");
    EXPECT(n == 6 && order[0] == 1 && order[5] == 6);
}
