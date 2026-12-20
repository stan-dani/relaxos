#if defined(ARDUINO)
#include "storage.h"
#include <LittleFS.h>
#include "../../core/store.h"
#include "../../core/wall.h"
#include "../../core/books.h"
#include "../../apps/apps.h"

namespace relax {
namespace storage {

namespace {
bool readJson(const char* path, JsonDocument& doc) {
    if (!LittleFS.exists(path)) return false;
    File f = LittleFS.open(path, "r");
    if (!f) return false;
    bool ok = !deserializeJson(doc, f);
    f.close();
    return ok;
}
void writeJson(const char* path, const JsonDocument& doc) {
    File f = LittleFS.open(path, "w");
    if (!f) return;
    serializeJson(doc, f);
    f.close();
}
void notesTo(JsonArray a) {
    const Store& s = store();
    for (int i = 0; i < s.noteCount; i++) {
        JsonObject o = a.add<JsonObject>();
        o["from"] = s.notes[i].from;
        o["when"] = s.notes[i].when;
        o["title"] = s.notes[i].title;
        o["body"] = s.notes[i].body;
        o["voice"] = s.notes[i].voiceSeconds;
    }
}
void listsTo(JsonArray a) {
    const Store& s = store();
    for (int l = 0; l < s.listCount; l++) {
        JsonObject o = a.add<JsonObject>();
        o["name"] = s.lists[l].name;
        JsonArray items = o["items"].to<JsonArray>();
        for (int i = 0; i < s.lists[l].count; i++) {
            JsonObject it = items.add<JsonObject>();
            it["text"] = s.lists[l].items[i];
            it["done"] = s.lists[l].done[i];
        }
    }
}
void photosTo(JsonArray a) {
    const Store& s = store();
    for (int i = 0; i < s.photoCount; i++) {
        JsonObject o = a.add<JsonObject>();
        o["name"] = s.photos[i].name;
        o["scene"] = s.photos[i].scene;
        o["file"] = s.photos[i].fileId;
    }
}
bool loadPhotoBits(int fileId, uint8_t* bits) {
    File f = LittleFS.open(photoPath(fileId), "r");
    if (!f) return false;
    size_t n = f.read(bits, kPhotoBytes);
    f.close();
    return n == (size_t)kPhotoBytes;
}
}  // namespace

String photoPath(int fileId) { return String("/photo_") + fileId + ".bin"; }

bool setNotes(JsonArrayConst a) {
    Store& s = store();
    s.noteCount = 0;
    for (JsonObjectConst o : a) {
        if (s.noteCount >= kMaxNotes) break;
        NoteRec& n = s.notes[s.noteCount++];
        copyText(n.from, sizeof n.from, o["from"] | "");
        copyText(n.when, sizeof n.when, o["when"] | "");
        copyText(n.title, sizeof n.title, o["title"] | "Note");
        copyText(n.body, sizeof n.body, o["body"] | "");
        n.voiceSeconds = o["voice"] | 0;
    }
    return true;
}

bool setLists(JsonArrayConst a) {
    Store& s = store();
    s.listCount = 0;
    for (JsonObjectConst o : a) {
        if (s.listCount >= kMaxLists) break;
        ListRec& l = s.lists[s.listCount++];
        copyText(l.name, sizeof l.name, o["name"] | "List");
        l.count = 0;
        for (JsonObjectConst it : o["items"].as<JsonArrayConst>()) {
            if (l.count >= kMaxListItems) break;
            copyText(l.items[l.count], sizeof l.items[l.count], it["text"] | "");
            l.done[l.count] = it["done"] | false;
            l.count++;
        }
    }
    return true;
}

bool setPhotos(JsonArrayConst a) {
    Store& s = store();
    // Delete uploaded files that are no longer listed.
    for (int i = 0; i < s.photoCount; i++) {
        if (s.photos[i].scene >= 0) continue;
        bool kept = false;
        for (JsonObjectConst o : a) kept |= (o["file"] | -2) == s.photos[i].fileId && (o["scene"] | 0) < 0;
        if (!kept) LittleFS.remove(photoPath(s.photos[i].fileId));
    }
    s.photoCount = 0;
    for (JsonObjectConst o : a) {
        if (s.photoCount >= kMaxPhotos) break;
        PhotoRec& p = s.photos[s.photoCount++];
        copyText(p.name, sizeof p.name, o["name"] | "Photo");
        p.scene = o["scene"] | 0;
        p.fileId = o["file"] | -1;
    }
    return true;
}

int newPhotoId() {
    int id = 1;
    for (int i = 0; i < store().photoCount; i++)
        if (store().photos[i].fileId >= id) id = store().photos[i].fileId + 1;
    return id;
}

bool addPhoto(int fileId, const char* name) {
    Store& s = store();
    if (s.photoCount >= kMaxPhotos) return false;
    PhotoRec& p = s.photos[s.photoCount++];
    copyText(p.name, sizeof p.name, name && name[0] ? name : "Photo");
    p.scene = -1;
    p.fileId = fileId;
    savePhotos();
    return true;
}

void saveNotes() { JsonDocument d; notesTo(d.to<JsonArray>()); writeJson("/notes.json", d); store().notesDirty = false; }
void saveLists() { JsonDocument d; listsTo(d.to<JsonArray>()); writeJson("/lists.json", d); store().listsDirty = false; }
void savePhotos() { JsonDocument d; photosTo(d.to<JsonArray>()); writeJson("/photos.json", d); }

void load() {
    photoLoader() = loadPhotoBits;
    JsonDocument d;
    if (readJson("/walls.json", d)) setWalls(d.as<JsonObjectConst>()); else { seedWalls(walls()); saveWalls(); }
    d.clear();
    if (readJson("/notes.json", d)) setNotes(d.as<JsonArrayConst>()); else saveNotes();
    d.clear();
    if (readJson("/lists.json", d)) setLists(d.as<JsonArrayConst>()); else saveLists();
    d.clear();
    if (readJson("/photos.json", d)) {
        // Load without deleting anything: setPhotos would remove files the old list does not hold.
        Store& s = store();
        s.photoCount = 0;
        for (JsonObjectConst o : d.as<JsonArrayConst>()) {
            if (s.photoCount >= kMaxPhotos) break;
            PhotoRec& p = s.photos[s.photoCount++];
            copyText(p.name, sizeof p.name, o["name"] | "Photo");
            p.scene = o["scene"] | 0;
            p.fileId = o["file"] | -1;
        }
    } else savePhotos();
}

// ---- Walls (core/wall.h): /walls.json ----
// {"current":0,"walls":[{"name":"Morning","widgets":[{"kind":"clock-large","col":0,"row":0,"w":4,"h":2,"opt":0}]}],
//  "kinds":[…]}  (kinds only when sent to the web page: what can be put on a wall)
void wallsJson(String& out, bool withKinds) {
    JsonDocument d;
    const Walls& ws = walls();
    d["current"] = ws.current;
    JsonArray a = d["walls"].to<JsonArray>();
    for (int i = 0; i < ws.count; i++) {
        JsonObject o = a.add<JsonObject>();
        o["name"] = ws.walls[i].name;
        o["style"] = wallStyleInfo(ws.walls[i].style).id;
        o["full"] = ws.walls[i].full;
        JsonArray wa = o["widgets"].to<JsonArray>();
        for (int k = 0; k < ws.walls[i].count; k++) {
            const Widget& w = ws.walls[i].widgets[k];
            JsonObject x = wa.add<JsonObject>();
            x["kind"] = widgetInfo(w.kind).id;
            x["col"] = w.col; x["row"] = w.row; x["w"] = w.w; x["h"] = w.h; x["opt"] = w.opt;
            if (w.pick[0]) x["pick"] = w.pick;
            if (w.speed) x["speed"] = w.speed;
        }
    }
    if (withKinds) {
        JsonArray k = d["kinds"].to<JsonArray>();
        for (int i = 0; i < (int)WidgetKind::Count; i++) {
            const WidgetInfo& in = widgetInfo((WidgetKind)i);
            JsonObject o = k.add<JsonObject>();
            o["id"] = in.id; o["label"] = in.label; o["app"] = in.app;
            o["minW"] = in.minW; o["minH"] = in.minH; o["w"] = in.defW; o["h"] = in.defH;
            o["update"] = in.update;
        }
        JsonArray st = d["styles"].to<JsonArray>();
        for (int i = 0; i < (int)WallStyle::Count; i++) {
            const WallStyleInfo& in = wallStyleInfo((WallStyle)i);
            JsonObject o = st.add<JsonObject>();
            o["id"] = in.id; o["label"] = in.label;
        }
        // What the picture widgets can show (a widget's opt = the index here + 1; 0 = automatic).
        JsonObject ch = d["choices"].to<JsonObject>();
        JsonArray ph = ch["photos"].to<JsonArray>();
        for (int i = 0; i < store().photoCount; i++) ph.add(store().photos[i].name);
        JsonArray gm = ch["games"].to<JsonArray>();
        for (int i = 0; i < appItemCount("Games"); i++) gm.add(appItemName("Games", i));
        JsonArray bk = ch["reader"].to<JsonArray>(), keys = ch["readerKeys"].to<JsonArray>();
        for (int i = 0; i < library().count() && i < 40; i++) { bk.add(library().title(i)); keys.add(library().key(i)); }
        JsonArray ck = ch["clock"].to<JsonArray>();
        for (const char* n : {"Analog", "In words", "Date first"}) ck.add(n);
        JsonArray wx = ch["weather"].to<JsonArray>();
        for (const char* n : {"Next hours", "Big icon", "In words"}) wx.add(n);
        JsonArray dr = ch["drift"].to<JsonArray>();
        static const char* scenes[] = {"Lake", "Rain", "Snow", "Night", "Falls"};
        for (const char* n : scenes) dr.add(n);
    }
    serializeJson(d, out);
}

bool setWalls(JsonObjectConst o) {
    JsonArrayConst a = o["walls"];
    if (a.isNull()) return false;
    Walls ws;
    for (JsonObjectConst wo : a) {
        if (ws.count >= kMaxWalls) break;
        WallRec& w = ws.walls[ws.count++];
        copyText(w.name, sizeof w.name, wo["name"] | "Wall");
        if (!wallStyle(wo["style"] | "boxes", w.style)) w.style = WallStyle::Boxes;
        w.full = wo["full"] | false;
        for (JsonObjectConst x : wo["widgets"].as<JsonArrayConst>()) {
            if (w.count >= kMaxWidgets) break;
            WidgetKind kind;
            if (!widgetKind(x["kind"] | "", kind)) continue;
            Widget& g = w.widgets[w.count];
            g.kind = kind;
            g.col = (uint8_t)(x["col"] | 0); g.row = (uint8_t)(x["row"] | 0);
            g.w = (uint8_t)(x["w"] | 1); g.h = (uint8_t)(x["h"] | 1); g.opt = (uint8_t)(x["opt"] | 0);
            copyText(g.pick, sizeof g.pick, x["pick"] | "");
            g.speed = (uint8_t)(x["speed"] | 0);
            if (g.speed > 2) g.speed = 0;
            if (g.kind == WidgetKind::Reader && g.opt > 0 && !g.pick[0] && g.opt - 1 < library().count())
                copyText(g.pick, sizeof g.pick, library().key(g.opt - 1));  // older walls: by position
            if (g.col >= kWallCols || g.row >= kWallRows) continue;
            fitWidget(g);
            w.count++;
        }
    }
    if (ws.count == 0) seedWalls(ws);
    ws.current = o["current"] | walls().current;
    if (ws.current < 0 || ws.current >= ws.count) ws.current = 0;
    walls() = ws;
    return true;
}

void saveWalls() {
    String s;
    wallsJson(s, false);
    File f = LittleFS.open("/walls.json", "w");
    if (f) { f.print(s); f.close(); }
    walls().dirty = false;
}

void contentJson(String& out) {
    JsonDocument d;
    notesTo(d["notes"].to<JsonArray>());
    listsTo(d["lists"].to<JsonArray>());
    photosTo(d["photos"].to<JsonArray>());
    serializeJson(d, out);
}

}  // namespace storage
}  // namespace relax
#endif
