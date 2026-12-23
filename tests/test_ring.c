#undef NDEBUG /* tests must never compile their asserts away */
#include <assert.h>

#include "ring.h"

static ring r; /* 1 MiB: too big to put on the stack casually */

static void reset(u64 write_end)
{
    memset(&r, 0, sizeof r);
    r.write_end = write_end;
}

/* Store n bytes starting at 'start', then check position and round trip. */
static void round_trip(u64 start, const u8 *src, size_t n)
{
    u8 dst[16] = {0};
    assert(n <= sizeof dst);

    reset(start);
    ring_store(&r, src, n);
    assert(r.write_end == start + n);

    ring_copy(&r, dst, start, n);
    assert(memcmp(dst, src, n) == 0);
}

static void test_store_copy(void)
{
    const u8 msg[] = {'A', 'B', 'C', 'D', 'E'};

    round_trip(0, msg, 5); /* no wrap */

    round_trip(RING_CAP - 2, msg, 5); /* split 2 + 3 */
    assert(memcmp(r.shrd_buf + RING_CAP - 2, "AB", 2) == 0);
    assert(memcmp(r.shrd_buf, "CDE", 3) == 0);

    round_trip(RING_CAP - 2, msg, 2); /* exact fit */
    assert(memcmp(r.shrd_buf + RING_CAP - 2, "AB", 2) == 0);
    assert(r.shrd_buf[0] == 0); /* nothing spilled over */

    /* a position many laps in, beyond 32 bits */
    round_trip((u64)RING_CAP * 5000 - 2, msg, 5);
}

static void test_space(void)
{
    size_t out = 0;

    reset(10);
    assert(ring_space(&r, 10, &out));
    assert(out == RING_CAP); /* empty */

    assert(ring_space(&r, 6, &out));
    assert(out == RING_CAP - 4);

    out = 123;
    assert(!ring_space(&r, 12, &out)); /* reader ahead of writer */
    assert(out == 123);

    reset(RING_CAP);
    assert(ring_space(&r, 0, &out));
    assert(out == 0); /* exactly full */

    reset((u64)RING_CAP + 1);
    out = 123;
    assert(!ring_space(&r, 0, &out)); /* data already overwritten */
    assert(out == 123);
}

int main()
{
    test_store_copy();
    test_space();
    puts("All ring tests passed.");
    return 0;
}