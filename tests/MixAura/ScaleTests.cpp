#include "Scales.h"
#include <cstdio>

using namespace mixaura;

int main() {
    int failures = 0;
    int cases = 0;
    for (int scale = 0; scale < (int) ScaleType::NumScales; ++scale) {
        const auto type = (ScaleType) scale;
        const uint16_t intervals = scaleIntervals(type);
        for (int key = 0; key < 12; ++key) {
            ++cases;
            const uint16_t mask = allowedNotes(key, type, 0x0FFF);
            const uint16_t expected = rotateToKey(intervals, key);
            if (mask != expected || !isAllowed(mask, key)) {
                std::printf("FAIL scale=%d key=%d mask=%03x expected=%03x\n", scale, key, mask, expected);
                ++failures;
            }
            const uint16_t withOneDisabled = allowedNotes(key, type, (uint16_t) (0x0FFFu & ~(1u << key)));
            if (isAllowed(withOneDisabled, key)) {
                std::printf("FAIL note override scale=%d key=%d\n", scale, key);
                ++failures;
            }
        }
    }
    std::printf("Scale masks: %d cases across all roots/scales; failures=%d\n", cases, failures);
    return failures == 0 ? 0 : 1;
}
