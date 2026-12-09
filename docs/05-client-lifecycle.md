# Client Lifecycle and Slow Clients

A server that accepts many connections also needs a clear policy for connection cleanup and clients that stop making progress.

## 1. Accepting clients

The listening socket is nonblocking and registered with `epoll` using `EPOLLIN | EPOLLET`.

When it receives an event, the server should keep calling `accept()` until no more connections are immediately available.

The accept loop needs to handle `EINTR` by retrying and stop when it reaches `EAGAIN`/`EWOULDBLOCK`. Other errors need to be handled according to whether they are temporary network/resource conditions or actual failures.

Each accepted client socket should also be made nonblocking and registered with `epoll`.

## 2. Tracking clients

Each client needs its own state, including its socket descriptor, input buffer state, outgoing buffer state, and position in the shared message stream.

The server must keep track of which clients are active and ensure that a client is not used after its resources have been released.

## 3. Disconnecting clients

A client may disconnect normally, or an I/O operation may fail.

When a client is removed, the server needs to:

- Remove the socket from `epoll`.
- Close the file descriptor.
- Release any memory owned by that client.
- Remove the client from the active-client tracking structure.
- Ensure that no other part of the server keeps using a pointer to the removed client.

One important design direction is to separate marking a client for removal from actually freeing its resources. This helps avoid freeing a client while another part of the current event-processing pass may still refer to it.

The exact cleanup sequence and ownership rules need to be maintained consistently during implementation.

## 4. Slow clients

A slow client is a client that does not consume messages from the shared buffer quickly enough.

Since each client has its own position, the server can compare that position with the shared buffer's current `write_end`.

The current policy is to calculate:

```text
lag = write_end - client.pos
```

After each processing pass, if a client's lag exceeds 20 KiB, it becomes eligible for removal.

This means the server may not detect the exact moment a client crosses the limit. The check happens after a processing pass, which is an intentional trade-off for now.

## 5. When the shared buffer is nearly full

If the shared buffer approaches its capacity, the server should disconnect the slowest client and reclaim the space that becomes available.

If removing one client is not enough, the server may need to repeat this process until enough space is available.

The server should also apply temporary input backpressure when the shared buffer is close to full, rather than continuing to accept and process data without considering available capacity.

The exact threshold for "close to full", and the mechanics for pausing and resuming input, still need to be specified.

## 6. Things to verify during implementation

- A client is cleaned up exactly once.
- No stale client pointer is used after cleanup.
- A failed write does not leave the client in an inconsistent state.
- A slow client cannot cause unbounded memory growth.
- Removing a client correctly updates the shared-buffer reclamation logic.
- Pausing and resuming input does not cause the edge-triggered event loop to miss data.
