#pragma once
// The library's type: its four faces read from the game's assets, the typesetter that
// lays them out and the rasterizer that prints them. One per view, on the view's
// thread. Without its faces (a test run with no prepared assets) it is not ready, and
// the scenes print plain pages.
#include "page/font_set.hpp"
#include "page/page_raster.hpp"
#include "page/text_layout.hpp"

#include <cstdint>
#include <memory>
#include <vector>

namespace pl {

class Printer {
  public:
    Printer();
    ~Printer();
    // Reads the faces once. True when all four loaded.
    bool load();
    [[nodiscard]] bool ready() const {
        return ready_;
    }
    [[nodiscard]] page::FontSet& fonts() {
        return *fonts_;
    }
    // The book's typesetter: its sizes are layout units, the same at every window size.
    [[nodiscard]] page::Typesetter& typesetter() {
        return *typesetter_;
    }
    // The shelf's lettering (spines, labels, notes, the help card), sized from device pixels:
    // its cache, like the rasterizer's glyphs, holds one device size.
    [[nodiscard]] page::Typesetter& shelf_typesetter() {
        return *shelf_typesetter_;
    }
    // The view's device size. Another size ends the life of every glyph and shelf run cached
    // for the last one: the caches hold the sizes now shown, not every size ever asked for.
    void set_device_size(int width, int height);
    [[nodiscard]] page::PageRasterizer& rasterizer() {
        return *rasterizer_;
    }

  private:
    // The fonts borrow these bytes: they live as long as the printer.
    std::vector<std::vector<std::uint8_t>> bytes_;
    std::unique_ptr<page::FontSet> fonts_;
    std::unique_ptr<page::Typesetter> typesetter_;
    std::unique_ptr<page::Typesetter> shelf_typesetter_;
    std::unique_ptr<page::PageRasterizer> rasterizer_;
    int device_width_ = 0;
    int device_height_ = 0;
    bool tried_ = false;
    bool ready_ = false;
};

}  // namespace pl
