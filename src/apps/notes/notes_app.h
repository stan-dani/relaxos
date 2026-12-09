// Notes: short messages from the family, one per design. Sample notes for now; new notes come
// from the Sticky's web page in phase 4.
#pragma once
#include "../../os/gallery.h"

namespace relax {

struct Note {
    const char* from;     // "Mum"
    const char* when;     // "today 10:12"
    const char* meta;     // card meta, "Mum · 10:12"
    const char* title;    // card name
    const char* body;
    int voiceSeconds;     // 0 = no voice note
};

class NotesApp : public GalleryApp {
public:
    const char* name() const override { return "Notes"; }
    Icon icon() const override { return Icon::Notes; }

protected:
    const char* subtitle() const override { return "3 notes · 2 new from family"; }
    int itemCount() const override;
    const char* itemName(int i) const override;
    const char* itemMeta(int i) const override;
    void drawItem(Canvas& c, int i, const Time& t) const override;
};

}  // namespace relax
