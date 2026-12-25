#ifndef RING_H
#define RING_H
#include "mylib_common.h"
#define RING_CAP (1u << 20)
typedef struct
{
    u8 shrd_buf[RING_CAP];
    u64 write_end;
} ring;
void ring_init(ring *);
/*
This function store the bytes in the shared_buffer(ring).
It does not care about overwriting, caller must check all requirements beforehand and only proceed.
*/
void ring_store(ring *, const u8 *, size_t);

/*
This function copies specified bytes form the specified position in shared_buffer(ring) to specified buffer.
*/
void ring_copy(const ring *, u8 *, u64, size_t);

/*
This function returns the available space (in bytes) in the ring. The second
parameter is the oldest counter among the clients. The third is where result will be palced.
Return Type:
true: no error space may be 0 to RING_CAP
false: some error the result is invalid.
*/
bool ring_space(const ring *, u64, size_t *);
#endif