#include "epub_library.h"
#include <LittleFS.h>
#include <SD.h>
#include "../../../core/books.h"
#include "../../../core/date.h"
#include <time.h>
#include "../../../gen/fonts.h"
#include "atomic14/Epub.h"
#include "atomic14/Renderer.h"
#include "atomic14/RubbishHtmlParser.h"
#include <esp32s3/rom/tjpgd.h>  // the JPEG decoder in the chip's ROM, for covers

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

// Covers: the EPUB's JPEG cover, made black and white once (shrunk, dithered) and kept next to
// the book as <book>.cov: "RCV1", width and height (2 bytes each), then 1 bit a pixel, 1 = black.
constexpr int kCovW = 274, kCovH = 414;  // the Reader's large cover, inside its border
struct JpegJob {
    const uint8_t* data;
    size_t size, pos;
    uint8_t* gray;  // the decoded picture, grey, at the decoder's scale
    int gw, gh;
};
UINT jpegIn(JDEC* jd, BYTE* buf, UINT n) {
    JpegJob* j = (JpegJob*)jd->device;
    UINT k = n < j->size - j->pos ? n : (UINT)(j->size - j->pos);
    if (buf) memcpy(buf, j->data + j->pos, k);
    j->pos += k;
    return k;
}
UINT jpegOut(JDEC* jd, void* bitmap, JRECT* r) {
    JpegJob* j = (JpegJob*)jd->device;
    const uint8_t* p = (const uint8_t*)bitmap;  // RGB888
    for (int y = r->top; y <= r->bottom; y++)
        for (int x = r->left; x <= r->right; x++, p += 3)
            if (x < j->gw && y < j->gh) j->gray[y * j->gw + x] = (uint8_t)((p[0] * 77 + p[1] * 150 + p[2] * 29) >> 8);
    return 1;
}
// Decodes `jpg` and writes the black-and-white cover to `path`. False if it is not a JPEG the ROM
// decoder can read (progressive JPEGs are not).
bool makeCover(const uint8_t* jpg, size_t size, const String& path) {
    JpegJob job = {jpg, size, 0, nullptr, 0, 0};
    JDEC jd;
    void* pool = malloc(4096);
    if (!pool) return false;
    bool ok = false;
    if (jd_prepare(&jd, jpegIn, pool, 4096, &job) == JDR_OK) {
        int scale = 0;  // 1/1, 1/2, 1/4, 1/8: the smallest that still covers the target
        while (scale < 3 && (int)(jd.width >> (scale + 1)) >= kCovW && (int)(jd.height >> (scale + 1)) >= kCovH) scale++;
        job.gw = (jd.width + (1 << scale) - 1) >> scale;
        job.gh = (jd.height + (1 << scale) - 1) >> scale;
        job.gray = (uint8_t*)malloc((size_t)job.gw * job.gh);
        if (job.gray && jd_decomp(&jd, jpegOut, (BYTE)scale) == JDR_OK) {
            // Fill the cover box (crop the longer side), then Floyd-Steinberg to black and white.
            float sx = (float)job.gw / kCovW, sy = (float)job.gh / kCovH, s = sx < sy ? sx : sy;
            float ox = (job.gw - kCovW * s) / 2, oy = (job.gh - kCovH * s) / 2;
            int16_t* e = (int16_t*)malloc(sizeof(int16_t) * kCovW * kCovH);
            uint8_t* bits = (uint8_t*)calloc((kCovW + 7) / 8 * kCovH, 1);
            if (e && bits) {
                for (int y = 0; y < kCovH; y++)
                    for (int x = 0; x < kCovW; x++) {
                        int v = job.gray[(int)(oy + y * s) * job.gw + (int)(ox + x * s)];
                        v = (v - 128) * 5 / 4 + 140;  // a little more contrast and light for e-paper
                        e[y * kCovW + x] = (int16_t)v;
                    }
                for (int y = 0; y < kCovH; y++)
                    for (int x = 0; x < kCovW; x++) {
                        int v = e[y * kCovW + x], o = v < 128 ? 0 : 255, err = v - o;
                        if (!o) bits[y * ((kCovW + 7) / 8) + x / 8] |= 0x80 >> (x % 8);
                        if (x + 1 < kCovW) e[y * kCovW + x + 1] += err * 7 / 16;
                        if (y + 1 < kCovH) {
                            if (x > 0) e[(y + 1) * kCovW + x - 1] += err * 3 / 16;
                            e[(y + 1) * kCovW + x] += err * 5 / 16;
                            if (x + 1 < kCovW) e[(y + 1) * kCovW + x + 1] += err / 16;
                        }
                    }
                File f = store().open(path, "w");
                if (f) {
                    uint8_t head[8] = {'R', 'C', 'V', '1', kCovW & 255, kCovW >> 8, kCovH & 255, kCovH >> 8};
                    ok = f.write(head, 8) == 8 && f.write(bits, (kCovW + 7) / 8 * kCovH) == (size_t)((kCovW + 7) / 8 * kCovH);
                    f.close();
                }
            }
            free(e);
            free(bits);
        }
        free(job.gray);
    }
    free(pool);
    return ok;
}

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
            authors_[count_] = "";
            added_[count_] = dayOf(f.getLastWrite());
            readMeta(count_);  // the real title and author, once the book has been opened
            count_++;
        }
        // Alphabetical, so the shelf keeps its order.
        for (int i = 1; i < count_; i++)
            for (int j = i; j > 0 && titles_[j] < titles_[j - 1]; j--) {
                String a = names_[j]; names_[j] = names_[j - 1]; names_[j - 1] = a;
                String b = titles_[j]; titles_[j] = titles_[j - 1]; titles_[j - 1] = b;
                String c = authors_[j]; authors_[j] = authors_[j - 1]; authors_[j - 1] = c;
                long d = added_[j]; added_[j] = added_[j - 1]; added_[j - 1] = d;
                int e = chapters_[j]; chapters_[j] = chapters_[j - 1]; chapters_[j - 1] = e;
                bool m = metaRead_[j]; metaRead_[j] = metaRead_[j - 1]; metaRead_[j - 1] = m;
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
    // The .pos file: "section page permille day" (older files have only the first two).
    void setPosition(int book, int section, int page, int permille) override {
        File f = store().open(posPath(book), "w");
        if (!f) return;
        f.printf("%d %d %d %ld", section, page, permille, dayOf(time(nullptr)));
        f.close();
    }
    bool drawCover(int book, Canvas& c, int x, int y, int w, int h) override {
        if (book < 0 || book >= count_) return false;
        if (!metaRead_[book]) open(book);  // makes the cover the first time
        File f = store().open(coverPath(book), "r");
        if (!f) return false;
        uint8_t head[8];
        if (f.read(head, 8) != 8 || memcmp(head, "RCV1", 4) != 0) { f.close(); return false; }
        int cw = head[4] | head[5] << 8, ch = head[6] | head[7] << 8, stride = (cw + 7) / 8;
        uint8_t* bits = (uint8_t*)malloc((size_t)stride * ch);
        bool ok = bits && f.read(bits, (size_t)stride * ch) == (size_t)stride * ch;
        f.close();
        if (ok)
            for (int yy = 0; yy < h; yy++) {
                const uint8_t* row = bits + (yy * ch / h) * stride;
                for (int xx = 0; xx < w; xx++) {
                    int sx = xx * cw / w;
                    c.plot(x + xx, y + yy, (row[sx / 8] & (0x80 >> (sx % 8))) ? kInk : kPaper);
                }
            }
        free(bits);
        return ok;
    }
    void info(int book, BookInfo& out) override {
        out = BookInfo();
        if (book < 0 || book >= count_) return;
        if (!metaRead_[book]) open(book);  // first look at this book: open it once (writes its .meta)
        out.author = authors_[book].c_str();
        out.chapters = chapters_[book];
        out.added = added_[book];
        File f = store().open(posPath(book), "r");
        if (f) {
            String s = f.readString();
            f.close();
            int section = 0, page = 0, permille = -1;
            long day = 0;
            int n = sscanf(s.c_str(), "%d %d %d %ld", &section, &page, &permille, &day);
            if (n >= 3) out.permille = permille;
            else if (n == 2 && out.chapters > 0) out.permille = section * 1000 / out.chapters;
            if (n >= 4) out.lastRead = day;
        }
    }
    void forget(const String& name) {  // a deleted book's reading position and details
        store().remove(String(kDir) + "/" + name.substring(0, name.length() - 5) + ".pos");
        store().remove(String(kDir) + "/" + name.substring(0, name.length() - 5) + ".meta");
        store().remove(String(kDir) + "/" + name.substring(0, name.length() - 5) + ".cov");
    }

private:
    static long dayOf(time_t t) {
        if (t < 1700000000) return 0;  // no clock yet, or a file without a date
        struct tm tm;
        localtime_r(&t, &tm);
        return dayNumber(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    }
    // <book>.meta: the title, author and chapter count, written the first time the book is opened.
    String metaPath(int book) const {
        const String& n = names_[book];
        return String(kDir) + "/" + n.substring(0, n.length() - 5) + ".meta";
    }
    void readMeta(int book) {
        metaRead_[book] = false;
        chapters_[book] = 0;
        File f = store().open(metaPath(book), "r");
        if (!f) return;
        String title = f.readStringUntil('\n'), author = f.readStringUntil('\n'), chapters = f.readStringUntil('\n');
        f.close();
        if (title.length()) titles_[book] = title;
        authors_[book] = author;
        chapters_[book] = chapters.toInt();
        metaRead_[book] = true;
    }
    void writeMeta(int book) {
        metaRead_[book] = true;
        if (!epub_) return;
        std::string t = epub_->get_title(), a = epub_->get_author();
        for (char& ch : t) if (ch == '\n' || ch == '\r') ch = ' ';
        for (char& ch : a) if (ch == '\n' || ch == '\r') ch = ' ';
        if (t.size()) titles_[book] = t.c_str();
        authors_[book] = a.c_str();
        chapters_[book] = epub_->get_spine_items_count();
        // The cover, if the book has a JPEG one.
        const std::string& cov = epub_->get_cover_image_item();
        if (cov.size() > 4 && (cov.compare(cov.size() - 4, 4, ".jpg") == 0 || cov.compare(cov.size() - 5, 5, ".jpeg") == 0)) {
            size_t size = 0;
            uint8_t* jpg = epub_->get_item_contents(cov, &size);
            if (jpg) {
                uint32_t t0 = millis();
                bool ok = makeCover(jpg, size, coverPath(book));
                Serial.printf("[reader] cover %s: %s, %lu ms\n", cov.c_str(), ok ? "ok" : "could not read it",
                              (unsigned long)(millis() - t0));
                free(jpg);
            }
        }
        File f = store().open(metaPath(book), "w");
        if (!f) return;
        f.printf("%s\n%s\n%d\n", titles_[book].c_str(), authors_[book].c_str(), chapters_[book]);
        f.close();
    }
    String coverPath(int book) const {
        const String& n = names_[book];
        return String(kDir) + "/" + n.substring(0, n.length() - 5) + ".cov";
    }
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
        if (!metaRead_[book]) writeMeta(book);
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

    String names_[kMaxBooks], titles_[kMaxBooks], authors_[kMaxBooks];
    long added_[kMaxBooks] = {};
    int chapters_[kMaxBooks] = {};
    bool metaRead_[kMaxBooks] = {};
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
