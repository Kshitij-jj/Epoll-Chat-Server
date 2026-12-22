#undef NDEBUG /* tests must never compile their asserts away */
#include "msg.h"
#include <assert.h>
int main()
{
    header hdr;
    hdr = msg_make_hdr(4, 1024);
    assert(msg_size(&hdr) == 1032);
    printf("All tests passes.\n");
    return 0;
}