#include "ring.h"
void ring_init(ring *r)
{
    r->write_end = 0;
}

bool ring_space(const ring *r, u64 oldest, size_t *out)
{
    if (oldest > r->write_end)
    {
        return false;
    }
    size_t used = r->write_end - oldest;
    if (used > RING_CAP)
    {
        return false;
    }
    *out = RING_CAP - used;
    return true;
}

void ring_store(ring *r, const u8 *buffer, size_t size)
{
    size_t idx = r->write_end % RING_CAP;
    size_t room = RING_CAP - idx;
    if (room < size)
    {
        memcpy(r->shrd_buf + idx, buffer, room);
        r->write_end += room;
        size -= room;

        memcpy(r->shrd_buf, buffer + room, size);
    }
    else
    {
        memcpy(r->shrd_buf + idx, buffer, size);
    }
    r->write_end += size;
}
void ring_copy(const ring *r, u8 *buffer, u64 position, size_t size)
{
    size_t idx = position % RING_CAP;
    size_t room = RING_CAP - idx;
    if (room < size)
    {
        memcpy(buffer, r->shrd_buf + idx, room);
        size -= room;

        memcpy(buffer + room, r->shrd_buf, size);
    }
    else
    {
        memcpy(buffer, r->shrd_buf + idx, size);
    }
}