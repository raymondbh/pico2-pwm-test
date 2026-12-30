#define MIN_DUTY 35
#define MAX_DUTY 65
#define BOOT_DUTY 50
#include "carrier.h"
#include <assert.h>

int main(void) {
    assert(input_ticks(0, FADE_PAIRS) == 132);
    assert(input_ticks(2048, FADE_PAIRS) == 188);
    assert(input_ticks(4095, FADE_PAIRS) == 243);
    assert(input_ticks(1738, FADE_PAIRS) == 159);
    assert(input_ticks(2358, FADE_PAIRS) == 216);
    unsigned previous = 132;
    for (unsigned code = 0; code < 4096; ++code) {
        unsigned target = input_ticks(code, FADE_PAIRS);
        assert(target >= 132 && target <= 243);
        assert(target >= previous && target <= previous + 1);
        previous = target;
        unsigned last = input_ticks(code, 0);
        assert(last == 188);
        for (unsigned i = 1; i <= FADE_PAIRS; ++i) {
            unsigned next = input_ticks(code, i);
            if (target >= 188) assert(last <= next && next <= target);
            else assert(target <= next && next <= last);
            last = next;
        }
    }
    return 0;
}
