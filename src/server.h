#ifndef SERVER_H
#define SERVER_H
#include "ring.h"
#include "mylib_common.h"
#include "client.h"
#include "pending.h"
typedef struct
{
    int listen_fd, epfd;
    ring r;
    client *clients[MAX_CLIENTS];
    size_t client_count;
    pending_list list;

} server;
/*
 Sets up *s: ring, pending list, listener on port and epoll instance.
 Call once. Returns 0, or -1 with nothing left open.
 */
int server_init(server *, u16 port);

/*
 Closes the server's fds and destroys all clients.
 Call once, after a successful server_init.
 */
void server_destroy(server *);

/*
 Creates a non-blocking TCP listener on the loopback address.
 Returns the fd, or -1 on failure (port 0 is rejected).
 */
int server_listen(u16 port);

/*
 Creates the epoll instance and registers listen_fd for EPOLLIN.
 Call once. Returns the epoll fd, or -1.
 */
int server_epoll_init(int listen_fd);

/*
 Accepts connections until EAGAIN and registers each new client.
 Call whenever the listener is ready.
 */
void accept_handler(server *);

/*
 Runs the event loop. Does not return unless epoll_wait fails
 with an error other than EINTR, and then returns -1.
 */
int server_run(server *s);
#endif