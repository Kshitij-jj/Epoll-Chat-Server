#include "client.h"
client *init_client(int fd, u64 write_end)
{
    client *tmp = calloc(1, sizeof(client));
    if (tmp == NULL)
    {
        return tmp;
    }

    tmp->fd = fd;
    tmp->ring_pos = write_end;
    return tmp;
}
void destroy_client(client *c)
{
    if (c == NULL)
    {
        return;
    }
    close(c->fd);
    free(c);
}
Result extract_client(client *c, ring *r, u64 oldest)
{
    if (c->rstate == DISCARD)
    {
        char *end = memchr(c->input.buf, '\n', c->input.len);
        if (end == NULL)
        {
            in_buf_compact(&(c->input), c->input.len);
            return DONE;
        }
        else
        {

            in_buf_compact(&(c->input), (u8 *)end - c->input.buf + 1);
            c->rstate = NORMAL;
        }
    }

    do
    {

        char *end = memchr(c->input.buf, '\n', c->input.len);
        if (end == NULL)
        {
            if (c->input.len == BUF_SIZE)
            {
                in_buf_compact(&(c->input), BUF_SIZE);
                c->rstate = DISCARD;
            }
            return DONE;
        }
        else
        {
            size_t msg_len = (u8 *)end - c->input.buf + 1;
            size_t free_space = 0;
            if (ring_space(r, oldest, &free_space) == false)
            {
                return RING_ERR;
            }
            header hdr = msg_make_hdr(c->fd, msg_len);
            size_t payload_size = msg_size(&hdr);
            if (payload_size > free_space)
            {
                return NOSPACE;
            }
            else
            {
                ring_store(r, (const u8 *)&hdr, sizeof(hdr));
                ring_store(r, c->input.buf, msg_len);
                in_buf_compact(&(c->input), msg_len);
                continue;
            }
        }
    } while (true);
}

Copy_Result copy_client(client *c, ring *r)
{
    header hdr;
    do
    {
        if (c->ring_pos == r->write_end)
        {
            return CAUGHT_UP;
        }
        ring_copy(r, (u8 *)&hdr, c->ring_pos, sizeof(hdr));
        if (hdr.fd == c->fd)
        {
            c->ring_pos += msg_size(&hdr);
            continue;
        }
        if (hdr.len > (BUF_SIZE - c->output.len))
        {
            return BUF_FULL;
        }
        else
        {
            ring_copy(r, c->output.buf + c->output.len, c->ring_pos + sizeof(hdr), hdr.len);
            c->output.len += hdr.len;
            c->ring_pos += msg_size(&hdr);
        }
    } while (true);
}