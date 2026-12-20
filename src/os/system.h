// The system: owns the framebuffers, the RefreshManager, input and the apps; draws the current app,
// then the status pill and the dock over it; turns every change into the smallest refresh.
#pragma once
#include "app.h"
#include "input.h"
#include "refresh_manager.h"
#include "dock.h"

namespace relax {

class System : public Context {
public:
    static constexpr int kMaxApps = Dock::kPerColumn * Dock::kMaxColumns;  // 24
    // A dock opened or moved with button 2 closes by itself after this long without another press,
    // counted from when the panel has finished showing the change (a refresh takes ~1 s);
    // until then button 1 selects in the dock.
    static constexpr uint32_t kDockButtonWindowMs = 4000;

    // `framebuffer` and `scratch` each hold kScreenW * kScreenH bytes (PSRAM on the device).
    void begin(DisplayDriver& display, uint8_t* framebuffer, uint8_t* scratch);
    void addApp(App& app);

    void setTime(const Time& t);
    void setBattery(float level);  // 0..1
    void setOnline(bool online);   // Wi-Fi connected: shown in the status pill
    // New data for the app called `appName` (a fresh forecast, say): redraw it if it is on screen.
    void appDataChanged(const char* appName);
    // A full-screen message over the apps (Wi-Fi setup, say). A tap or button 1 dismisses it.
    // Both strings must stay valid while it is shown.
    void showNotice(const char* title, const char* body);
    void clearNotice();
    bool noticeShown() const { return notice_ != nullptr; }
    // Nothing waiting: no refresh due, no touch or held button, no dock or voice timer running.
    // The platform may then sleep until the next minute, a button or a touch.
    // How soon the app wants to run again while the Sticky light-sleeps (ms, -1: next minute is fine).
    int idleIn() const { return appCount_ ? apps_[current_]->idleIn(now_ms_) : -1; }
    bool idle() const {
        return !refresh_.pending() && !input_.active() && !dockOpen_ && voice_ == Voice::Idle &&
               !(appCount_ && apps_[current_]->busy());
    }
    void forceFull(const char* reason);

    // Raw input from the hardware layer. `ms` is a monotonic millisecond clock.
    uint32_t ms() const override { return now_ms_; }
    void touchDown(int x, int y, uint32_t ms) { now_ms_ = ms; input_.touchDown(x, y, ms); }
    void touchMove(int x, int y, uint32_t ms) { now_ms_ = ms; input_.touchMove(x, y, ms); }
    void touchUp(int x, int y, uint32_t ms);
    void buttonDown(Button b, uint32_t ms) {
        now_ms_ = ms;
        if (dockOpen_) dockUsedAt_ = ms;  // a press in progress keeps the dock open
        input_.buttonDown(b, ms);
    }
    void buttonUp(Button b, uint32_t ms);
    void tick(uint32_t ms);

    // Act on one action (also used by tests).
    void handle(const InputEvent& e);

    // Draw and push whatever is pending. Returns true if the panel was updated.
    bool step();

    const uint8_t* framebuffer() const { return fb_; }
    const RefreshManager& refresh() const { return refresh_; }
    const char* lastAction() const { return lastAction_; }
    int currentApp() const { return current_; }
    // Deep sleep (phase 5): what is on screen, to come back to after waking.
    struct Snapshot { int app; int appState; };
    Snapshot snapshot() const;
    void restore(const Snapshot& s);
    // A bar at the bottom over everything ("Asleep since 10:32 · press a button"); null removes it.
    // Asleep: the pill turns black with a moon and `since` ("20:36", when it fell asleep); nullptr
    // when awake. timeLive: the screen keeps being updated while asleep (the Clock).
    void setSleepBanner(const char* since, bool timeLive = false);
    const char* sleepBanner() const { return sleepBanner_; }
    // A line in the same place while awake ("Web pages: http://..."), nullptr to remove it.
    void setInfoBanner(const char* text);
    // While asleep: seconds until the screen needs redrawing (-1 never), and whether Wi-Fi is needed.
    int wakeIn() const { return appCount_ && !notice_ ? apps_[current_]->wakeIn(now_) : -1; }
    bool wakeNeedsNetwork(const Time& shown) const { return appCount_ && apps_[current_]->wakeNeedsNetwork(shown); }
    // After deep sleep: draw the whole screen into the framebuffer without refreshing, to match
    // what the panel still shows; and the refresh counters to carry over.
    void renderWithoutRefresh();
    // Draws what changed into the framebuffer and forgets the refresh: the caller refreshes the
    // panel itself (after deep sleep, the whole screen in one pass).
    void renderPending();
    // A fast refresh of the whole screen at the next step (not a full one).
    void invalidateAll(const char* reason) { refresh_.invalidate(Rect(0, 0, kScreenW, kScreenH), reason); }
    Rect pendingRegion() const { return refresh_.pendingRegion(); }
    int partialsSinceFull() const { return refresh_.partialsSinceFull(); }
    float battery() const { return battery_; }
    float ghost() const { return refresh_.ghost(); }
    void restoreRefreshCounters(int partials, float ghost) { refresh_.restoreCounters(partials, ghost); }
    // A tap on the status pill: the user wants the web pages (Wi-Fi on). Reading clears it.
    bool takeWebRequest() { bool r = webRequested_; webRequested_ = false; return r; }
    // Button 2 held: the device should go to sleep now (the Sticky: deep sleep). Reading clears it.
    bool takeSleepRequest() { bool r = sleepRequested_; sleepRequested_ = false; return r; }
    void requestSleep() { sleepRequested_ = true; }  // the setup app's "Sleep now"
    void openWeb() override { webRequested_ = true; }
    const char* currentAppName() const { return appCount_ ? apps_[current_]->name() : ""; }
    static Rect sleepBannerRect() { return Rect(0, kScreenH - 64, kScreenW, 64); }
    bool dockOpen() const { return dockOpen_; }

    // Context
    void invalidate(const Rect& r, const char* reason) override { refresh_.invalidate(r, reason); }
    void requestFull(const char* reason) override { refresh_.requestFull(reason); }
    void openApp(const char* name) override;
    void openApp(const char* name, int item) override;
    float batteryLevel() const override { return battery_; }
    bool wifiOn() const override { return online_; }
    const Time& time() const override { return now_; }
    Canvas& scratch() override { return scratch_; }

private:
    void render();
    void switchTo(int app);
    void setDock(bool open, const char* reason);
    void invalidatePill(const char* reason);

    uint8_t* fb_ = nullptr;
    Canvas canvas_, scratch_;
    RefreshManager refresh_;
    InputManager input_;
    DisplayDriver* display_ = nullptr;
    App* apps_[kMaxApps] = {};
    int appCount_ = 0, current_ = 0;
    bool dockOpen_ = false;
    bool sleepRequested_ = false;
    bool dockByButton_ = false;  // opened/moved with button 2: closes after kDockButtonWindowMs
    int dockFocus_ = -1;
    uint32_t now_ms_ = 0, dockUsedAt_ = 0;
    bool dockShownPending_ = false;  // a dock change was refreshed: restart the window at the next tick
    Time now_;
    bool hasTime_ = false;
    float battery_ = 0.82f;
    bool online_ = false;
    // Voice assistant (hold button 1): listening, then the result, each a full-screen card.
    enum class Voice { Idle, Listening, Result } voice_ = Voice::Idle;
    uint32_t voiceAt_ = 0;
    char voiceText_[120] = {0};
    char voiceWhere_[48] = {0};
    void voiceStart();
    void voiceFinish();
    void voiceEnd();
    void drawVoice(Canvas& c);
    const char* notice_ = nullptr;
    const char* sleepBanner_ = nullptr;
    const char* infoBanner_ = nullptr;
    bool sleepTimeLive_ = false, webRequested_ = false;
    const char* noticeBody_ = nullptr;
    const char* lastAction_ = "none";
};

}  // namespace relax
