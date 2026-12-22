#ifndef BUF_H
#define BUF_H
#define BUF_SIZE 1024
#include "mylib_common.h"
typedef struct
{
    u8 buf[BUF_SIZE];
    u16 len;
} in_buf;
typedef struct
{
    u8 buf[BUF_SIZE];
    u16 len;
    u16 sent;
} out_buf;

/*
This function checks whether the in_buf is full or not.
Return Type:
true  : Full
false : Not Full
*/
bool in_buf_is_full(in_buf *);

/*
This funcion checks whether the read bytes can be accumulated.
Return Type:
true  : Yes
false : No
*/
bool in_buf_can_accumulate(in_buf *, size_t);

/*
This function compacts the buffer by given size;
Return Type:
0  : Successful
-1 : Failed
*/
int in_buf_compact(in_buf *, size_t);

/*
This function compacts the output buffer by the sent bytes;
*/
void out_buf_compact(out_buf *);

/*
This function checks whether the output buffer can accumulate the given bytes.
Return Type:
true: yes
false: no
*/
bool out_buf_can_accumulate(out_buf *, size_t);

/*
This function checks whether all bytes from output buffer are sent.
Return Type:
true: yes
false: no
*/
bool out_buf_is_idle(out_buf *);
#endif