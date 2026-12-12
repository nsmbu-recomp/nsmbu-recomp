#include "platform/memory_trim.h"
#include <cassert>
int main() {
    assert(memory_trim::level_for(0) == memory_trim::kNone);
    assert(memory_trim::level_for(4) == memory_trim::kNone);
    assert(memory_trim::level_for(5) == memory_trim::kLight);
    assert(memory_trim::level_for(10) == memory_trim::kFull);
    assert(memory_trim::level_for(15) == memory_trim::kFull);
    assert(memory_trim::level_for(20) == memory_trim::kLight);
    assert(memory_trim::level_for(40) == memory_trim::kFull);
    assert(memory_trim::level_for(60) == memory_trim::kFull);
    assert(memory_trim::level_for(80) == memory_trim::kFull);

    const long long margin = memory_trim::kMarginBytes;
    assert(!memory_trim::low(false, 0, 0));
    assert(memory_trim::low(true, 0, 0));
    assert(memory_trim::low(false, 1000 + margin - 1, 1000));
    assert(!memory_trim::low(false, 1000 + margin, 1000));

    assert(memory_trim::headroom_of(0, 0) == -1);
    assert(memory_trim::headroom_of(100LL << 20, 0) == 100);
    assert(memory_trim::headroom_of(50LL << 20, 80LL << 20) == 0);
    assert(memory_trim::headroom_of(200LL << 20, -1) == -1);

    assert(!memory_trim::save_refused(-1, memory_trim::kSaveMinHeadroomMb));
    assert(!memory_trim::save_refused(96, 96));
    assert(memory_trim::save_refused(95, 96));
    assert(memory_trim::save_refused(0, 96));

    memory_trim::Spacing spacing;
    assert(spacing.allow(0));
    assert(!spacing.allow(29999));
    assert(spacing.allow(30000));

    memory_trim::request(memory_trim::kLight, 5);
    memory_trim::request(memory_trim::kLight, 20);
    memory_trim::request(memory_trim::kFull, 10);
    memory_trim::request(memory_trim::kLight, 5);
    int source = -1;
    assert(memory_trim::take(source) == memory_trim::kFull);
    assert(source == 10);
    assert(memory_trim::take(source) == memory_trim::kNone);

    memory_trim::note_android_trim(5);
    assert(memory_trim::take(source) == memory_trim::kLight && source == 5);
    memory_trim::note_android_trim(1);
    assert(memory_trim::take(source) == memory_trim::kNone);

    memory_trim::Spacing checks;
    memory_trim::note_memory(false, 1000 + margin - 1, 1000, 0, checks);
    assert(memory_trim::take(source) == memory_trim::kFull && source == memory_trim::kSourceCheck);
    memory_trim::note_memory(true, 0, 0, 1, checks);
    assert(memory_trim::take(source) == memory_trim::kNone);
    memory_trim::note_memory(false, 1000 + margin, 1000, 30000, checks);
    assert(memory_trim::take(source) == memory_trim::kNone);
    assert(memory_trim::headroom_mb() == 256);

    memory_trim::set_headroom(-1);
    assert(memory_trim::headroom_mb() == -1);
    assert(!memory_trim::save_refused(memory_trim::headroom_mb(), memory_trim::kSaveMinHeadroomMb));
    return 0;
}
