# Architecture and Design Notes

This document records the current design direction. Some details are still open, so I will update this as the design becomes clearer.

## 1. Event-driven server

The server will use a single process with an `epoll` instance to monitor the listening socket and connected client sockets.

The basic idea is that the server waits for events and handles the file descriptor associated with each event. It should not block while waiting for one client to send or receive data.

All sockets involved in client communication will be nonblocking.

## 2. Edge-triggered events

I am using `EPOLLET` because I want to understand and work with edge-triggered notification.

There is an important consequence: receiving an event does not mean that only one read or write operation should be attempted. The handler must continue performing the relevant I/O until it reaches `EAGAIN` or `EWOULDBLOCK`, or encounters another condition that requires it to stop.

For reading, the general behavior is:

- Keep reading while there is space in the input buffer.
- If `read()` returns a positive value, account for those bytes.
- If it returns `-1` with `EINTR`, retry.
- If it returns `-1` with `EAGAIN` or `EWOULDBLOCK`, the socket has no more data available for now.
- If it returns zero, the peer has closed its sending side.
- Other errors need to be handled as failures.

The output side has its own requirements, especially when `write()` sends fewer bytes than requested. That is documented separately.

## 3. High-level data flow

The current design separates receiving input, processing complete messages, storing messages for broadcast, and sending data to clients.

```text
Client socket
     |
     v
Per-client input buffer
     |
     v
Message processing
     |
     v
Shared message buffer
     |
     v
Per-client outgoing buffer
     |
     v
Client socket
```

The input buffer belongs to one client. The shared message buffer stores messages that need to be consumed by connected clients. Each client has its own outgoing buffer because clients can receive data at different speeds.

## 4. Current data structure direction

The current design uses:

- A fixed-size input buffer for each client.
- A global 64 KiB circular message buffer.
- Message descriptors/metadata associated with the shared message buffer.
- A fixed-size linear outgoing buffer for each client.
- Positions that track how much of the shared message stream each client has consumed and how much of its outgoing data has been sent.

The exact structures and their invariants still need to be worked out carefully before implementation.

## 5. Important design principle

A client must not be allowed to hold up the entire server just because it is slow to receive data.

The shared message buffer is limited, and each client's progress through it can be different. The server therefore needs a policy for detecting clients that are falling too far behind. The current policy is documented in `05-client-lifecycle.md`.

## 6. What is still open

This is a design record, not a finished implementation specification. In particular, the exact shared-buffer insertion and reclamation rules, descriptor lifetime, and behavior at circular-buffer wraparound still need to be specified and checked.
