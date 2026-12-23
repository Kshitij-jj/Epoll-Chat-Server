#ifndef CLIENT_H
#define CLIENT_H
#include "buf.h"
#include "ring.h"
#include "msg.h"
typedef enum
{
    NORMAL,
    DISCARD

} Read_State;

typedef struct
{
    u64 ring_pos;
    in_buf input;
    out_buf output;
    int fd;
    Read_State rstate;
    bool remove;
    bool in_pending;
    bool blocked;

} client;
typedef enum
{
    DONE,
    NOSPACE,
    RING_ERR
} Result;
/*
This function dynamically allocates the client struct fills the fd and write_end using the
value the caller passed.
Parameters:
int fd: The fd returned by the accept().
u64 pos: The client position in the ring
Return Type:
NULL: Error
Address: Sucess
*/
client *init_client(int, u64);

/*
This function frees the resources allocated for client.
Parameters:
client* c: A client struct address
Return Type:
void
*/
void destroy_client(client *);
/*

*/
Result extract_client(client *, ring *, u64);
#endif