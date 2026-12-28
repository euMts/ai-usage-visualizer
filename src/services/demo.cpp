#include "demo.h"

namespace {
constexpr Snapshot samples[] = {
    {{64, 38}, {27, 52}, "14:32", true},
    {{82, 41}, {35, 58}, "14:40", false},
    {{100, 92}, {0, 75}, "14:48", true}
};
constexpr unsigned count = sizeof(samples) / sizeof(samples[0]);
}

UsageLevel usageLevel(int percent) {
    if (percent <= 0) return UsageLevel::Unused;
    if (percent < 60) return UsageLevel::Good;
    if (percent < 85) return UsageLevel::Warning;
    if (percent < 100) return UsageLevel::Critical;
    return UsageLevel::Exhausted;
}

const Snapshot& demoSnapshot(unsigned index) {
    return samples[index % count];
}

unsigned nextSnapshot(unsigned index) {
    return (index + 1) % count;
}
