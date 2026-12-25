# Multi-Client Chat Server

A single-threaded TCP chat server in C for Linux, built on non-blocking sockets and edge-triggered `epoll`. Every line a client sends is relayed to all other connected clients.

## Build and run

```
make
./bin/server 8080
nc 127.0.0.1 8080      # in two or more other terminals
```

It builds with `-std=c11 -Wall -Wextra -Wpedantic -Werror` and AddressSanitizer and UBSan enabled.

## Behaviour

- Messages are lines ending in a newline, at most 1024 bytes including it. A longer line is discarded.
- You don't receive your own messages.
- A new client sees only messages sent after it joined.
- Up to 100 clients. Further connections are closed.

## Design

```
client socket -> input buffer -> shared ring (1 MiB) -> output buffer -> client socket
                  per client        one copy             per client
```

**One shared ring.** Each message is stored once, with a header naming its sender. Every client keeps a counter of how far it has read, so broadcasting needs no per-client message queue.

**Slow clients.** Publishing never waits. If the ring has no space, the client furthest behind is marked for removal until the message fits.

**Fairness.** A turn is limited to about 1 KiB of reading or 100 KiB of writing. A client with work left goes on a pending list, because edge-triggered `epoll` will not report it again. While that list is non-empty, `epoll_wait` does not sleep.

**Blocked writers.** `EPOLLOUT` is registered only after `write` returns `EAGAIN`.

**Safe removal.** Handlers only mark a client. It is closed and freed at the end of the loop pass, so nothing later in the pass holds a freed pointer.

## Testing

With the server running and no other clients connected:

```
make bin/test_all
./bin/test_all 8080
```

This checks relaying, no echo, split and batched lines, abrupt disconnects and 50 simultaneous clients.

## Known limitations

- Eviction of slow clients has no test yet.
- Bytes are relayed unfiltered, so a client can send terminal escape sequences to others.
- No encryption, authentication, nicknames or rooms.
- Listens on loopback only.
- Running out of file descriptors is not handled.
