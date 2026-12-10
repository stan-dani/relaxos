// The Reader's books on the Sticky: EPUB files in /books on flash (LittleFS), opened and laid out
// with atomic14's diy-esp32-epub-reader engine (atomic14/, MIT) and drawn with RelaxOS's fonts.
#pragma once
#include <Arduino.h>

namespace relax {
namespace reader {

// Scans /books and gives the Reader the books (the sample book while there are none).
void begin();
// After a book was added or deleted on the web page.
void refresh();
// For the web page: [{"name":"...","size":123}], plus free space.
void listJson(String& out);
// A safe file name for an uploaded book ("My Book.epub" -> "/books/My Book.epub"); "" if not an EPUB.
String bookPath(const String& uploadName);
bool remove(const String& name);

}  // namespace reader
}  // namespace relax
