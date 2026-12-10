#include "store.h"

namespace relax {

Store& store() {
    static Store value;
    static bool seeded = false;
    if (!seeded) { seeded = true; seedStore(value); }
    return value;
}

PhotoLoader& photoLoader() {
    static PhotoLoader loader = nullptr;
    return loader;
}

void copyText(char* dst, int cap, const char* src) {
    int i = 0;
    for (; src && src[i] && i < cap - 1; i++) dst[i] = src[i];
    dst[i] = 0;
}

void addNoteFirst(const char* from, const char* when, const char* title, const char* body, int voiceSeconds) {
    Store& s = store();
    int n = s.noteCount < kMaxNotes ? s.noteCount : kMaxNotes - 1;
    for (int i = n; i > 0; i--) s.notes[i] = s.notes[i - 1];
    NoteRec& r = s.notes[0];
    copyText(r.from, sizeof r.from, from);
    copyText(r.when, sizeof r.when, when);
    copyText(r.title, sizeof r.title, title);
    copyText(r.body, sizeof r.body, body);
    r.voiceSeconds = voiceSeconds;
    s.noteCount = n + 1;
    s.notesDirty = true;
}

namespace {
void note(Store& s, const char* from, const char* when, const char* title, const char* body, int voice) {
    NoteRec& n = s.notes[s.noteCount++];
    copyText(n.from, sizeof n.from, from);
    copyText(n.when, sizeof n.when, when);
    copyText(n.title, sizeof n.title, title);
    copyText(n.body, sizeof n.body, body);
    n.voiceSeconds = voice;
}
void list(Store& s, const char* name, const char* const* items, const bool* done, int count) {
    ListRec& l = s.lists[s.listCount++];
    copyText(l.name, sizeof l.name, name);
    l.count = count;
    for (int i = 0; i < count; i++) {
        copyText(l.items[i], sizeof l.items[i], items[i]);
        l.done[i] = done[i];
    }
}
void photo(Store& s, const char* name, int scene) {
    PhotoRec& p = s.photos[s.photoCount++];
    copyText(p.name, sizeof p.name, name);
    p.scene = scene;
    p.fileId = -1;
}
}  // namespace

void seedStore(Store& s) {
    s.noteCount = s.listCount = s.photoCount = 0;
    note(s, "Mum", "today 10:12", "Call grandma", "Call grandma at 18:00. She wants to hear about the trip.", 14);
    note(s, "Dad", "today 08:40", "Shopping", "Shopping on the way home: milk, eggs, bread and apples.", 0);
    note(s, "me", "Monday", "Dentist", "Dentist moved to Friday at 9:30.", 0);
    const char* g[] = {"Milk", "Eggs", "Bread", "Apples", "Coffee beans"};
    const bool gd[] = {true, true, false, false, false};
    list(s, "Groceries", g, gd, 5);
    const char* w[] = {"Fix the bike", "Clean the balcony", "Book cinema tickets", "Call Petr"};
    const bool wd[] = {false, true, false, false};
    list(s, "Weekend", w, wd, 4);
    const char* k[] = {"Feed the cat", "Tidy the room", "Homework"};
    const bool kd[] = {true, true, false};
    list(s, "Kids’ chores", k, kd, 3);
    photo(s, "Mountains", 0);
    photo(s, "Sea", 1);
    photo(s, "Forest", 2);
    photo(s, "City at night", 3);
}

}  // namespace relax
