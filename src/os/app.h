// The app contract. Apps never touch the panel: they draw into a canvas and tell the system which
// region changed; the RefreshManager decides how it reaches the screen.
#pragma once
#include "../gfx/canvas.h"
#include "../gfx/icons.h"
#include "input.h"

namespace relax {

// What the system offers an app.
class Context {
public:
    virtual void invalidate(const Rect& r, const char* reason) = 0;  // partial update of r
    virtual void requestFull(const char* reason) = 0;                 // full refresh
    virtual const Time& time() const = 0;
    // A second 480 x 800 buffer for drawing off screen (list thumbnails).
    virtual Canvas& scratch() = 0;
    // Opens another app by name ("Weather"); the Wall's widgets use it.
    virtual void openApp(const char* name) { (void)name; }
    // Opens the app on one of its things: a photo, a game, a book, a Drift scene (the Wall's widgets).
    virtual void openApp(const char* name, int item) { (void)item; openApp(name); }
    // The battery, 0..1 (-1 unknown), and whether Wi-Fi is on.
    virtual float batteryLevel() const { return -1; }
    virtual bool wifiOn() const { return false; }
    // Milliseconds since start (for apps that pace something: Drift's frames).
    virtual uint32_t ms() const { return 0; }
    // The same as a tap on the status pill: Wi-Fi on for the setup app (when the pill is hidden).
    virtual void openWeb() {}
};

class App {
public:
    virtual const char* name() const = 0;
    virtual Icon icon() const = 0;

    // Handle an action; return true if the app used it.
    virtual bool onEvent(Context& ctx, const InputEvent& e) = 0;
    // Draw the whole current view (the system adds the status pill and the dock on top).
    virtual void draw(Canvas& c, Context& ctx) = 0;
    // Called when the minute changes; invalidate whatever shows the time.
    virtual void onMinute(Context& ctx) { (void)ctx; }
    // The pill shows the time, unless the app already shows it big (then it shows the battery).
    virtual bool pillShowsTime() const { return true; }
    // False: the app uses the whole screen and the status pill is not drawn (a full-screen wall).
    virtual bool showsPill() const { return true; }
    // Show one of the app's things right away (called after the app is switched to).
    virtual void openItem(Context& ctx, int item) { (void)ctx; (void)item; }
    // The voice assistant heard `text` while this app was open. Return true if the app used it
    // (and say where in `where`, "Groceries"); otherwise the system makes it a note.
    virtual bool onVoice(Context& ctx, const char* text, const char*& where) { (void)ctx; (void)text; (void)where; return false; }
    // Work that should wait until the screen shows the latest change (the computer's chess move
    // after the player's move is on screen). Called while nothing is waiting to be drawn.
    virtual void onIdle(Context& ctx) { (void)ctx; }
    // True while onIdle() still has work: the Sticky does not sleep meanwhile.
    virtual bool busy() const { return false; }
    // How many partial updates may come before a full refresh, while this app is on screen.
    // 0: the system's limits (20 partials, or about 6 screens' worth). Drift allows more to try
    // how far the panel holds up.
    virtual int partialsBeforeFull() const { return 0; }
    // Awake but idle, the Sticky light-sleeps until the next minute; an app that animates (the
    // Wall's Drift widgets) says how soon it wants onIdle again, in ms (-1: no need).
    virtual int idleIn(uint32_t nowMs) const { (void)nowMs; return -1; }
    // While the device sleeps: seconds until this screen needs redrawing (-1: never, it does not
    // change on its own). The Clock asks for the next minute, Weather and Calendar for the next hour.
    virtual int wakeIn(const Time& t) const { (void)t; return -1; }
    // That wake needs Wi-Fi first (new weather, calendar). `shown`: the time on screen now.
    virtual bool wakeNeedsNetwork(const Time& shown) const { (void)shown; return false; }
    // What is on screen, as a small number, kept through deep sleep (the chip restarts on waking).
    virtual int saveState() const { return 0; }
    virtual void restoreState(int state) { (void)state; }
};

}  // namespace relax
