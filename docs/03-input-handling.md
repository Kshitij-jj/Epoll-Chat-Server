# Input Handling

This document describes how I currently plan to receive and process messages from clients.

## 1. Message format

Messages are plain text and newline-delimited.

A newline marks the end of a message. The maximum message size is 1024 bytes, including the newline.

For example:

```text
hello everyone\n
```

The server should not assume that one `read()` call returns exactly one message. TCP provides a byte stream, not message boundaries. A message can arrive in multiple reads, and one read can contain multiple messages.

That is why each client needs its own input buffer.

## 2. Per-client input buffer

Each client has a fixed-size input buffer.

The buffer may contain:

- One or more complete messages.
- A partial message that has not received its newline yet.
- A combination of complete messages followed by an incomplete message.

The incomplete part must be preserved for the next read. It cannot be discarded just because the current read operation has finished.

## 3. Read handler behavior

When a client receives an `EPOLLIN` event, the read handler should keep reading while there is space in that client's input buffer.

The handler needs to account for the return value of `read()`:

| Result | Action |
|---|---|
| Positive value | Account for the bytes and continue reading if space remains. |
| `-1`, `EINTR` | Retry the read. |
| `-1`, `EAGAIN` / `EWOULDBLOCK` | Stop reading for now. |
| `0` | The peer has closed its sending side; handle the connection accordingly. |
| Other error | Treat it as a read failure. |

The handler must not stop after one successful read. With edge-triggered `epoll`, it needs to drain the available data until it reaches `EAGAIN`/`EWOULDBLOCK`, unless it must stop because the input buffer is full.

## 4. When the input buffer becomes full

A client might send more than 1024 bytes in one burst. The server cannot simply keep reading into a full buffer.

The current approach is:

1. Read while the input buffer has available space.
2. If the buffer becomes full, process the data already stored in it.
3. Make space by consuming complete messages and compacting the remaining bytes.
4. Resume reading if space is available.
5. Continue until `read()` reaches `EAGAIN`/`EWOULDBLOCK`, or another stopping condition occurs.

If the client sends less data than the buffer can hold, processing can happen after the read loop reaches `EAGAIN`. If the buffer fills before that, processing has to happen during the read loop so that reading can continue.

## 5. Processing and compaction

Message processing should identify complete newline-delimited messages.

After complete messages are consumed, any incomplete trailing bytes must remain in the input buffer. For example, if the buffer contains:

```text
first message\nsecond part
```

The first message can be processed, but `second part` must remain because its newline has not arrived yet.

The remaining bytes are compacted to the beginning of the buffer so that the unused space can be used by the next read.

Compaction must preserve the order and exact contents of the remaining bytes.

## 6. Oversized messages

The maximum message size is 1024 bytes including the newline.

If a message exceeds this limit before a newline is received, the server should notify the client that the message is too large and discard the oversized message through its terminating newline. The remaining part of that oversized message must not accidentally be treated as a new message.

This requires per-client state to remember that the server is currently discarding an oversized message. Once its newline is found, normal message processing can resume.

The exact implementation details will be decided during implementation and testing.
