#include "server.h"
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/epoll.h>

static int set_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1)
    {
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
    {
        return -1;
    }
    return 0;
}

int server_listen(u16 port)
{
    if (port == 0)
    {
        fprintf(stderr, "server_listen: port 0 is not allowed\n");
        return -1;
    }

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1)
    {
        perror("socket");
        return -1;
    }

    int opt = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1)
    {
        perror("setsockopt");
        goto fail;
    }
    if (set_nonblocking(fd) == -1)
    {
        perror("fcntl");
        goto fail;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1)
    {
        perror("bind");
        goto fail;
    }
    if (listen(fd, SOMAXCONN) == -1)
    {
        perror("listen");
        goto fail;
    }
    return fd;

fail:
    close(fd);
    return -1;
}

int server_epoll_init(int listen_fd)
{
    int epfd = epoll_create1(EPOLL_CLOEXEC);
    if (epfd == -1)
    {
        perror("epoll ");
        return -1;
    }
    struct epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.ptr = NULL;
    if (epoll_ctl(epfd, EPOLL_CTL_ADD, listen_fd, &ev) == -1)
    {
        perror("epoll_ctl");
        close(epfd);

        return -1;
    }
    return epfd;
}

void accept_handler(server *s)
{
    int cfd;
    do
    {
        cfd = accept4(s->listen_fd, NULL, NULL, SOCK_NONBLOCK | SOCK_CLOEXEC);
        if (cfd == -1)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                return;
            }
            else if (errno == EINTR || errno == ECONNABORTED)
            {
                continue;
            }
            else
            {
                perror("error ");
                return;
            }
        }

        if (s->client_count == MAX_CLIENTS)
        {
            close(cfd);
            continue;
        }
        client *c = init_client(cfd, s->r.write_end);
        if (c == NULL)
        {
            close(cfd);
            continue;
        }
        struct epoll_event ev;
        ev.events = EPOLLIN | EPOLLET;
        ev.data.ptr = c;
        if (epoll_ctl(s->epfd, EPOLL_CTL_ADD, cfd, &ev) == -1)
        {
            perror("epoll_ctl ");
            destroy_client(c);
            continue;
        }
        s->clients[s->client_count++] = c;
        printf("Connected: %d\nTotal chatters: %zu\n", cfd, s->client_count);

    } while (true);
}

void server_destroy(server *s)
{
    if (s->epfd != -1)
    {

        close(s->epfd);
    }
    if (s->listen_fd != -1)
    {
        close(s->listen_fd);
    }
    size_t i;
    for (i = 0; i < s->client_count; i++)
    {
        destroy_client(s->clients[i]);
    }
}

int server_init(server *s, u16 port)
{
    memset(s, 0, sizeof(*s));
    s->listen_fd = -1;
    s->epfd = -1;
    ring_init(&(s->r));
    pending_init(&(s->list));
    int fd = server_listen(port);
    if (fd == -1)
    {
        server_destroy(s);
        return -1;
    }
    s->listen_fd = fd;
    int epfd = server_epoll_init(s->listen_fd);
    if (epfd == -1)
    {
        server_destroy(s);
        return -1;
    }
    s->epfd = epfd;
    return 0;
}

static u64 oldest_pos(const server *s)
{
    u64 oldest = s->r.write_end;
    size_t i;
    for (i = 0; i < s->client_count; i++)
    {
        if (s->clients[i]->remove == true)
            continue;
        if (s->clients[i]->ring_pos < oldest)
        {
            oldest = s->clients[i]->ring_pos;
        }
    }
    return oldest;
}

static void evict_at(server *s, u64 pos)
{
    size_t i;
    for (i = 0; i < s->client_count; i++)
    {
        if (s->clients[i]->ring_pos == pos)
        {
            s->clients[i]->remove = true;
        }
    }
}

static void reap_clients(server *s)
{
    if (s->client_count == 0)
    {
        return;
    }
    int i;
    for (i = s->client_count - 1; i >= 0; i--)
    {
        if (s->clients[i]->remove == true)
        {
            pending_remove(&s->list, s->clients[i]);
            destroy_client(s->clients[i]);

            s->clients[i] = s->clients[s->client_count - 1];
            s->client_count -= 1;
        }
    }
}
static void wake_clients(server *s)
{
    size_t i;
    for (i = 0; i < s->client_count; i++)
    {
        if (s->clients[i]->blocked == true)
        {
            continue;
        }
        if (s->clients[i]->remove == true)
        {
            continue;
        }
        pending_push(&s->list, s->clients[i]);
    }
}

static bool publish(server *s, client *c)
{
    for (;;)
    {
        u64 oldest = oldest_pos(s);
        Result r = extract_client(c, &(s->r), oldest);
        switch (r)
        {
        case DONE:
            wake_clients(s);
            return true;

        case RING_ERR:
        {
            fprintf(stderr, "RING_ERROR\n");
            abort();
        }
        case NOSPACE:
        {
            evict_at(s, oldest);
            if (c->remove)
            {
                wake_clients(s);
                return false;
            }
        }
        }
    }
}
static void read_handler(server *s, client *c)
{
    if (c->remove)
    {
        return;
    }
    ssize_t n;
    size_t budget_used = 0;
    for (;;)
    {
        if (budget_used >= BUDGET_COUNT)
        {
            pending_push(&(s->list), c); // it cannot be logically full for this desgin
            c->in_pending = true;
            publish(s, c);
            return;
        }
        n = read(c->fd, c->input.buf + c->input.len, BUF_SIZE - c->input.len);
        if (n > 0)
        {
            c->input.len += (u16)n;
            budget_used += (size_t)n;
            if (c->input.len == BUF_SIZE)
            {
                if (!publish(s, c))
                {
                    return;
                }
                continue;
            }
        }
        else if (n == 0)
        {
            publish(s, c);
            c->remove = true;
            return;
        }
        else
        {
            if (errno == EINTR)
            {
                continue;
            }
            else if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                publish(s, c);
                return;
            }
            else
            {
                c->remove = true;
                return;
            }
        }
    }
}

static int set_blocked(server *s, client *c, bool blocked)
{
    struct epoll_event ev;
    ev.data.ptr = c;
    ev.events = EPOLLIN | EPOLLET;
    if (blocked)
    {
        ev.events |= EPOLLOUT;
    }
    if (epoll_ctl(s->epfd, EPOLL_CTL_MOD, c->fd, &ev) == -1)
    {
        perror("epoll_ctl");
        c->remove = true;
        return -1;
    }
    c->blocked = blocked;
    return 0;
}

static void write_handler(server *s, client *c)
{
    if (c->remove == true)
    {
        return;
    }
    size_t budget_used = 0;
    ssize_t n;
    for (;;)
    {
        if (budget_used >= WRITE_BUDGET_COUNT)
        {
            pending_push(&s->list, c);
            return;
        }
        if (out_buf_is_idle(&(c->output))) // len == sent == 0
        {
            Copy_Result res = copy_client(c, &(s->r));
            if (res == CAUGHT_UP)
            {
                return;
            }
        }
        if (c->output.len == 0)
        {
            return;
        }
        n = write(c->fd, c->output.buf + c->output.sent, c->output.len - c->output.sent);
        if (n >= 0)
        {
            c->output.sent += (u16)n;
            budget_used += (size_t)n;
            out_buf_compact(&c->output);
        }
        else
        {
            if (errno == EINTR)
            {
                continue;
            }
            else if (errno == EAGAIN || errno == EWOULDBLOCK)
            {

                set_blocked(s, c, true);
                return;
            }
            else
            {
                c->remove = true;
                return;
            }
        }
    }
}

static void serve_pending(server *s)
{
    size_t i, n = s->list.count;
    for (i = 0; i < n; i++)
    {
        client *c = pending_pop(&s->list);
        if (c->remove)
        {
            continue;
        }
        read_handler(s, c);
        if (!c->blocked)
        {
            write_handler(s, c);
        }
    }
}

int server_run(server *s)
{
    struct epoll_event ev[MAX_CLIENTS];
    ssize_t n, i;
    int timeout;
    for (;;)
    {
        timeout = (s->list.count) > 0 ? 0 : -1;
        n = epoll_wait(s->epfd, ev, MAX_CLIENTS, timeout);
        if (n < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            else
            {
                perror("epoll_wait");
                return -1;
            }
        }
        for (i = 0; i < n; i++)
        {
            if (ev[i].data.ptr == NULL)
            {
                accept_handler(s);
                continue;
            }
            if (ev[i].events & EPOLLIN)
            {
                read_handler(s, ev[i].data.ptr);
            }
            if (ev[i].events & EPOLLOUT)
            {
                set_blocked(s, ev[i].data.ptr, false);
                write_handler(s, ev[i].data.ptr);
            }
        }
        serve_pending(s);
        reap_clients(s);
    }
}