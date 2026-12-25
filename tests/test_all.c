/*
 * Black-box test: start the server first, then run  ./bin/test_all <port>
 * Nothing else should be connected to that port while it runs.
 */
#include <arpa/inet.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define MANY 50
#define WAIT_MS 1000
#define QUIET_MS 200

static unsigned short port;
static int failures;

/* Connects one client, then gives the server time to accept it. */
static int join(void)
{
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1 || connect(fd, (struct sockaddr *)&a, sizeof(a)) == -1)
    {
        perror("join");
        exit(EXIT_FAILURE);
    }
    usleep(20000);
    return fd;
}

static void say(int fd, const char *msg)
{
    size_t len = strlen(msg);
    if (send(fd, msg, len, MSG_NOSIGNAL) != (ssize_t)len)
    {
        perror("send");
        exit(EXIT_FAILURE);
    }
}

static int readable(int fd, int ms)
{
    struct pollfd p = {.fd = fd, .events = POLLIN};
    return poll(&p, 1, ms) > 0;
}

/* Returns 1 if exactly the bytes of want arrive next. */
static int hears(int fd, const char *want)
{
    char got[512];
    size_t len = strlen(want), have = 0;
    while (have < len)
    {
        if (!readable(fd, WAIT_MS))
            return 0;
        ssize_t n = recv(fd, got + have, len - have, 0);
        if (n <= 0)
            return 0;
        have += (size_t)n;
    }
    return memcmp(got, want, len) == 0;
}

static int silent(int fd)
{
    return !readable(fd, QUIET_MS);
}

static void check(int ok, const char *name)
{
    printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok)
        failures++;
}

static void test_broadcast(void)
{
    int a = join(), b = join(), c = join();
    say(a, "hello\n");
    check(hears(b, "hello\n"), "b receives from a");
    check(hears(c, "hello\n"), "c receives from a");
    check(silent(a), "sender gets no echo");
    close(a);
    close(b);
    close(c);
}

static void test_framing(void)
{
    int a = join(), b = join();
    say(a, "par");
    check(silent(b), "partial line is held back");
    say(a, "tial\n");
    check(hears(b, "partial\n"), "split line arrives whole");
    say(a, "one\ntwo\nthree\n");
    check(hears(b, "one\ntwo\nthree\n"), "several lines in one send, in order");
    close(a);
    close(b);
}

static void test_disconnect(void)
{
    int a = join(), b = join(), c = join();
    close(b);

    struct linger hard = {.l_onoff = 1, .l_linger = 0}; /* close sends RST */
    if (setsockopt(c, SOL_SOCKET, SO_LINGER, &hard, sizeof(hard)) == -1)
        perror("setsockopt");
    close(c);

    int d = join();
    say(a, "still alive\n");
    check(hears(d, "still alive\n"), "server survives close and reset");
    close(a);
    close(d);
}

static void test_many(void)
{
    int fd[MANY];
    for (int i = 0; i < MANY; i++)
        fd[i] = join();

    say(fd[0], "to everyone\n");
    int ok = 0;
    for (int i = 1; i < MANY; i++)
        ok += hears(fd[i], "to everyone\n");
    check(ok == MANY - 1, "every one of many clients receives");

    for (int i = 0; i < MANY; i++)
        close(fd[i]);
}

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return EXIT_FAILURE;
    }
    port = (unsigned short)strtoul(argv[1], NULL, 10);

    test_broadcast();
    test_framing();
    test_disconnect();
    test_many();

    printf("%d failure(s)\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
