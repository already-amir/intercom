#include "runtime.h"
#include "platform.h"
#include <stdlib.h>

int main(void)
{
    if (!runtime_start()) return EXIT_FAILURE;
    for (;;) {
        runtime_step();
        platform_sleep(5);
    }
}
