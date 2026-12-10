#include "epub_library.h"
#include <LittleFS.h>
#include <SD.h>
#include "../../../core/books.h"
#include "../../../gen/fonts.h"
#include "atomic14/Epub.h"
#include "atomic14/Renderer.h"
#include "atomic14/RubbishHtmlParser.h"

namespace relax {
namespace reader {
namespace {

constexpr const char* kDir = "/books";
// Books live on the microSD card when one is in, else on the internal flash. miniz opens files with
// fopen, so it needs the mount point too.
bool gOnCard = false;
fs::FS& store() { return gOnCard ? static_cast<fs::FS&>(SD) : static_cast<fs::FS&>(LittleFS); }
const char* vfs() { return gOnCard ? "/sd" : "/littlefs"; }
constexpr int kMaxBooks = 16;

// atomic14's renderer interface, drawing into the Reader's text area with the Literata fonts.
class CanvasRenderer : public Renderer {
public:
    Canvas* canvas = nullptr;
    static const Font& font(bool bold, bool italic) {
        return bold ? (italic ? B22_BI : B22_B) : (italic ? B22_I : B22_R);
    }
    void draw_pixel(int x, int y, uint8_t color) override {
        if (canvas) canvas->plot(kPageLeft + x, kPageTop + y, color < 128 ? kInk : kPaper);
    }
    int get_text_width(const char* text, bool bold, bool italic) override { return Canvas::measure(font(bold, italic), text); }
    void draw_text(int x, int y, const char* text, bool bold, bool italic) override {
        const Font& f = font(bold, italic);
        if (canvas) canvas->text(f, kPageLeft + x, kPageTop + y + f.ascent, text, kInk);
    }
    void draw_rect(int x, int y, int w, int h, uint8_t color) override {
        if (!canvas) return;
        uint8_t c = color < 128 ? kInk : kPaper;
        canvas->fillRect(Rect(kPageLeft + x, kPageTop + y, w, 2), c);
        canvas->fillRect(Rect(kPageLeft + x, kPageTop + y + h - 2, w, 2), c);
        canvas->fillRect(Rect(kPageLeft + x, kPageTop + y, 2, h), c);
        canvas->fillRect(Rect(kPageLeft + x + w - 2, kPageTop + y, 2, h), c);
    }
    void fill_rect(int x, int y, int w, int h, uint8_t color) override {
        if (canvas) canvas->fillRect(Rect(kPageLeft + x, kPageTop + y, w, h), color < 128 ? kInk : kPaper);
    }
    int get_page_width() override { return kPageW; }
    int get_page_height() override { return kPageH; }
    int get_space_width() override { return Canvas::measure(B22_R, " "); }
    int get_line_height() override { return B22_R.lineHeight + 4; }
};

class EpubLibrary : public Library {
public:
    void scan() {
        close();
        count_ = 0;
        store().mkdir(kDir);
        File dir = store().open(kDir);
        if (!dir) return;
        for (File f = dir.openNextFile(); f && count_ < kMaxBooks; f = dir.openNextFile()) {
            String n = f.name();
            int slash = n.lastIndexOf('/');
            if (slash >= 0) n = n.substring(slash + 1);
            if (!n.endsWith(".epub")) continue;
            names_[count_] = n;
            String t = n.substring(0, n.length() - 5);
            t.replace('_', ' ');
            titles_[count_] = t;
            count_++;
        }
        // Alphabetical, so the shelf keeps its order.
        for (int i = 1; i < count_; i++)
            for (int j = i; j > 0 && titles_[j] < titles_[j - 1]; j--) {
                String a = names_[j]; names_[j] = names_[j - 1]; names_[j - 1] = a;
                String b = titles_[j]; titles_[j] = titles_[j - 1]; titles_[j - 1] = b;
            }
    }
    int books() const { return count_; }
    const String& file(int i) const { return names_[i]; }

    int count() override { return count_; }
    const char* title(int book) override { return book >= 0 && book < count_ ? titles_[book].c_str() : ""; }
    int sections(int book) override { return open(book) ? epub_->get_spine_items_count() : 0; }
    int pages(int book, int section) override { return layout(book, section) ? parser_->get_page_count() : 0; }
    void drawPage(Canvas& c, int book, int section, int page) override {
        if (!layout(book, section)) return;
        renderer_.canvas = &c;
        parser_->render_page(page, &renderer_, epub_);
        renderer_.canvas = nullptr;
    }
    const char* error() override { return error_; }
    bool position(int book, int& section, int& page) override {
        File f = store().open(posPath(book), "r");
        if (!f) return false;
        String s = f.readString();
        f.close();
        return sscanf(s.c_str(), "%d %d", &section, &page) == 2;
    }
    void setPosition(int book, int section, int page) override {
        File f = store().open(posPath(book), "w");
        if (!f) return;
        f.printf("%d %d", section, page);
        f.close();
    }
    void forget(const String& name) {  // a deleted book's reading position
        store().remove(String(kDir) + "/" + name.substring(0, name.length() - 5) + ".pos");
    }

private:
    String posPath(int book) const {
        const String& n = names_[book];
        return String(kDir) + "/" + n.substring(0, n.length() - 5) + ".pos";
    }
    void close() {
        delete parser_; parser_ = nullptr;
        delete epub_; epub_ = nullptr;
        openBook_ = openSection_ = -1;
    }
    bool open(int book) {
        if (book < 0 || book >= count_) return false;
        if (book == openBook_ && epub_) return true;
        close();
        error_ = nullptr;
        epub_ = new Epub(std::string(vfs()) + kDir + "/" + names_[book].c_str());
        uint32_t t0 = millis();
        if (!epub_->load()) {
            error_ = "Could not open this book. It may be damaged or copy-protected.";
            delete epub_; epub_ = nullptr;
            return false;
        }
        openBook_ = book;
        Serial.printf("[reader] opened %s: %d chapters, %lu ms\n", names_[book].c_str(),
                      epub_->get_spine_items_count(), (unsigned long)(millis() - t0));
        return true;
    }
    bool layout(int book, int section) {
        if (!open(book)) return false;
        if (section < 0 || section >= epub_->get_spine_items_count()) return false;
        if (parser_ && section == openSection_) return true;
        delete parser_; parser_ = nullptr;
        uint32_t t0 = millis();
        std::string item = epub_->get_spine_item(section);
        std::string base = item.substr(0, item.find_last_of('/') + 1);
        char* html = reinterpret_cast<char*>(epub_->get_item_contents(item));
        if (!html) { error_ = "Could not read this chapter."; return false; }
        parser_ = new RubbishHtmlParser(html, strlen(html), base);
        free(html);
        parser_->layout(&renderer_, epub_);
        openSection_ = section;
        Serial.printf("[reader] chapter %d: %d pages, %lu ms\n", section + 1, parser_->get_page_count(),
                      (unsigned long)(millis() - t0));
        return true;
    }

    String names_[kMaxBooks], titles_[kMaxBooks];
    int count_ = 0;
    Epub* epub_ = nullptr;
    RubbishHtmlParser* parser_ = nullptr;
    int openBook_ = -1, openSection_ = -1;
    const char* error_ = nullptr;
    CanvasRenderer renderer_;
};

EpubLibrary gBooks;

void choose() { setLibrary(gBooks.books() > 0 ? static_cast<Library&>(gBooks) : sampleLibrary()); }

}  // namespace

void begin(bool card) {
    gOnCard = card;
    gBooks.scan();
    choose();
    Serial.printf("[reader] %d books on the %s\n", gBooks.books(), card ? "memory card" : "internal flash");
}
fs::FS& files() { return store(); }
void refresh() { gBooks.scan(); choose(); }

void listJson(String& out) {
    out = "{\"books\":[";
    for (int i = 0; i < gBooks.books(); i++) {
        File f = store().open(String(kDir) + "/" + gBooks.file(i), "r");
        if (i) out += ",";
        String n = gBooks.file(i);
        n.replace("\\", "\\\\");
        n.replace("\"", "\\\"");
        out += "{\"name\":\"" + n + "\",\"size\":" + String(f ? (unsigned long)f.size() : 0UL) + "}";
        if (f) f.close();
    }
    uint64_t total = gOnCard ? SD.totalBytes() : LittleFS.totalBytes(), used = gOnCard ? SD.usedBytes() : LittleFS.usedBytes();
    out += "],\"free\":" + String((double)(total - used), 0) + ",\"card\":" + (gOnCard ? "true" : "false") + "}";
}

String bookPath(const String& uploadName) {
    String n = uploadName;
    int slash = n.lastIndexOf('/');
    if (slash >= 0) n = n.substring(slash + 1);
    if (!n.endsWith(".epub") && !n.endsWith(".EPUB")) return "";
    n = n.substring(0, n.length() - 5);
    String safe;
    for (unsigned i = 0; i < n.length() && safe.length() < 40; i++) {
        char ch = n[i];
        bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '.';
        safe += ok ? ch : (ch == ' ' || ch == '_') ? '_' : '_';
    }
    while (safe.indexOf("__") >= 0) safe.replace("__", "_");
    if (!safe.length()) safe = "Book";
    return String(kDir) + "/" + safe + ".epub";
}

bool remove(const String& name) {
    if (name.indexOf('/') >= 0 || !name.endsWith(".epub")) return false;
    bool ok = store().remove(String(kDir) + "/" + name);
    if (ok) gBooks.forget(name);
    refresh();
    return ok;
}

}  // namespace reader
}  // namespace relax
