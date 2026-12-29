#include "printer.hpp"

#include "game_data.hpp"

#include <optional>
#include <string>

namespace pl {

Printer::Printer()
    : fonts_(std::make_unique<page::FontSet>()), typesetter_(std::make_unique<page::Typesetter>(*fonts_)),
      shelf_typesetter_(std::make_unique<page::Typesetter>(*fonts_)),
      rasterizer_(std::make_unique<page::PageRasterizer>(*fonts_)) {}

Printer::~Printer() = default;

void Printer::set_device_size(int width, int height) {
    if (width == device_width_ && height == device_height_)
        return;
    device_width_ = width;
    device_height_ = height;
    (*rasterizer_).clear_cache();
    (*shelf_typesetter_).clear_cache();
}

bool Printer::load() {
    if (tried_)
        return ready_;
    tried_ = true;
    struct Face {
        page::FaceId id;
        const char* file;
    };
    const Face faces[] = {
        {page::FaceId::literata_regular, "pocketlibrary/fonts/literata.ttf"},
        {page::FaceId::literata_italic, "pocketlibrary/fonts/literata-italic.ttf"},
        {page::FaceId::eb_garamond_regular, "pocketlibrary/fonts/eb-garamond.ttf"},
        {page::FaceId::eb_garamond_italic, "pocketlibrary/fonts/eb-garamond-italic.ttf"},
    };
    bytes_.reserve(4);
    for (const Face& face : faces) {
        const std::optional<std::string> loaded = games::load_game_asset(face.file);
        if (!loaded || !(*fonts_).ready())
            return false;
        bytes_.emplace_back((*loaded).begin(), (*loaded).end());
        if (!(*fonts_).load(face.id, bytes_.back()))
            return false;
    }
    ready_ = true;
    return true;
}

}  // namespace pl
