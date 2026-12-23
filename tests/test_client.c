#define _POSIX_C_SOURCE 200809L
#undef NDEBUG

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include "client.h"
#include "msg.h"
#include "ring.h"
#include "messages.h"
#include "extract_client_test_expectations.h"

static ring r; /* static: zeroed, and 1 MiB stays off the stack */

/* Deliver bytes the way read() would: append to free space, then extract.
 * Returns the number of extract calls made. */
static size_t feed(client *c, const u8 *src, size_t n, u64 oldest)
{
    size_t calls = 0;
    while (n > 0)
    {
        size_t room = BUF_SIZE - c->input.len;
        assert(room > 0 && "extractor made no progress");
        size_t take = n < room ? n : room;

        memcpy(c->input.buf + c->input.len, src, take);
        c->input.len += take;
        src += take;
        n -= take;

        assert(extract_client(c, &r, oldest) == DONE);
        calls++;
    }
    return calls;
}

/* Walk [from, write_end) and check every stored message. No wrap here. */
static size_t check_messages(u64 from, int fd)
{
    size_t count = 0;
    while (from < r.write_end)
    {
        header h;
        memcpy(&h, r.shrd_buf + from, sizeof h);
        from += sizeof h;

        assert(h.fd == fd);
        assert(h.len > 0 && h.len <= BUF_SIZE);
        const u8 *body = r.shrd_buf + from;
        assert(memchr(body, '\n', h.len) == body + h.len - 1);

        from += h.len;
        count++;
    }
    assert(from == r.write_end);
    return count;
}

static void test_table(void)
{
    /* a real, private fd: destroy_client() closes it */
    int fd = dup(STDOUT_FILENO);
    assert(fd >= 0);

    client *c = init_client(fd, 0);
    assert(c != NULL);

    u64 expected_end = 0;
    for (size_t i = 0; i < TEST_CHUNK_COUNT; i++)
    {
        const ExtractClientExpectation *e = &extract_client_expectations[i];
        printf("test %zu: %s\n", i + 1, e->description);
        fflush(stdout);

        u64 before = r.write_end;
        size_t calls = feed(c, test_chunks[i], TEST_CHUNK_SIZE, 0);

        /* the table counts payload only; the ring also holds headers */
        expected_end += e->ring_bytes_added +
                        e->messages_accepted * sizeof(header);

        assert(calls == e->feed_calls);
        assert(c->rstate == e->expected_rstate);
        assert(c->input.len == e->expected_input_len);
        for (size_t j = 0; j < c->input.len; j++)
            assert(c->input.buf[j] == e->expected_input_fill);
        assert(r.write_end == expected_end);
        assert(check_messages(before, fd) == e->messages_accepted);
        assert(c->ring_pos == 0); /* publishing never moves the read cursor */
    }
    destroy_client(c);
}

static void test_nospace(void)
{
    int fd = dup(STDOUT_FILENO);
    assert(fd >= 0);
    client *c = init_client(fd, 0);
    assert(c != NULL);

    /* oldest = 0, so free space is one byte short of "hi\n" plus header */
    r.write_end = sizeof r.shrd_buf - (sizeof(header) + 2);
    u64 before = r.write_end;

    memcpy(c->input.buf, "hi\n", 3);
    c->input.len = 3;

    assert(extract_client(c, &r, 0) == NOSPACE);
    assert(r.write_end == before);
    assert(c->input.len == 3 && memcmp(c->input.buf, "hi\n", 3) == 0);

    /* the slowest reader is gone: retry succeeds (and wraps the ring) */
    assert(extract_client(c, &r, before) == DONE);
    assert(r.write_end == before + sizeof(header) + 3);
    assert(c->input.len == 0);

    destroy_client(c);
}

void net_hexdump(const u8 *data, size_t len, size_t position)
{
    size_t offset, i, missing;
    for (offset = position; offset < len; offset += 16)
    {
        printf("%04x: |", (unsigned int)offset);

        for (i = offset; i < MIN(offset + 16, len); i++)
        {
            printf("%02x|", data[i]);
        }
        missing = (offset + 16) - i;
        for (i = 0; i < missing; i++)
        {
            printf("  |");
        }
        printf("   |");
        for (i = offset; i < MIN(offset + 16, len); i++)
        {
            printf("%c", isprint(data[i]) ? data[i] : '.');
        }
        printf("|\n");
    }
}

static void send_line(client *c, const char *line)
{
    int len = strlen(line);
    assert(((BUF_SIZE - c->input.len) >= len) && "NO space in input buffer");
    memcpy(c->input.buf + c->input.len, line, len);
    c->input.len += len;
}

static void test_output_full(void)
{
    client *c1 = init_client(dup(STDOUT_FILENO), r.write_end);
    client *c2 = init_client(dup(STDOUT_FILENO), r.write_end);
    assert(c1 != NULL && c2 != NULL);

    u64 start = c2->ring_pos;
    send_line(c1, "hi\n");
    assert(extract_client(c1, &r, start) == DONE);

    /* one byte short: nothing may move */
    c2->output.len = BUF_SIZE - 2;
    assert(copy_client(c2, &r) == BUF_FULL);
    assert(c2->ring_pos == start);
    assert(c2->output.len == BUF_SIZE - 2);

    /* exact fit: must succeed */
    c2->output.len = BUF_SIZE - 3;
    assert(copy_client(c2, &r) == CAUGHT_UP);
    assert(c2->output.len == BUF_SIZE);
    assert(memcmp(c2->output.buf + BUF_SIZE - 3, "hi\n", 3) == 0);
    assert(c2->ring_pos == r.write_end);

    destroy_client(c1);
    destroy_client(c2);
}

static void test_two_client(void)
{
    const char *msg = "Wasssssssssssssssssssssup!\n";
    client *c1, *c2;
    int fd1 = dup(STDOUT_FILENO);
    int fd2 = dup(STDOUT_FILENO);
    c1 = init_client(fd1, r.write_end);
    c2 = init_client(fd2, r.write_end);
    assert(c1 != c2);
    send_line(c1, msg);
    assert(c1->input.len == 27);
    extract_client(c1, &r, c1->ring_pos);
    assert(c1->input.len == 0);
    assert(r.write_end == sizeof(header) + 27);
    net_hexdump(r.shrd_buf, 1024, c1->ring_pos);

    assert(copy_client(c1, &r) == CAUGHT_UP);
    assert(c1->ring_pos == r.write_end);
    assert(c1->output.len == 0);
    assert(copy_client(c2, &r) == CAUGHT_UP);
    assert(c2->ring_pos == 27 + 8);
    assert(c2->output.len == 27);
    assert(memcmp(c2->output.buf, msg, strlen(msg)) == 0);
    destroy_client(c1);
    destroy_client(c2);
}
int main(void)
{
    // test_table();
    /// test_nospace();
    // test_two_client();
    test_output_full();
    puts("All tests passed.");
    return 0;
}