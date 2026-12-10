// Notes, to-do lists and photos: the user's own content. The platform loads it from flash and
// saves it (phase 4); the web page edits it; the apps read it. Starts with the sample content.
#pragma once
#include "types.h"

namespace relax {

constexpr int kMaxNotes = 12, kMaxLists = 8, kMaxListItems = 10, kMaxPhotos = 12;

struct NoteRec {
    char from[24];
    char when[24];     // as written when the note was added, "10 Dec 10:12"
    char title[40];
    char body[320];
    int voiceSeconds;  // 0 = no voice note
};

struct ListRec {
    char name[32];
    int count;
    char items[kMaxListItems][48];
    bool done[kMaxListItems];
};

struct PhotoRec {
    char name[32];
    int scene;   // 0..3: a built-in drawing; -1: an uploaded picture
    int fileId;  // uploaded picture number (photo_<id>.bin on flash)
};

struct Store {
    int noteCount = 0;
    NoteRec notes[kMaxNotes];
    int listCount = 0;
    ListRec lists[kMaxLists];
    int photoCount = 0;
    PhotoRec photos[kMaxPhotos];
    bool listsDirty = false;  // a tick on the device: the platform saves the lists
    bool notesDirty = false;  // a note added on the device (voice): the platform saves the notes
};

Store& store();
void seedStore(Store& s);  // the sample notes, lists and pictures
void copyText(char* dst, int cap, const char* src);
// Adds a note at the top (newest first); the oldest goes when the store is full.
void addNoteFirst(const char* from, const char* when, const char* title, const char* body, int voiceSeconds);

// An uploaded picture is 480 x 800 at 1 bit per pixel: 60 bytes a row, top bit = left, 1 = black.
constexpr int kPhotoBytes = kScreenW / 8 * kScreenH;
using PhotoLoader = bool (*)(int fileId, uint8_t* bits);
PhotoLoader& photoLoader();  // set by the platform; null in the simulator

}  // namespace relax
