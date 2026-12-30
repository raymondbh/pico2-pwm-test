#define MIN_DUTY 35
#define MAX_DUTY 65
#define BOOT_DUTY 50
#define FEEDBACK_TEST 1
#include "carrier.h"
#include <assert.h>

int main(void) {
    struct feedback loop = {0};
    assert(feedback_ticks(&loop, 2048) == 188 && loop.qualified == 0);
    assert(feedback_sample(&loop, 2048));
    assert(feedback_ticks(&loop, 2048) == 188 && loop.qualified == 1);
    assert(feedback_ticks(&loop, 0) == 188 && loop.qualified == 0);
    for (unsigned i = 0; i < QUALIFY_PAIRS; ++i)
        assert(feedback_ticks(&loop, 2048) == 188);
    assert(feedback_ticks(&loop, 2304) == 188);
    for (unsigned i = 1; i <= FADE_PAIRS; ++i)
        assert(feedback_ticks(&loop, 2304) == input_ticks(2336, i));
    assert(!feedback_sample(&loop, 1199));
    assert(!feedback_sample(&loop, 2897));
    assert(feedback_sample(&loop, 2048));
    assert(!feedback_ticks(&loop, 1535));
    assert(!feedback_ticks(&loop, 2561));
    for (unsigned ref = 1536; ref <= 2560; ++ref) {
        unsigned previous = 225;
        for (unsigned sense = 1200; sense <= 2896; ++sense) {
            assert(feedback_sample(&loop, sense));
            unsigned out = feedback_ticks(&loop, ref);
            assert(out >= 150 && out <= previous);
            previous = out;
        }
    }
    assert(feedback_sample(&loop, 1200));
    assert(feedback_ticks(&loop, 2048) == input_ticks(2112, FADE_PAIRS));
    assert(feedback_sample(&loop, 2896));
    assert(feedback_ticks(&loop, 2048) == input_ticks(1984, FADE_PAIRS));
    return 0;
}
