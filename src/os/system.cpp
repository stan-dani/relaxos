#include "system.h"
#include "../core/store.h"
#include "../core/text.h"
#include "../core/voice.h"
#include "../gfx/icons.h"
#include "../gen/fonts.h"
#include "dock.h"
#include "status_pill.h"
#include "../core/text.h"

namespace relax {

void System::begin(DisplayDriver& display, uint8_t* framebuffer, uint8_t* scratch) {
    display_ = &display;
    fb_ = framebuffer;
    canvas_ = Canvas(framebuffer, kScreenW, kScreenH);
    scratch_ = Canvas(scratch, kScreenW, kScreenH);
    scratch_.setGreekBelow(30);  // thumbnails: small text as bars (see Canvas::setGreekBelow)
    refresh_.begin(kScreenW, kScreenH);
    refresh_.requestFull("boot");
}

void System::addApp(App& app) {
    if (appCount_ < kMaxApps) apps_[appCount_++] = &app;
}

void System::invalidatePill(const char* reason) { refresh_.invalidate(StatusPill::bounds(kScreenW), reason); }

void System::setTime(const Time& t) {
    bool minuteChanged = hasTime_ && (t.hour != now_.hour || t.minute != now_.minute);
    bool dayChanged = hasTime_ && (t.day != now_.day || t.month != now_.month);
    now_ = t;
    hasTime_ = true;
    if (!appCount_) return;
    if (dayChanged) refresh_.requestFull("new day");
    else if (minuteChanged) {
        if (apps_[current_]->pillShowsTime() && apps_[current_]->showsPill()) invalidatePill("minute tick (pill)");
        apps_[current_]->onMinute(*this);
    }
}

void System::setBattery(float level) {
    int before = (int)(battery_ * 100 + 0.5f), after = (int)(level * 100 + 0.5f);
    battery_ = level;
    if (before != after) invalidatePill("battery level");
}

void System::forceFull(const char* reason) { refresh_.requestFull(reason); }

void System::touchUp(int x, int y, uint32_t ms) {
    now_ms_ = ms;
    InputEvent e;
    if (input_.touchUp(x, y, ms, e)) handle(e);
}

void System::buttonUp(Button b, uint32_t ms) {
    now_ms_ = ms;
    InputEvent e;
    if (input_.buttonUp(b, ms, e)) handle(e);
}

void System::tick(uint32_t ms) {
    now_ms_ = ms;
    InputEvent e;
    if (input_.tick(ms, e)) handle(e);
    if (dockShownPending_) { dockShownPending_ = false; dockUsedAt_ = ms; }
    if (dockOpen_ && dockByButton_ && ms - dockUsedAt_ > kDockButtonWindowMs) setDock(false, "dock timed out");
    // The mock "hears" for 2.5 s after the Listening card is up; the result stays 6 s.
    if (voice_ == Voice::Listening && ms - voiceAt_ > 2500) voiceFinish();
    else if (voice_ == Voice::Result && ms - voiceAt_ > 6000) voiceEnd();
    // The app's deferred work, once the screen is up to date.
    if (appCount_ && !refresh_.pending() && !dockOpen_ && !notice_ && voice_ == Voice::Idle && !input_.active())
        apps_[current_]->onIdle(*this);
}

void System::voiceStart() {
    dockOpen_ = false;
    voice_ = Voice::Listening;
    voiceAt_ = now_ms_;
    refresh_.invalidate(Rect(0, 0, kScreenW, kScreenH), "voice: listening");
}

void System::voiceFinish() {
    const char* text = transcribe();
    copyText(voiceText_, sizeof voiceText_, text);
    const char* where = nullptr;
    if (appCount_ && apps_[current_]->onVoice(*this, text, where) && where) {
        TextBuf<48> w;
        w.add("Added to ").add(where);
        copyText(voiceWhere_, sizeof voiceWhere_, w.c_str());
    } else {
        // A new note: the first words as its title, stamped with the time.
        char title[40];
        int k = 0, words = 0;
        for (; text[k] && k < 39; k++) {
            if (text[k] == ' ' && ++words == 4) break;
            title[k] = text[k];
        }
        title[k] = 0;
        TextBuf<24> when;
        static const char* months[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        when.num(now_.day).add(" ").add(months[(now_.month + 11) % 12]).add(" ").num(now_.hour, 2).add(":").num(now_.minute, 2);
        addNoteFirst("Voice", when.c_str(), title, text, 3);
        copyText(voiceWhere_, sizeof voiceWhere_, "Added to Notes");
    }
    voice_ = Voice::Result;
    voiceAt_ = now_ms_;
    refresh_.invalidate(Rect(0, 0, kScreenW, kScreenH), "voice: result");
}

void System::voiceEnd() {
    voice_ = Voice::Idle;
    refresh_.invalidate(Rect(0, 0, kScreenW, kScreenH), "voice: done");
}

void System::drawVoice(Canvas& c) {
    c.clear(kPaper);
    if (voice_ == Voice::Listening) {
        // Microphone: capsule, cradle, stem, base.
        float cx = kScreenW / 2.0f, cy = 300;
        c.fillRoundRect(cx - 34, cy - 110, 68, 130, 34, kInk);
        c.arc(cx, cy - 20, 70, 0, 180, 10, kInk);
        c.fillRect(Rect((int)cx - 5, (int)cy + 50, 10, 46), kInk);
        c.fillRoundRect(cx - 50, cy + 92, 100, 12, 6, kInk);
        int w = Canvas::measure(F38_7, "Listening…");
        c.text(F38_7, (kScreenW - w) / 2, 500, "Listening…", kInk);
        if (voiceIsMock())
            c.textWrapped(F20_4, 28, 580, kScreenW - 56, 30,
                          "Practice mode: there is no speech-to-text service yet, so a sample sentence is used.", kInk, 4);
        c.text(F20_4, 28, 760, "Hold button 3 to cancel.", kInk);
    } else {
        c.text(F30_7, 28, 150, voiceWhere_, kInk);
        int lines = c.textWrapped(F34_7, 28, 250, kScreenW - 56, 48, voiceText_, kInk, 8);
        c.fillRect(Rect(28, 250 + lines * 48, kScreenW - 56, 2), kInk);
        c.text(F20_4, 28, 760, "Tap to close.", kInk);
    }
}

void System::setDock(bool open, const char* reason) {
    if (dockOpen_ == open) return;
    dockOpen_ = open;
    dockByButton_ = false;
    dockFocus_ = open ? current_ : -1;
    refresh_.invalidate(Dock::region(appCount_), reason);
}

void System::switchTo(int app) {
    dockOpen_ = false;
    dockByButton_ = false;
    dockFocus_ = -1;
    if (app == current_) { refresh_.invalidate(Dock::region(appCount_), "close dock"); return; }
    current_ = app;
    // A fast refresh of the whole screen (~1 s instead of a 2.2 s flash). Its ghosting counts towards
    // the budget, so a clean full refresh still comes after a few switches.
    refresh_.invalidate(Rect(0, 0, kScreenW, kScreenH), "switch app");
}

void System::handle(const InputEvent& e) {
    lastAction_ = actionName(e.action);
    if (notice_) {  // the notice takes all input; a tap or button 1 dismisses it
        if (e.action == Action::Tap || e.action == Action::Select) clearNotice();
        return;
    }
    if (!appCount_) return;
    if (e.action == Action::Tap && !dockOpen_ && apps_[current_]->showsPill()) {  // the status pill: Wi-Fi for the web pages
        Rect p = StatusPill::bounds(kScreenW);
        if (e.x >= p.x - 16 && e.x < p.right() + 16 && e.y >= p.y - 16 && e.y < p.bottom() + 16) {
            webRequested_ = true;
            return;
        }
    }

    // Button 2: the dock, forward in a loop. The first press opens it on the next app.
    if (e.action == Action::DockNext) {
        if (!dockOpen_) {
            dockOpen_ = true;
            dockFocus_ = (current_ + 1) % appCount_;
            refresh_.invalidate(Dock::region(appCount_), "open dock (button)");
        } else {
            int before = dockFocus_;
            dockFocus_ = (dockFocus_ + 1) % appCount_;
            refresh_.invalidate(Dock::cell(before, appCount_).unite(Dock::cell(dockFocus_, appCount_)), "dock: next app");
        }
        dockByButton_ = true;
        dockUsedAt_ = now_ms_;
        return;
    }
    // The voice assistant's cards take the input while shown.
    if (voice_ != Voice::Idle) {
        if (voice_ == Voice::Result && (e.action == Action::Tap || e.action == Action::Select || e.action == Action::Back)) voiceEnd();
        else if (voice_ == Voice::Listening && e.action == Action::Back) voiceEnd();  // hold button 3: cancel
        return;
    }
    // Button 1 hold: the voice assistant.
    if (e.action == Action::Voice) { voiceStart(); return; }
    if (e.action == Action::Sleep) { sleepRequested_ = true; if (dockOpen_) setDock(false, "sleep"); return; }

    if (dockOpen_) {
        switch (e.action) {
            case Action::Tap: {
                int i = Dock::hit(e.x, e.y, appCount_);
                if (i >= 0) switchTo(i);
                else setDock(false, "close dock");
                return;
            }
            case Action::Select: switchTo(dockFocus_); return;  // the dock is open: it was used < 2 s ago
            case Action::SwipeLeft:
            case Action::Back: setDock(false, "close dock"); return;
            case Action::Next: setDock(false, "close dock"); break;  // button 3 goes on to the app
            default: return;
        }
    }
    if (e.action == Action::EdgeSwipe) { setDock(true, "open dock"); return; }
    bool pillBefore = apps_[current_]->pillShowsTime();
    apps_[current_]->onEvent(*this, e);
    if (pillBefore != apps_[current_]->pillShowsTime()) invalidatePill("pill content");
}

void System::render() {
    // Draw only what will be refreshed: the rest of the framebuffer already holds the last frame.
    canvas_.setClip(refresh_.pendingRegion());
    canvas_.clear(kPaper);
    if (appCount_) apps_[current_]->draw(canvas_, *this);
    TextBuf<8> text;
    bool timeStops = sleepBanner_ && !sleepTimeLive_;  // asleep with no updates: no frozen time
    if (!appCount_ || (apps_[current_]->pillShowsTime() && !timeStops)) text.num(now_.hour, 2).add(":").num(now_.minute, 2);
    else text.num((int)(battery_ * 100 + 0.5f)).add("%");
    Rect pill = StatusPill::bounds(kScreenW);
    if (voice_ != Voice::Idle) drawVoice(canvas_);
    if (notice_) {
        canvas_.clear(kPaper);
        canvas_.text(F30_7, 28, 150, notice_, kInk);
        canvas_.textWrapped(F22_6, 28, 210, kScreenW - 56, 34, noticeBody_, kInk, 14);
        canvas_.fillRect(Rect(28, 700, kScreenW - 56, 2), kInk);
        canvas_.text(F20_4, 28, 740, "Tap to use RelaxOS without Wi-Fi.", kInk);
    }
    bool pillOn = !appCount_ || notice_ || apps_[current_]->showsPill();
    if (pillOn && sleepBanner_) StatusPill::drawAsleep(canvas_, pill.x, pill.y, sleepBanner_);
    else if (pillOn) StatusPill::draw(canvas_, pill.x, pill.y, text.c_str(), battery_, online_);
    if (dockOpen_ && !notice_ && voice_ == Voice::Idle) Dock::draw(canvas_, apps_, appCount_, current_, dockFocus_);
    if (infoBanner_ && !sleepBanner_) {
        const char* line = infoBanner_;
        Rect b = sleepBannerRect();
        canvas_.fillRect(b, kInk);
        int w = Canvas::measure(F20_4, line);
        canvas_.text(F20_4, (kScreenW - w) / 2, b.y + 40, line, kPaper);
    }
    canvas_.resetClip();
}

bool System::step() {
    if (!display_ || !refresh_.pending()) return false;
    render();
    bool appOnly = appCount_ && !dockOpen_ && voice_ == Voice::Idle && !notice_;
    refresh_.setPartialLimit(appOnly ? apps_[current_]->partialsBeforeFull() : 0);
    bool done = refresh_.commit(*display_, fb_);
    if (done && dockOpen_ && dockByButton_) dockShownPending_ = true;  // the refresh may have taken a second
    return done;
}

void System::setOnline(bool online) {
    if (online == online_) return;
    online_ = online;
    refresh_.invalidate(StatusPill::bounds(kScreenW), online ? "online" : "offline");
}

void System::openApp(const char* name) {
    for (int i = 0; i < appCount_; i++) {
        const char* a = apps_[i]->name();
        int k = 0;
        while (a[k] && a[k] == name[k]) k++;
        if (!a[k] && !name[k]) { switchTo(i); return; }
    }
}

void System::openApp(const char* name, int item) {
    openApp(name);
    const char* a = appCount_ ? apps_[current_]->name() : "";
    int k = 0;
    while (name && a[k] && a[k] == name[k]) k++;
    if (item >= 0 && name && !a[k] && !name[k]) {
        apps_[current_]->openItem(*this, item);
        refresh_.requestFull("open an item");
    }
}

void System::appDataChanged(const char* appName) {
    if (!appCount_ || notice_) return;
    const char* a = apps_[current_]->name();
    if (a[0] == 'W' && a[1] == 'a' && a[2] == 'l' && a[3] == 'l' && !a[4]) {  // the Wall shows every app's data
        refresh_.invalidate(Rect(0, 0, kScreenW, kScreenH), "new data");
        return;
    }
    int i = 0;
    while (a[i] && a[i] == appName[i]) i++;
    if (a[i] || appName[i]) return;
    refresh_.invalidate(Rect(0, 0, kScreenW, kScreenH), "new data");
}

void System::showNotice(const char* title, const char* body) {
    notice_ = title;
    noticeBody_ = body;
    dockOpen_ = false;
    refresh_.requestFull("notice");
}

void System::clearNotice() {
    if (!notice_) return;
    notice_ = nullptr;
    noticeBody_ = nullptr;
    refresh_.requestFull("notice closed");
}

void System::setInfoBanner(const char* text) {
    if (text == infoBanner_) return;
    infoBanner_ = text;
    refresh_.invalidate(sleepBannerRect(), text ? "info line" : "info line gone");
}

void System::renderPending() {
    render();
    refresh_.discard();
}

void System::renderWithoutRefresh() {
    refresh_.requestFull("match the panel");
    render();
    refresh_.discard();
}

System::Snapshot System::snapshot() const {
    Snapshot s;
    s.app = current_;
    s.appState = appCount_ ? apps_[current_]->saveState() : 0;
    return s;
}

void System::restore(const Snapshot& s) {
    if (s.app < 0 || s.app >= appCount_) return;
    current_ = s.app;
    apps_[current_]->restoreState(s.appState);
    refresh_.requestFull("restored after sleep");
}

void System::setSleepBanner(const char* text, bool timeLive) {
    if (text == sleepBanner_ && timeLive == sleepTimeLive_) return;  // (already on screen)
    if (sleepTimeLive_ != timeLive) invalidatePill("pill while asleep");
    sleepTimeLive_ = timeLive;
    sleepBanner_ = text;
    Rect p = StatusPill::bounds(kScreenW);
    refresh_.invalidate(Rect(p.x - 4, p.y - 4, p.w + 8, p.h + 8), text ? "asleep" : "awake");
}

}  // namespace relax
