#include "notes_app.h"
#include "../ui.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
const Note kNotes[] = {
    {"Mum", "today 10:12", "Mum · 10:12", "Call grandma", "Call grandma at 18:00. She wants to hear about the trip.", 14},
    {"Dad", "today 08:40", "Dad · 08:40", "Shopping", "Shopping on the way home: milk, eggs, bread and apples.", 0},
    {"me", "Monday", "Me · Mon", "Dentist", "Dentist moved to Friday at 9:30.", 0},
};
constexpr int kCount = sizeof(kNotes) / sizeof(kNotes[0]);
}  // namespace

int NotesApp::itemCount() const { return kCount; }
const char* NotesApp::itemName(int i) const { return kNotes[i].title; }
const char* NotesApp::itemMeta(int i) const { return kNotes[i].meta; }

void NotesApp::drawItem(Canvas& c, int i, const Time&) const {
    const Note& n = kNotes[i];
    TextBuf<48> head;
    head.add("FROM ");
    for (const char* p = n.from; *p; p++) {  // upper case, ASCII
        char ch = *p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p;
        char s[2] = {ch, 0};
        head.add(s);
    }
    head.add(" · ");
    for (const char* p = n.when; *p; p++) {
        char ch = *p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p;
        char s[2] = {ch, 0};
        head.add(s);
    }
    caption(c, kMargin, kTop, head.c_str());

    // The note itself, large, like a sticky note.
    int lines = c.textWrapped(F34_7, kMargin, 170, kContentW, 48, n.body, kInk, 8);
    int y = 170 + lines * 48 + 20;

    if (n.voiceSeconds) {
        TextBuf<24> v;
        v.add("Voice note · 0:").num(n.voiceSeconds, 2);
        int w = Canvas::measure(F20_4, v.c_str()) + 84;
        c.strokeRoundRect((float)kMargin, (float)y, (float)w, 56, 28, 3, kInk);
        c.disc(kMargin + 30.0f, y + 28.0f, 17, kInk);
        const float play[] = {kMargin + 25.0f, y + 19.0f, kMargin + 25.0f, y + 37.0f, kMargin + 39.0f, y + 28.0f};
        c.fillPolygon(play, 3, kPaper);
        c.text(F20_4, kMargin + 62, y + 35, v.c_str(), kInk);
    }

    // Which note this is, at the bottom.
    divider(c, kMargin, 700, kContentW);
    TextBuf<24> pos;
    pos.add("Note ").num(i + 1).add(" of ").num(kCount);
    c.text(F20_4, kMargin, 740, pos.c_str(), kInk);
    textRight(c, F20_4, kScreenW - kMargin, 740, "Swipe for the next", kInk);
}

}  // namespace relax
