// The RelaxOS apps, in dock order: Wall, Clock, Photos, Notes, To-do, Calendar, Weather, Reader, Games.
#pragma once
#include "../os/system.h"

namespace relax {

void registerApps(System& system);

// For the Wall's widgets: a picture from a gallery app ("Photos", "Games") drawn to fill `box`
// (cropped, black and white), and the status line of one of its items.
void drawAppPicture(const char* app, int item, Canvas& c, Context& ctx, const Rect& box);
const char* appItemMeta(const char* app, int item);
const char* appItemName(const char* app, int item);
int appItemCount(const char* app);

}  // namespace relax
