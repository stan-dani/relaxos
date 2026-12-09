// Readings from the Sticky's own sensors, filled in by the platform (hal/), read by apps.
#pragma once

namespace relax {

struct Indoor {
    bool valid = false;
    float temperature = 0;  // °C
    float humidity = 0;     // % relative humidity
    long updatedAt = -1;    // minutes since midnight of the reading (for "updated 2 minutes ago")
};

inline Indoor& indoor() {
    static Indoor value;
    return value;
}

}  // namespace relax
