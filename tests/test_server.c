#include "server.h"
int main()
{
    int fd = server_listen(8080);
    if (fd == -1)
    {
        printf("Server Err\n");
    }
    pause();
    return 0;
}