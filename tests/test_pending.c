#undef NDEBUG
#include <assert.h>
#include <stdio.h>

#include "pending.h"

static void test_push_pop(pending_list *q, client *a)
{
    pending_init(q);
    pending_push(q, a);
    pending_push(q, a); /* duplicate must be ignored */
    assert(q->count == 1);
    assert(a->in_pending);

    assert(pending_pop(q) == a);
    assert(!a->in_pending);
    assert(pending_pop(q) == NULL);
    assert(q->count == 0);
}

static void test_remove(pending_list *q, client *a, client *b, client *c)
{
    pending_init(q);
    pending_push(q, a);
    pending_push(q, b);
    pending_push(q, c);

    pending_remove(q, b);
    assert(q->count == 2);
    assert(!b->in_pending);

    pending_remove(q, b); /* not queued: no effect */
    assert(q->count == 2);

    assert(pending_pop(q) == a);
    assert(pending_pop(q) == c);
    assert(pending_pop(q) == NULL);
}

static void test_wrap(pending_list *q, client *a, client *b, client *c)
{
    pending_init(q);

    /* move pos to the last slot */
    for (int i = 0; i < MAX_CLIENTS - 1; i++)
    {
        pending_push(q, a);
        assert(pending_pop(q) == a);
    }

    /* a sits in the last slot, b and c wrap to 0 and 1 */
    pending_push(q, a);
    pending_push(q, b);
    pending_push(q, c);

    pending_remove(q, b);
    assert(q->count == 2);
    assert(pending_pop(q) == a);
    assert(pending_pop(q) == c);
    assert(pending_pop(q) == NULL);
}

int main(void)
{
    client *a = init_client(-1, 0);
    client *b = init_client(-1, 0);
    client *c = init_client(-1, 0);
    assert(a && b && c);

    pending_list q;
    test_push_pop(&q, a);
    test_remove(&q, a, b, c);
    test_wrap(&q, a, b, c);

    destroy_client(a);
    destroy_client(b);
    destroy_client(c);

    puts("pending: all tests passed");
    return 0;
}
