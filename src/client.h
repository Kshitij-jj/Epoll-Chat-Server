#ifndef CLIENT_H
#define CLIENT_H
#define MAX_CLIENTS 100
#define BUDGET_COUNT 1024
#define WRITE_BUDGET_COUNT MAX_CLIENTS *BUDGET_COUNT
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

typedef enum
{
    CAUGHT_UP,
    BUF_FULL
} Copy_Result;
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
Publishes every complete line in c->input to the ring, each as
[header][line], and removes it from the input buffer. A line that
fills the whole buffer without '\n' is discarded up to its newline.
Parameters:
client *c: The sender; input and rstate are modified
ring *r: The shared ring to write to
u64 oldest: Read position of the slowest live client
Return Type:
DONE: No complete line is left (a partial one may remain)
NOSPACE: Ring is full; the line stays in input. Evict and call again
RING_ERR: ring_space() failed (a bug in the caller); do not retry
*/
Result extract_client(client *, ring *, u64);

/*
This fucntion copies complete messages form the rings except those message whoose msg_hdr->fd == c->fd
It modifies the client->output, client->blocked
Parameters:
client* c: The receiver;
ring *r: The shared buffer
Return Type:
CAUGHT_UP: client_pos == write_end nothing more to copy.
NOSPACE: out_buf cannot hold a complete message.
*/
Copy_Result copy_client(client *, ring *);

#endif