// Unit tests for the RefreshManager. Run with ./run-tests.sh (needs a host C++ compiler).
#include <stdio.h>
#include <string.h>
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

static void mergesRegions() {
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    rm.invalidate(Rect(10, 10, 20, 20), "a");
    rm.invalidate(Rect(100, 50, 10, 10), "b");
    CHECK(rm.commit(d, fb));
    CHECK(d.count == 1);
    CHECK(d.log[0].r == Rect(8, 10, 104, 50));
    CHECK(d.log[0].mode == RefreshMode::Partial);
    CHECK(!rm.commit(d, fb));  // nothing pending any more
}

static void fullRequestWins() {
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    rm.invalidate(Rect(0, 0, 10, 10), "small");
    rm.requestFull("app switch");
    rm.commit(d, fb);
    CHECK(d.count == 1 && d.log[0].mode == RefreshMode::FullMono && d.log[0].r == Rect(0, 0, 480, 800));
    CHECK(rm.ghost() == 0 && rm.partialsSinceFull() == 0);
}

static void ghostingBudgetForcesFull() {
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    // Whole-screen partial updates cost 1 screen each; the default budget is 6.
    for (int i = 0; i < 6; i++) { rm.invalidate(Rect(0, 0, 480, 800), "page"); rm.commit(d, fb); }
    CHECK(d.count == 6 && d.log[5].mode == RefreshMode::Partial);
    rm.invalidate(Rect(0, 0, 480, 800), "page");
    rm.commit(d, fb);
    CHECK(d.log[6].mode == RefreshMode::FullMono);
}

static void partialLimitForcesFull() {
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    for (int i = 0; i < 21; i++) { rm.invalidate(Rect(0, 0, 8, 8), "tick"); rm.commit(d, fb); }
    CHECK(d.count == 21);
    CHECK(d.log[19].mode == RefreshMode::Partial);
    CHECK(d.log[20].mode == RefreshMode::FullMono);
}

static void minuteTickIsSmall() {
    // The Clock's minute region must stay a small partial: under a fifth of the screen.
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    rm.invalidate(Rect(24, 259, 432, 141), "minute tick");
    rm.commit(d, fb);
    CHECK(d.log[0].mode == RefreshMode::Partial);
    CHECK(d.log[0].r.area() * 100 / (480 * 800) < 20);
}

static void fullUsesGreyOnlyWhenNeeded() {
    // Partial refreshes are black and white only; grey needs a full refresh, used only if the frame has grey.
    RefreshManager rm; FakeDisplay d; rm.begin(480, 800);
    memset(fb, kPaper, sizeof fb);
    rm.requestFull("plain"); rm.commit(d, fb);
    CHECK(d.log[0].mode == RefreshMode::FullMono);
    fb[1000] = kSoft;
    rm.requestFull("grey"); rm.commit(d, fb);
    CHECK(d.log[1].mode == RefreshMode::FullGray);
    memset(fb, kPaper, sizeof fb);
    // After a grey screen, even a small change must be a full refresh.
    rm.invalidate(Rect(0, 0, 8, 8), "tick"); rm.commit(d, fb);
    CHECK(d.log[2].mode == RefreshMode::FullMono);
    rm.invalidate(Rect(0, 0, 8, 8), "tick"); rm.commit(d, fb);
    CHECK(d.log[3].mode == RefreshMode::Partial);
}

int main() {
    alignsToEightPixels();
    mergesRegions();
    fullUsesGreyOnlyWhenNeeded();
    fullRequestWins();
    ghostingBudgetForcesFull();
    partialLimitForcesFull();
    minuteTickIsSmall();
    printf(failures ? "%d failure(s)\n" : "all refresh manager tests passed\n", failures);
    return failures ? 1 : 0;
}
