#include "msg.h"
header msg_make_hdr(int fd, size_t len)
{
    header hdr;
    hdr.fd = fd;
    hdr.len = (u16)len;
    return hdr;
}

size_t msg_size(const header *hdr)
{
    return (sizeof(*hdr) + hdr->len);
}