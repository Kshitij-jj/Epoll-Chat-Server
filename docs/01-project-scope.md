# Project Scope

## What I am trying to build

The goal is to build a multi-client TCP chat server in C using Linux `epoll`.

The server should be able to:

- Accept multiple TCP client connections.
- Receive messages from connected clients.
- Broadcast messages to the other connected clients.
- Handle clients disconnecting without affecting the rest of the server.
- Use nonblocking sockets.
- Use edge-triggered `epoll`.
- Handle partial reads and writes correctly.
- Demonstrate support for at least 100 concurrent connections through testing.

For now, I am keeping the scope small. Messages are plain text, and every message is broadcast to all connected clients except the sender. I am not trying to build a complete chat application with authentication, rooms, or private messaging.

## Why I am building it

I wanted to understand TCP connection handling more deeply. I have also been interested in state machines since studying DFA and NFA. The idea of a system moving between states depending on events and conditions interested me, and I wanted to explore that in a practical system.

I have already implemented an echo server using `poll()`. That gave me a reason to look into the limitations of `select()` and `poll()`, and then explore how `epoll` works.

This project is also an opportunity to understand problems that are easy to overlook in a small server: partial I/O, buffering, slow clients, resource management, and clean disconnection handling.

## Current scope and constraints

- Language: C
- Platform: Linux
- Network protocol: TCP over IPv4
- I/O multiplexing: `epoll`
- Trigger mode: edge-triggered (`EPOLLET`)
- Socket mode: nonblocking
- Message format: plain text, newline-delimited
- Maximum message size: 1024 bytes, including the newline
- Initial concurrency target: at least 100 connected clients

These are the current project constraints, not a claim that every part has been implemented or tested.

## What is not included for now

I am intentionally leaving features such as private messaging, authentication, chat rooms, persistence, and a graphical client outside the initial scope. I may revisit some of them after the basic server works reliably.
