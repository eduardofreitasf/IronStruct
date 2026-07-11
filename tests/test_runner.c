#include "internal_defs.h"
#include "ironstruct/common_defs.h"
#include "utils.h"
#include <stdio.h>

int main(void)
{
    printf("Starting environment smoke test...\n");

    // Test internal macros
    int max_val = IRONSTRUCT_MAX(10, 20);
    IRONSTRUCT_ASSERT(max_val == 20);

    // Test internal utils
    size_t next_pow = ironstruct_internal_next_pow2(7);
    IRONSTRUCT_ASSERT(next_pow == 8);

    printf("All environment checks passed successfully! ✅\n");
    return 0;
}
