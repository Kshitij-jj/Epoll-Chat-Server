#include "server.h"
#include <sys/epoll.h>
int main()
{
    server s;
    if (server_init(&s, 8080) == -1)
    {
        return -1;
    }
    printf("size: %ld\n", sizeof(s));
    struct epoll_event ev[100];
    int res;
    for (;;)
    {
        res = epoll_wait(s.epfd, ev, 100, -1);
        if (res == -1)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("epoll_wait ");
            server_destroy(&s);
            return -1;
        }
        int i;
        for (i = 0; i < res; i++)
        {
            if (ev[i].data.ptr == NULL)
            {
                accept_handler(&s);
            }
        }
    }
    return 0;
}