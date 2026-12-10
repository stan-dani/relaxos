#include "notes_app.h"
#include "../ui.h"
#include "../../core/store.h"
#include "../../core/text.h"
#include "../../gen/fonts.h"

namespace relax {

namespace {
void addUpper(TextBuf<64>& b, const char* s) {
    for (const char* p = s; *p; p++) {
        char ch = *p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p;
        char t[2] = {ch, 0};
        b.add(t);
    }
}
}  // namespace

int NotesApp::itemCount() const { return store().noteCount; }
const char* NotesApp::itemName(int i) const { return store().notes[i].title; }

const char* NotesApp::subtitle() const {
    TextBuf<40> s;
    int n = store().noteCount;
    s.num(n).add(n == 1 ? " note" : " notes").add(" · newest first");
    copyText(subtitle_, sizeof subtitle_, s.c_str());
    return subtitle_;
}

const char* NotesApp::itemMeta(int i) const {
    const NoteRec& n = store().notes[i];
    TextBuf<40> m;
    m.add(n.from[0] ? n.from : "Note");
    char* out = meta_[i % 4];
    copyText(out, 40, m.c_str());
    if (out[0] >= 'a' && out[0] <= 'z') out[0] = (char)(out[0] - 32);
    return out;
}

void NotesApp::drawItem(Canvas& c, int i, const Time&) const {
    const NoteRec& n = store().notes[i];
    TextBuf<64> head;
    if (n.from[0]) { head.add("FROM "); addUpper(head, n.from); }
    if (n.when[0]) { if (n.from[0]) head.add(" · "); addUpper(head, n.when); }
    caption(c, kMargin, kTop, head.c_str());

    // The note itself, large, like a sticky note.
    int lines = c.textWrapped(F34_7, kMargin, 170, kContentW, 48, n.body, kInk, 10);
    int y = 170 + lines * 48 + 20;

    if (n.voiceSeconds) {
        TextBuf<24> v;
        v.add("Voice note · ").num(n.voiceSeconds / 60).add(":").num(n.voiceSeconds % 60, 2);
        int w = Canvas::measure(F20_4, v.c_str()) + 84;
        c.strokeRoundRect((float)kMargin, (float)y, (float)w, 56, 28, 3, kInk);
        c.disc(kMargin + 30.0f, y + 28.0f, 17, kInk);
        const float play[] = {kMargin + 25.0f, y + 19.0f, kMargin + 25.0f, y + 37.0f, kMargin + 39.0f, y + 28.0f};
        c.fillPolygon(play, 3, kPaper);
        c.text(F20_4, kMargin + 62, y + 35, v.c_str(), kInk);
    }

    divider(c, kMargin, 700, kContentW);
    TextBuf<24> pos;
    pos.add("Note ").num(i + 1).add(" of ").num(store().noteCount);
    c.text(F20_4, kMargin, 740, pos.c_str(), kInk);
    if (store().noteCount > 1) textRight(c, F20_4, kScreenW - kMargin, 740, "Swipe for the next", kInk);
}

}  // namespace relax
