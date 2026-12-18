// The Reader's books on the Sticky: EPUB files in /books on the microSD card, or on flash (LittleFS), opened and laid out
// with atomic14's diy-esp32-epub-reader engine (atomic14/, MIT) and drawn with RelaxOS's fonts.
#pragma once
#include <Arduino.h>
#include <FS.h>

namespace relax {
namespace reader {

// Scans /books and gives the Reader the books (the sample book while there are none). With
// card = true the books are on the microSD card (mounted at /sd), else on the internal flash.
void begin(bool card);
// Where books are kept (the card or the flash), for the upload in net.cpp.
fs::FS& files();
// After a book was added or deleted on the web page.
void refresh();
// For the web page: [{"name":"...","size":123}], plus free space.
void listJson(String& out);
// A safe file name for an uploaded book ("My Book.epub" -> "/books/My Book.epub"); "" if not an EPUB.
String bookPath(const String& uploadName);
bool remove(const String& name);
// The black-and-white cover of the book with this file name ("" if it has none):
// "RCV1", width and height (2 bytes each, little-endian), then 1 bit a pixel, 1 = black.
String coverFile(const String& name);

}  // namespace reader
}  // namespace relax
