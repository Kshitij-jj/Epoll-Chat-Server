# Design

## Invariants

These facts must hold whenever no handler is mid-update.
Every function is checked against this list.

1. **Counters never exceed `write_end`.**
   `write_end` is the total number of bytes published to the shared buffer.
   A client's counter is the number of bytes it has taken from it. A client
   cannot take bytes that were never published.

2. **File descriptors close only at the safe point.**
   Handlers mark a client for removal and nothing more. Closing mid-pass can
   leave a stale pointer or a reused fd in a later step of the same pass.

3. **`in_pending` is set iff the client is in the pending list, exactly once.**
   A client is listed when it has work that no epoll event will announce:
   unread input after its budget ran out, or unsent output. One entry per
   client keeps the list bounded and the service fair.

4. **`blocked` is set iff EPOLLOUT is registered for the client.**
   A client becomes blocked when `write()` returns EAGAIN. We register
   EPOLLOUT and wait. These are one fact in two places, so they change together.

5. **A blocked client gets no write turn from the pending list.**
   Only the EPOLLOUT event clears `blocked` and runs the write loop. Writing
   to a blocked client only produces another EAGAIN.

6. **The output buffer holds at most one partly-sent tail followed by whole
   messages, starts at `buf[0]`, and `len <= 1024`.**
   Leftover bytes are compacted to the front once, when the write loop exits.
   Bytes go out once and in order, so the client's stream stays intact.

7. **Counters and the tail always sit on message boundaries.**
   Publishing appends whole messages, counters advance by whole messages,
   and eviction moves the tail to the smallest counter. A client that
   started mid-message would send garbage.

8. **New clients only see Messages Published after their arrival time.**
   This approach helps us to make our architecture clean and benficial later when
   we make `fd` as our client id.
