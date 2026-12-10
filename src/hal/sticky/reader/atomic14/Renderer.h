// RelaxOS changes (atomic14 diy-esp32-epub-reader, MIT): images and the image helpers removed;
// draw_text_box() has an empty default. The rest of the interface is as in the original.
#pragma once

#include <stdint.h>
#include <string>

#define MAX_WORD_LENGTH 100

class Renderer
{
protected:
  int margin_top = 0;
  int margin_bottom = 0;
  int margin_left = 0;
  int margin_right = 0;

public:
  virtual ~Renderer() {}
  virtual void draw_pixel(int x, int y, uint8_t color) = 0;
  virtual int get_text_width(const char *text, bool bold = false, bool italic = false) = 0;
  virtual void draw_text(int x, int y, const char *text, bool bold = false, bool italic = false) = 0;
  virtual void draw_text_box(const std::string &text, int x, int y, int width, int height, bool bold = false, bool italic = false) {}
  virtual void draw_rect(int x, int y, int width, int height, uint8_t color = 0) = 0;
  virtual void fill_rect(int x, int y, int width, int height, uint8_t color = 0) = 0;
  virtual bool has_gray() { return false; }
  virtual void show_busy() {}
  virtual void clear_screen() {}
  virtual void flush_display() {}
  virtual void flush_area(int x, int y, int width, int height) {}

  virtual int get_page_width() = 0;
  virtual int get_page_height() = 0;
  virtual int get_space_width() = 0;
  virtual int get_line_height() = 0;
  void set_margin_top(int margin_top) { this->margin_top = margin_top; }
  void set_margin_bottom(int margin_bottom) { this->margin_bottom = margin_bottom; }
  void set_margin_left(int margin_left) { this->margin_left = margin_left; }
  void set_margin_right(int margin_right) { this->margin_right = margin_right; }

  uint8_t temperature = 20;
};
