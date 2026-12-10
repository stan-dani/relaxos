#include "todo_app.h"
#include "../ui.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

int TodoApp::itemCount() const { return store().listCount; }

int TodoApp::doneCount(int l) const {
    const ListRec& list = store().lists[l];
    int n = 0;
    for (int i = 0; i < list.count; i++) n += list.done[i] ? 1 : 0;
    return n;
}

void TodoApp::toggle(int l, int i) {
    Store& s = store();
    if (l < 0 || l >= s.listCount || i < 0 || i >= s.lists[l].count) return;
    s.lists[l].done[i] = !s.lists[l].done[i];
    s.listsDirty = true;
}

const char* TodoApp::subtitle() const {
    int left = 0;
    for (int l = 0; l < store().listCount; l++) left += store().lists[l].count - doneCount(l);
    TextBuf<40> s;
    s.num(store().listCount).add(store().listCount == 1 ? " list · " : " lists · ").num(left).add(left == 1 ? " thing left" : " things left");
    copyText(subtitle_, sizeof subtitle_, s.c_str());
    return subtitle_;
}

const char* TodoApp::itemName(int i) const { return store().lists[i].name; }

const char* TodoApp::itemMeta(int i) const {
    TextBuf<16> m;
    m.num(doneCount(i)).add(" of ").num(store().lists[i].count);
    copyText(meta_[i % 4], 16, m.c_str());
    return meta_[i % 4];
}

void TodoApp::drawItem(Canvas& c, int l, const Time&) const {
    const ListRec& list = store().lists[l];
    TextBuf<24> head;
    head.num(doneCount(l)).add(" OF ").num(list.count).add(" DONE");
    caption(c, kMargin, kTop, head.c_str());
    c.text(F38_7, kMargin, 150, list.name, kInk, -0.02f * 38);
    divider(c, kMargin, kRowTop - 12, kContentW);
    for (int i = 0; i < list.count; i++) {
        int y = kRowTop + i * kRowH;
        bool d = list.done[i];
        checkbox(c, (float)kMargin, y + 14.0f, 36, d);
        int w = c.text(F22_6, kMargin + 60, y + 40, list.items[i], kInk);
        if (d) c.fillRect(Rect(kMargin + 56, y + 31, w + 8, 3), kInk);  // struck through
        divider(c, kMargin + 60, y + kRowH - 2, kContentW - 60);
    }
    if (!list.count) c.text(F22_6, kMargin, kRowTop + 40, "This list is empty.", kInk);
    c.text(F20_4, kMargin, 760, "Tap an item to tick it.", kInk);
}

bool TodoApp::onFullEvent(Context& ctx, const InputEvent& e) {
    int l = index_, n = store().lists[l].count, item = -1;
    if (e.action == Action::Tap) {
        if (e.y >= kRowTop && e.y < kRowTop + n * kRowH) item = (e.y - kRowTop) / kRowH;
    } else if (e.action == Action::Select) {  // button 1: tick the first open item
        for (int i = 0; i < n && item < 0; i++)
            if (!store().lists[l].done[i]) item = i;
    }
    if (item < 0) return false;
    toggle(l, item);
    ctx.invalidate(Rect(0, kRowTop + item * kRowH, kScreenW, kRowH), "tick item");
    ctx.invalidate(Rect(0, kTop - 20, 240, 28), "done count");
    return true;
}

bool TodoApp::onVoice(Context& ctx, const char* text, const char*& where) {
    if (!full_ || index_ >= store().listCount) return false;
    ListRec& l = store().lists[index_];
    if (l.count >= kMaxListItems) return false;
    copyText(l.items[l.count], sizeof l.items[l.count], text);
    l.done[l.count] = false;
    l.count++;
    store().listsDirty = true;
    where = l.name;
    ctx.invalidate(Rect(0, 0, kScreenW, kScreenH), "voice item");
    return true;
}

}  // namespace relax
