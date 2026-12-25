#include "server.h"
#include <signal.h>
static long int ml_str_to_num(char *str)
{
    char **end_ptr = &str;
    long int result = strtol(str, end_ptr, 10);
    if (**end_ptr != '\0')
    {
        return (long int)-1;
    }
    else
    {
        return result;
    }
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: ./bin/server <port>\n");
        return -1;
    }
    long int port = ml_str_to_num(argv[1]);
    if (port == -1)
    {
        fprintf(stderr, "Invalid port: %s\n", argv[1]);
        return -1;
    }
    if (!IN_RANGE(port, 0, 65535))
    {
        fprintf(stderr, "Port out of range.\n");
        return -1;
    }
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));

    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGPIPE, &sa, NULL) == -1)
    {
        perror("Sigaction.");
        return -1;
    }

    server s;
    if (server_init(&s, port) == -1)
    {
        fprintf(stderr, "Server Initialization Failed.\n");
        return -1;
    }
    if (server_run(&s) == -1)
    {
        server_destroy(&s);
        fprintf(stderr, "Server Crashed.\n");
        return -1;
    }

    return 0;
}