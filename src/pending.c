#include "pending.h"
void pending_init(pending_list *list)
{
    list->count = 0;
    list->pos = 0;
}
bool pending_push(pending_list *list, client *c)
{
    if (c->in_pending == true)
    {
        return true;
    }
    if (list->count == MAX_CLIENTS)
    {
        return false;
    }
    int idx = (list->count + list->pos) % MAX_CLIENTS;
    list->items[idx] = c;
    list->count += 1;
    c->in_pending = true;
    return true;
}
client *pending_pop(pending_list *list)
{
    if (list->count == 0)
    {
        return NULL;
    }
    client *tmp = list->items[list->pos];
    list->items[list->pos] = NULL;
    tmp->in_pending = false;
    list->pos = (list->pos + 1) % MAX_CLIENTS;
    list->count -= 1;
    return tmp;
}
void pending_remove(pending_list *list, client *c)
{
    if (c->in_pending == false)
    {
        return;
    }
    size_t count = list->count;
    size_t i;
    client *tmp;
    for (i = 0; i < count; i++)
    {
        tmp = pending_pop(list);
        if (tmp != c)
        {
            pending_push(list, tmp);
        }
    }
}