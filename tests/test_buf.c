#undef NDEBUG /* tests must never compile their asserts away */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "buf.h"

/* Position-dependent bytes, so a wrong memmove offset is visible. */
static void fill(in_buf *b, size_t n)
{
    for (size_t i = 0; i < n; i++)
        b->buf[i] = (u8)(i % 251);
    b->len = (u16)n;
}

static void test_in_buf(void)
{
    in_buf b = {0};

    assert(!in_buf_is_full(&b));
    assert(in_buf_can_accumulate(&b, BUF_SIZE));
    assert(!in_buf_can_accumulate(&b, BUF_SIZE + 1));

    fill(&b, BUF_SIZE);
    assert(in_buf_is_full(&b));
    assert(in_buf_can_accumulate(&b, 0));
    assert(!in_buf_can_accumulate(&b, 1));

    assert(in_buf_compact(&b, 0) == 0);
    assert(b.len == BUF_SIZE && b.buf[0] == 0);

    assert(in_buf_compact(&b, 3) == 0);
    assert(b.len == BUF_SIZE - 3);
    for (size_t i = 0; i < b.len; i++)
        assert(b.buf[i] == (u8)((i + 3) % 251));

    /* refused: buffer must be untouched */
    in_buf before = b;
    assert(in_buf_compact(&b, BUF_SIZE) == -1);
    assert(b.len == before.len);
    assert(memcmp(b.buf, before.buf, b.len) == 0);

    /* a huge size must be refused, not truncated */
    size_t huge = 65536;
    assert(in_buf_compact(&b, huge) == -1);

    assert(in_buf_compact(&b, b.len) == 0);
    assert(b.len == 0);
}

static void test_out_buf(void)
{
    out_buf o = {0};

    assert(out_buf_is_idle(&o));
    assert(out_buf_can_accumulate(&o, BUF_SIZE));
    assert(!out_buf_can_accumulate(&o, BUF_SIZE + 1));

    memcpy(o.buf, "ABCDEFGH", 8);
    o.len = 8;
    o.sent = 3;
    assert(!out_buf_is_idle(&o));

    out_buf_compact(&o);
    assert(o.len == 5 && o.sent == 0);
    assert(memcmp(o.buf, "DEFGH", 5) == 0);

    /* compacting again with nothing sent changes nothing */
    out_buf_compact(&o);
    assert(o.len == 5 && o.sent == 0);
    assert(memcmp(o.buf, "DEFGH", 5) == 0);

    o.sent = o.len;
    assert(out_buf_is_idle(&o));
    out_buf_compact(&o);
    assert(o.len == 0 && o.sent == 0);
}

int main(void)
{
    test_in_buf();
    test_out_buf();
    puts("All tests passed.");
    return 0;
}