#include "voice.h"

namespace relax {

const char* transcribe() {
    static const char* samples[] = {
        "Buy milk and bread on the way home",
        "Call grandma tonight at seven",
        "Pick up the parcel from the post office",
        "Water the plants on Saturday",
    };
    static int next = 0;
    const char* s = samples[next];
    next = (next + 1) % 4;
    return s;
}

}  // namespace relax
