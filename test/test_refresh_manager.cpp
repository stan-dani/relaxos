// Unit tests for the RefreshManager. Run with ./run-tests.sh (needs a host C++ compiler).
#include <stdio.h>
#include "../src/os/refresh_manager.h"

using namespace relax;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) { printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); failures++; } \
    } while (0)

struct Flush { Rect r; RefreshMode mode; const char* reason; };

class FakeDisplay : public DisplayDriver {
public:
    Flush log[64];
    int count = 0;
    int width() const override { return kScreenW; }
    int height() const override { return kScreenH; }
    void flush(const uint8_t*, const Rect& r, RefreshMode m, const char* reason) override {
        if (count < 64) log[count++] = Flush{r, m, reason};
    }
};

static uint8_t fb[kScreenW * kScreenH];

static void alignsToEightPixels() {
    CHECK(RefreshManager::align(Rect(13, 5, 10, 4), 8, 480, 800) == Rect(8, 5, 16, 4));
    CHECK(RefreshManager::align(Rect(476, 0, 10, 4), 8, 480, 800) == Rect(472, 0, 8, 4));
    CHECK(RefreshManager::align(Rect(16, 0, 8, 1), 8, 480, 800) == Rect(16, 0, 8, 1));
}

static void mergesRegionsAndKeepsBestQuality() {
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    rm.invalidate(Rect(10, 10, 20, 20), RefreshMode::Fast, "a");
    rm.invalidate(Rect(100, 50, 10, 10), RefreshMode::Quality, "b");
    CHECK(rm.commit(d, fb));
    CHECK(d.count == 1);
    CHECK(d.log[0].r == Rect(8, 10, 104, 50));
    CHECK(d.log[0].mode == RefreshMode::Quality);
    CHECK(!rm.commit(d, fb));  // nothing pending any more
}

static void fullRequestWins() {
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    rm.invalidate(Rect(0, 0, 10, 10), RefreshMode::Fast, "small");
    rm.requestFull("app switch");
    rm.commit(d, fb);
    CHECK(d.count == 1 && d.log[0].mode == RefreshMode::Full && d.log[0].r == Rect(0, 0, 480, 800));
    CHECK(rm.ghost() == 0 && rm.partialsSinceFull() == 0);
}

static void ghostingBudgetForcesFull() {
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    // Whole-screen Fast updates cost 1 screen each; the default budget is 6.
    for (int i = 0; i < 6; i++) { rm.invalidate(Rect(0, 0, 480, 800), RefreshMode::Fast, "page"); rm.commit(d, fb); }
    CHECK(d.count == 6 && d.log[5].mode == RefreshMode::Fast);
    rm.invalidate(Rect(0, 0, 480, 800), RefreshMode::Fast, "page");
    rm.commit(d, fb);
    CHECK(d.log[6].mode == RefreshMode::Full);
}

static void partialLimitForcesFull() {
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    for (int i = 0; i < 21; i++) { rm.invalidate(Rect(0, 0, 8, 8), RefreshMode::Quality, "tick"); rm.commit(d, fb); }
    CHECK(d.count == 21);
    CHECK(d.log[19].mode == RefreshMode::Quality);
    CHECK(d.log[20].mode == RefreshMode::Full);
}

static void minuteTickIsSmall() {
    // The Clock's minute region must stay a small partial: under a fifth of the screen.
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    rm.invalidate(Rect(24, 259, 432, 141), RefreshMode::Quality, "minute tick");
    rm.commit(d, fb);
    CHECK(d.log[0].mode == RefreshMode::Quality);
    CHECK(d.log[0].r.area() * 100 / (480 * 800) < 20);
}

int main() {
    alignsToEightPixels();
    mergesRegionsAndKeepsBestQuality();
    fullRequestWins();
    ghostingBudgetForcesFull();
    partialLimitForcesFull();
    minuteTickIsSmall();
    printf(failures ? "%d failure(s)\n" : "all refresh manager tests passed\n", failures);
    return failures ? 1 : 0;
}
