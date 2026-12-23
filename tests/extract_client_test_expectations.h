/*
 * Expected outcomes for extract_client_test_chunks.h.
 *
 * Test preconditions:
 *   - Create one client in NORMAL state.
 *   - Set client.ring_pos = 0 and client.input.len = 0.
 *   - Use a ring with at least 8192 bytes of available capacity.
 *   - Keep enough ring space available; ring_copy() must succeed.
 *   - Feed test_chunks[] in ascending order without resetting the client.
 *
 * Important:
 *   Row 4 leaves 324 'P' bytes in client.input.
 *   Therefore row 5 must be fed in two pieces:
 *       700 bytes, call extract_client()
 *       324 bytes, call extract_client()
 *   Do not append all 1024 bytes of row 5 to the existing 324 bytes.
 *
 * ring_pos is shown as a monotonically increasing logical position.
 */

#ifndef EXTRACT_CLIENT_TEST_EXPECTATIONS_H
#define EXTRACT_CLIENT_TEST_EXPECTATIONS_H

#include <stddef.h>
#include "client.h"
#include "messages.h"
typedef struct
{
    const char *description;
    Result expected_result;
    Read_State expected_rstate;
    size_t expected_input_len;

    /*
     * If expected_input_len is nonzero, all remaining input bytes
     * are expected to equal expected_input_fill.
     * Ignore this field when expected_input_len is zero.
     */
    unsigned char expected_input_fill;

    /* Cumulative logical ring position, assuming initial position 0. */
    u64 expected_ring_pos;

    /* Bytes copied into the ring while processing this test row. */
    size_t ring_bytes_added;

    /* Complete messages copied into the ring while processing this row. */
    size_t messages_accepted;

    /*
     * Number of feed/extract steps needed for this row.
     * Row 5 needs two because row 4 leaves 324 bytes buffered.
     */
    size_t feed_calls;

} ExtractClientExpectation;

static const ExtractClientExpectation
    extract_client_expectations[TEST_CHUNK_COUNT] =
        {
            {"1024 bytes with no newline: clear input and enter DISCARD",
             DONE, DISCARD, 0, 0,
             0, 0, 0, 1},
            {"Leading newline ends discarded data; accept OK and 510 a messages",
             DONE, NORMAL, 0, 0,
             1023, 1023, 511, 1},
            {"One valid message: 1023 payload bytes followed by newline",
             DONE, NORMAL, 0, 0,
             2047, 1024, 1, 1},
            {"384 valid messages; final newline is byte 1024",
             DONE, NORMAL, 0, 0,
             3071, 1024, 384, 1},
            {"Accept 350 messages and retain 324 unterminated P bytes",
             DONE, NORMAL, 324, 'P',
             3771, 700, 350, 1},
            {"Complete the 1024-byte P message, then accept 162 b messages",
             DONE, NORMAL, 0, 0,
             5119, 1348, 163, 2},
            {"1024 bytes with no newline: clear input and enter DISCARD again",
             DONE, DISCARD, 0, 0,
             5119, 0, 0, 1},
            {"End discarded data; accept RECOVER, xy, and 506 c messages",
             DONE, NORMAL, 0, 0,
             6142, 1023, 508, 1}};

#endif /* EXTRACT_CLIENT_TEST_EXPECTATIONS_H */
