#ifndef PENDING_H
#define PENDING_H
#include "mylib_common.h"
#include "config.h"
#include "client.h"

typedef struct
{
    client *items[MAX_CLIENTS];
    size_t pos, count;
} pending_list;
void pending_init(pending_list *);
bool pending_push(pending_list *, client *);
client *pending_pop(pending_list *);
void pending_remove(pending_list *, client *);
#endif