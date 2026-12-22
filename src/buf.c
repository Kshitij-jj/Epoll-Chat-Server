#include "buf.h"
bool in_buf_is_full(in_buf *buffer)
{
    return buffer->len == BUF_SIZE;
}

bool in_buf_can_accumulate(in_buf *buffer, size_t size)
{

    return size <= (size_t)(BUF_SIZE - buffer->len);
}

int in_buf_compact(in_buf *buffer, size_t size)
{

    if (size > buffer->len)
    {
        return -1;
    }

    memmove(buffer->buf, buffer->buf + size, buffer->len - size);
    buffer->len -= size;
    return 0;
}

void out_buf_compact(out_buf *buffer)
{
    memmove(buffer->buf, buffer->buf + buffer->sent, buffer->len - buffer->sent);
    buffer->len -= buffer->sent;
    buffer->sent = 0;
}

bool out_buf_is_idle(out_buf *buffer)
{
    return buffer->len == buffer->sent;
}

bool out_buf_can_accumulate(out_buf *buffer, size_t size)
{

    return size <= (size_t)(BUF_SIZE - buffer->len);
}