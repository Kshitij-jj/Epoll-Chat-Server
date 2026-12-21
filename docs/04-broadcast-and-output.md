# Broadcast and Output Handling

Receiving a message is only one part of the problem. The server also needs to deliver it to other clients without assuming that every client can receive data at the same speed.

## 1. Why a shared message buffer?

A message received from one client needs to be delivered to the other connected clients.

Copying and sending the message independently inside the read handler would mix receiving and sending logic. It would also make partial writes and slow clients harder to manage.

The current design uses a global 64 KiB circular message buffer with descriptors/metadata for stored messages.

Each client tracks its own position in the shared message stream. This means clients can consume the same messages at different speeds.

New clients start at the current `write_end`, so they receive messages published after they connect rather than old messages that were already in the buffer.

The sender does not receive its own message back.

## 2. Per-client outgoing buffers

Each client also has a fixed-size linear outgoing buffer.

The shared message buffer represents messages waiting to be distributed to clients. The outgoing buffer holds data that has been prepared for a particular client but has not necessarily been written to its socket yet.

This separation matters because a client's socket may not accept all pending data in one `write()` call.

## 3. Partial writes

A successful `write()` does not guarantee that every requested byte was written.

For example, if the outgoing buffer contains 500 bytes and `write()` sends only 200, the remaining 300 bytes must stay available for the next write attempt.

The client therefore needs a position that records how much of its outgoing data has already been sent.

The server must never discard unsent bytes or send the same bytes twice.

## 4. EPOLLOUT

`EPOLLOUT` is registered for a client only when `write()` returns `EAGAIN`. At that moment the client becomes `blocked`, and registering `EPOLLOUT` and setting `blocked` are one operation. A blocked client gets no write turn from the pending list, because writing to it would only return `EAGAIN` again.

When `epoll_wait()` reports `EPOLLOUT` for a blocked client, the socket has room again. The `write_handler` clears `blocked`, removes the `EPOLLOUT` registration in the same step, and then runs the write loop. The loop stops in one of three ways:

- `write()` returns `EAGAIN` again: the client becomes blocked again, and `EPOLLOUT` is registered again.
- The output buffer is empty and the client has caught up to `write_end`: the client has no pending work and is not blocked.
- The output buffer is empty but the next whole message does not fit: nothing is copied, and the client waits with its shared-buffer position still on a message boundary.

A client with no pending work gets no epoll event, so a publish puts every receiver that now has unread messages on the pending list..

## 5. Outgoing buffer compaction

The outgoing buffer is linear, so consumed space at the beginning can be reclaimed by compacting the remaining unsent bytes.

Compaction must preserve the order of the pending data. The position used by the write handler must be updated consistently with the new layout.

## 6. Ordering

Messages should be delivered in the order in which they were published to the shared message buffer.

A client that is behind should continue from its own position. It must not skip a message just because another client has already consumed it.

The exact interaction between shared-buffer consumption, outgoing-buffer capacity, and descriptor reclamation is still an important part of the design to verify.
