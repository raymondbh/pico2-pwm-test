// Host test for the reference configuration.
#define MIN_DUTY 35
#define MAX_DUTY 65
#define BOOT_DUTY 50
#include "carrier.h"
#include <assert.h>

int main(void) {
    const unsigned expected[] = {132, 150, 169, 188, 206, 225, 243};
    for (unsigned i = 0; i < 7; i++)
        assert(compare_ticks(35 + 5 * i) == expected[i]);
    for (unsigned d = 35; d <= 65; d++) {
        unsigned ticks = compare_ticks(d);
        assert(100 * ticks >= 35 * PERIOD && 100 * ticks <= 65 * PERIOD);
        if (d > 35) assert(ticks > compare_ticks(d - 1));
    }
    return 0;
}
