// Stand-in for the apps whose designs are built in phase 3 (Photos, Notes, To-do, Calendar,
// Weather). They already have their real names, icons and design lists, so navigation, the dock
// and paging can be tried now; each design draws its name and a note instead of its content.
#pragma once
#include "../os/gallery.h"

namespace relax {

class PlannedApp : public GalleryApp {
public:
    struct Spec {
        const char* name;
        Icon icon;
        const char* subtitle;
        int count;
        const char* items[4];
        const char* metas[4];
    };
    explicit PlannedApp(const Spec& s) : spec_(s) {}

    const char* name() const override { return spec_.name; }
    Icon icon() const override { return spec_.icon; }

protected:
    const char* subtitle() const override { return spec_.subtitle; }
    int itemCount() const override { return spec_.count; }
    const char* itemName(int i) const override { return spec_.items[i]; }
    const char* itemMeta(int i) const override { return spec_.metas[i]; }
    void drawItem(Canvas& c, int i, const Time& t) const override;

private:
    Spec spec_;
};

}  // namespace relax
