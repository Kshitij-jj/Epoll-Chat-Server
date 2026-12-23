#ifndef MSG_H
#define MSG_H
#include "buf.h"
typedef struct
{
    int fd;
    u16 len;
} header;

/*
This functions returns the messgae header.
*/
header msg_make_hdr(int fd, size_t len);

/*
This function returns the total size of the current messgae.
*/
size_t msg_size(const header *hdr);

#endif