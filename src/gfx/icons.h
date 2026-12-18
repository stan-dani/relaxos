// Line icons drawn from stroke primitives on the designs' 24-unit grid, at any size.
#pragma once
#include "canvas.h"

namespace relax {

enum class Icon : uint8_t { Bell, Wifi, Clock, Photos, Notes, Todo, Calendar, Weather, Book, Games, Wall, Drift };

// Draws `icon` with its 24-unit box placed at (x, y) and `size` pixels wide.
// `stroke` is in grid units (the designs use 2).
void drawIcon(Canvas& c, Icon icon, float x, float y, float size, float stroke, uint8_t color);

}  // namespace relax
