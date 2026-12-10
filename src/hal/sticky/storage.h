// Saves and loads the user's content (core/store.h) on the Sticky's flash (LittleFS), and serves it
// to the web page as JSON. Files: /notes.json, /lists.json, /photos.json, /photo_<id>.bin.
#pragma once
#if defined(ARDUINO)
#include <Arduino.h>
#include <ArduinoJson.h>

namespace relax {
namespace storage {

void load();       // at start, after LittleFS is mounted; writes the samples on first run
void saveNotes();
void saveLists();
void savePhotos();
void contentJson(String& out);  // {"notes":[...],"lists":[...],"photos":[...]}
bool setNotes(JsonArrayConst a);
bool setLists(JsonArrayConst a);
bool setPhotos(JsonArrayConst a);  // order, names, deletions
int newPhotoId();
bool addPhoto(int fileId, const char* name);
String photoPath(int fileId);

}  // namespace storage
}  // namespace relax
#endif
