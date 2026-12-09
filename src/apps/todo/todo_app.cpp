#include "todo_app.h"
#include "../ui.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
struct List {
    const char* name;
    int count;
    const char* items[TodoApp::kMaxItems];
    bool done[TodoApp::kMaxItems];
};
const List kListsData[TodoApp::kLists] = {
    {"Groceries", 5, {"Milk", "Eggs", "Bread", "Apples", "Coffee beans"}, {true, true, false, false, false}},
    {"Weekend", 4, {"Fix the bike", "Clean the balcony", "Book cinema tickets", "Call Petr"}, {false, true, false, false}},
    {"Kids’ chores", 3, {"Feed the cat", "Tidy the room", "Homework"}, {true, true, false}},
};

void copy(char* dst, int cap, const char* src) {
    int i = 0;
    for (; src[i] && i < cap - 1; i++) dst[i] = src[i];
    dst[i] = 0;
}
}  // namespace

TodoApp::TodoApp() {
    for (int l = 0; l < kLists; l++)
        for (int i = 0; i < kMaxItems; i++) done_[l][i] = kListsData[l].done[i];
}

int TodoApp::doneCount(int l) const {
    int n = 0;
    for (int i = 0; i < kListsData[l].count; i++) n += done_[l][i] ? 1 : 0;
    return n;
}

void TodoApp::toggle(int l, int i) {
    if (l >= 0 && l < kLists && i >= 0 && i < kListsData[l].count) done_[l][i] = !done_[l][i];
}

const char* TodoApp::subtitle() const {
    int left = 0;
    for (int l = 0; l < kLists; l++) left += kListsData[l].count - doneCount(l);
    TextBuf<40> s;
    s.add("3 lists · ").num(left).add(left == 1 ? " thing left" : " things left");
    copy(subtitle_, sizeof subtitle_, s.c_str());
    return subtitle_;
}

const char* TodoApp::itemName(int i) const { return kListsData[i].name; }

const char* TodoApp::itemMeta(int i) const {
    TextBuf<16> m;
    m.num(doneCount(i)).add(" of ").num(kListsData[i].count);
    copy(meta_[i], sizeof meta_[i], m.c_str());
    return meta_[i];
}

void TodoApp::drawItem(Canvas& c, int l, const Time&) const {
    const List& list = kListsData[l];
    TextBuf<24> head;
    head.num(doneCount(l)).add(" OF ").num(list.count).add(" DONE");
    caption(c, kMargin, kTop, head.c_str());
    c.text(F38_7, kMargin, 150, list.name, kInk, -0.02f * 38);
    divider(c, kMargin, kRowTop - 12, kContentW);
    for (int i = 0; i < list.count; i++) {
        int y = kRowTop + i * kRowH;
        bool d = done_[l][i];
        checkbox(c, (float)kMargin, y + 18.0f, 38, d);
        int w = c.text(F22_6, kMargin + 60, y + 45, list.items[i], kInk);
        if (d) c.fillRect(Rect(kMargin + 56, y + 36, w + 8, 3), kInk);  // struck through
        divider(c, kMargin + 60, y + kRowH - 2, kContentW - 60);
    }
    c.text(F20_4, kMargin, 740, "Tap an item to tick it.", kInk);
}

bool TodoApp::onFullEvent(Context& ctx, const InputEvent& e) {
    int l = index_, n = kListsData[l].count, item = -1;
    if (e.action == Action::Tap) {
        if (e.y >= kRowTop && e.y < kRowTop + n * kRowH) item = (e.y - kRowTop) / kRowH;
    } else if (e.action == Action::Select) {  // button 1: tick the first open item
        for (int i = 0; i < n && item < 0; i++)
            if (!done_[l][i]) item = i;
    }
    if (item < 0) return false;
    toggle(l, item);
    ctx.invalidate(Rect(0, kRowTop + item * kRowH, kScreenW, kRowH), "tick item");
    ctx.invalidate(Rect(0, kTop - 20, 240, 28), "done count");
    return true;
}

}  // namespace relax
