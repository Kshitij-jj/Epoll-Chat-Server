#ifndef MSG_H
#define MSG_H
#include "buf.h"
typedef struct
{
    int fd;
    u16 len;
} header;
header msg_make_hdr(int fd, size_t len);
size_t msg_size(const header *hdr);

#endif