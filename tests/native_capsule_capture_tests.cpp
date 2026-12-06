// The capsule's glyphs, before and after they became GUI.Forms native (owner ruling,
// 2026-12-04), drawn windowless through GUI.Forms' OffscreenRaster: Pocket Library's copy
// of PlaySuite's test (games tests/native_capsule_capture_tests.cpp), without the shelf's
// arrows, which the library does not have.
//
// Each pair stands side by side on one board: on the left SuiteButton's old paint_glyph
// (copied here, as it was), on the right the native glyph part. The board is captured at
// rest and with the native settings switch hovered (its twin's face hovered too), at
// scales 1 and 2. The test checks that every native glyph has ink at the middle of its
// face and prints, for every pair, the mean difference per channel and the share of
// pixels differing by more than 16 levels.
//
// Preview: `native_capsule_capture_tests <directory>` also writes each board as a PNG into
// an existing <directory>, with a difference image beside it (|before - after| times 4,
// the after column).
#include "suite.hpp"
#include "presentation.hpp"
#include "playsuite_theme.hpp"
#include "gui_forms/application.hpp"
#include "gui_forms/capture/offscreen_raster/offscreen_raster.hpp"
#include "gui_forms/window.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace gf = gui_forms;
using namespace games;

namespace {

void require(bool condition, const char* message) {
    if (condition)
        return;
    std::cerr << "native_capsule_capture_tests: " << message << '\n';
    std::exit(1);
}

constexpr gf::Color rgb(int r, int g, int b, int a = 255) {
    return gf::Color::rgba(static_cast<unsigned char>(r), static_cast<unsigned char>(g),
                           static_cast<unsigned char>(b), static_cast<unsigned char>(a));
}

// -- the hand painting, as the shell had it ----------------------------------------------

void legacy_disc(gf::Painter& p, double cx, double cy, double r, gf::Color c) {
    p.fill_rounded_rect({cx - r, cy - r, r * 2, r * 2}, r, c);
}

// SuiteButton's paint_glyph (src/suite.cpp before the native capsule).
void legacy_glyph(gf::Painter& p, gf::Rect r, Glyph glyph, gf::Color ink, bool crossed) {
    const double cx = r.x + r.width * .5, cy = r.y + r.height * .5, s = std::min(r.width, r.height);
    switch (glyph) {
    case Glyph::none:
        return;
    case Glyph::back:
        p.draw_line({cx + s * .12, cy - s * .28}, {cx - s * .16, cy}, ink, 2.4);
        p.draw_line({cx - s * .16, cy}, {cx + s * .12, cy + s * .28}, ink, 2.4);
        break;
    case Glyph::music:
        legacy_disc(p, cx - s * .14, cy + s * .2, s * .12, ink);
        legacy_disc(p, cx + s * .2, cy + s * .12, s * .12, ink);
        p.draw_line({cx - s * .03, cy + s * .2}, {cx - s * .03, cy - s * .3}, ink, 1.8);
        p.draw_line({cx + s * .31, cy + s * .12}, {cx + s * .31, cy - s * .36}, ink, 1.8);
        p.draw_line({cx - s * .03, cy - s * .3}, {cx + s * .31, cy - s * .36}, ink, 3);
        break;
    case Glyph::sound:
        p.fill_rect({cx - s * .32, cy - s * .1, s * .14, s * .2}, ink);
        paint_polygon(p,
                      {{cx - s * .2, cy - s * .1},
                       {cx + s * .02, cy - s * .3},
                       {cx + s * .02, cy + s * .3},
                       {cx - s * .2, cy + s * .1}},
                      ink);
        if (!crossed) {
            p.draw_line({cx + s * .14, cy - s * .12}, {cx + s * .2, cy}, ink, 1.6);
            p.draw_line({cx + s * .2, cy}, {cx + s * .14, cy + s * .12}, ink, 1.6);
            p.draw_line({cx + s * .24, cy - s * .24}, {cx + s * .34, cy}, ink, 1.6);
            p.draw_line({cx + s * .34, cy}, {cx + s * .24, cy + s * .24}, ink, 1.6);
        }
        break;
    case Glyph::motion:
        legacy_disc(p, cx + s * .18, cy, s * .17, ink);
        p.draw_line({cx - s * .36, cy - s * .16}, {cx - s * .04, cy - s * .16}, ink, 1.8);
        p.draw_line({cx - s * .26, cy}, {cx - s * .02, cy}, ink, 1.8);
        p.draw_line({cx - s * .36, cy + s * .16}, {cx - s * .04, cy + s * .16}, ink, 1.8);
        break;
    case Glyph::more:
        for (int i = -1; i <= 1; ++i)
            legacy_disc(p, cx + i * s * .22, cy, s * .07, ink);
        break;
    case Glyph::settings:
        for (int i = 0; i < 8; ++i) {
            const double a = i * 3.14159265358979 / 4;
            p.draw_line({cx + std::cos(a) * s * .2, cy + std::sin(a) * s * .2},
                        {cx + std::cos(a) * s * .36, cy + std::sin(a) * s * .36}, ink, s * .13);
        }
        p.stroke_rounded_rect({cx - s * .2, cy - s * .2, s * .4, s * .4}, s * .2, ink, s * .11);
        break;
    }
    if (crossed)
        p.draw_line({cx - s * .34, cy + s * .34}, {cx + s * .34, cy - s * .34}, rgb(200, 40, 50), 2.4);
}

// A round gloss button with no glyph of its own, which then paints the old glyph where
// SuiteButton::on_paint put it: the face and the ring are the same native parts on both
// sides, so the pair differs only by its glyph.
class LegacyGlyphButton final : public SuiteButton {
  public:
    LegacyGlyphButton(gf::StableId id, Glyph glyph, bool crossed, bool lit)
        : SuiteButton(std::move(id), "", GlossTone::smoke), legacy_glyph_(glyph), legacy_crossed_(crossed),
          legacy_lit_(lit) {
        set_radius(SuiteButton::round);
        set_checked(lit);
    }
    void on_paint(gf::Painter& p, gf::Rect damage) override {
        SuiteButton::on_paint(p, damage);
        const gf::Rect b = client_rectangle();
        gf::Rect r{3, 3, b.width - 6, b.height - 6};
        const double side = std::min(r.width, r.height);
        r = {(b.width - side) * .5, 3, side, side};
        const double s = std::min(20.0, r.height - 8);
        const double shift = pressed_visual() ? 1 : 0;
        const gf::Rect glyph_box{r.x + (r.width - s) * .5 + shift, r.y + (r.height - s) * .5 + shift, s, s};
        legacy_glyph(p, glyph_box, legacy_glyph_,
                     gloss_ink(legacy_lit_ ? GlossTone::gold : GlossTone::smoke, enabled.read()), legacy_crossed_);
    }

  private:
    Glyph legacy_glyph_;
    bool legacy_crossed_, legacy_lit_;
};

// -- the board ---------------------------------------------------------------------------

// One pair: the hand-painted control at `left`, the native one at the same place in the
// right column.
struct Pair {
    std::string name;
    gf::Control::Ptr before, after;
    gf::Rect left;
};

constexpr double column = 100;  // the right column's offset
constexpr gf::Color board_ground = rgb(0x1a, 0x20, 0x30);

// The board: the capsule's dark ground (its pill's colour) under every pair.
class Board final : public gf::Control {
  public:
    explicit Board(gf::StableId id) : Control(std::move(id)) {}
    std::vector<Pair> pairs;
    void add(Pair pair) {
        add_child(pair.before);
        add_child(pair.after);
        pairs.push_back(std::move(pair));
    }
    void arrange(gf::Rect bounds) override {
        Control::arrange(bounds);
        for (const Pair& pair : pairs) {
            set_child_layout(pair.before, pair.left);
            set_child_layout(pair.after, {pair.left.x + column, pair.left.y, pair.left.width, pair.left.height});
        }
    }
    void on_paint(gf::Painter& p, gf::Rect) override { p.fill_rect(client_rectangle(), board_ground); }
};

struct Pixel {
    int b, g, r, a;
};

Pixel pixel_at(const gf::WindowCapture& capture, double x, double y) {
    const std::uint32_t px = static_cast<std::uint32_t>(std::clamp(x * capture.scale, 0.0, capture.pixel_width - 1.0));
    const std::uint32_t py = static_cast<std::uint32_t>(std::clamp(y * capture.scale, 0.0, capture.pixel_height - 1.0));
    const std::size_t at = (static_cast<std::size_t>(py) * capture.pixel_width + px) * 4U;
    return {std::to_integer<int>(capture.bgra[at]), std::to_integer<int>(capture.bgra[at + 1]),
            std::to_integer<int>(capture.bgra[at + 2]), std::to_integer<int>(capture.bgra[at + 3])};
}

int distance(Pixel a, Pixel b) {
    return std::max({std::abs(a.b - b.b), std::abs(a.g - b.g), std::abs(a.r - b.r)});
}

// The pair's mean difference per channel and its share of pixels differing by more than 16.
struct Difference {
    double mean = 0, share = 0;
};

Difference compare(const gf::WindowCapture& capture, gf::Rect left) {
    Difference out;
    const double step = 1.0 / capture.scale;
    std::size_t count = 0, far = 0;
    double total = 0;
    for (double y = left.y + step * .5; y < left.y + left.height; y += step)
        for (double x = left.x + step * .5; x < left.x + left.width; x += step) {
            const Pixel a = pixel_at(capture, x, y), b = pixel_at(capture, x + column, y);
            total += (std::abs(a.b - b.b) + std::abs(a.g - b.g) + std::abs(a.r - b.r)) / 3.0;
            if (distance(a, b) > 16)
                ++far;
            ++count;
        }
    if (count > 0) {
        out.mean = total / static_cast<double>(count);
        out.share = static_cast<double>(far) / static_cast<double>(count);
    }
    return out;
}

struct Shot {
    const char* name;
    gf::WindowCapture capture;
};

// Captures the board at `scale` (the polygon scale set to match) into `shots`.
void take_shot(gf::OffscreenAttachment& attached, std::vector<Shot>& shots, const char* name, double scale) {
    set_polygon_scale(scale);
    gf::OffscreenCaptureOptions options{};
    options.scale = scale;
    std::optional<gf::WindowCapture> capture = attached.capture_window(options);
    require(capture.has_value() && !(*capture).bgra.empty(), "the board is captured");
    shots.push_back({name, std::move(*capture)});
}

// Sends one pointer event at `at` and lays the window out after it.
void send_pointer(gf::Window& window, gf::PointerAction action, gf::Point at) {
    gf::PointerEvent event{};
    event.action = action;
    event.button = action == gf::PointerAction::move ? gf::PointerButton::none : gf::PointerButton::primary;
    event.position = at;
    static_cast<void>(window.dispatch_pointer(event));
    window.perform_layout();
}

// The difference image: the capture with each right-column pixel replaced by four times
// its difference from its twin on the left.
gf::WindowCapture difference_image(const gf::WindowCapture& capture) {
    gf::WindowCapture out = capture;
    const std::uint32_t offset = static_cast<std::uint32_t>(std::lround(column * capture.scale));
    for (std::uint32_t y = 0; y < capture.pixel_height; ++y)
        for (std::uint32_t x = offset; x < capture.pixel_width; ++x) {
            const std::size_t at = (static_cast<std::size_t>(y) * capture.pixel_width + x) * 4U;
            const std::size_t twin = at - static_cast<std::size_t>(offset) * 4U;
            for (std::size_t c = 0; c < 3; ++c) {
                const int d = std::abs(std::to_integer<int>(capture.bgra[at + c]) -
                                       std::to_integer<int>(capture.bgra[twin + c]));
                out.bgra[at + c] = static_cast<std::byte>(std::min(255, d * 4));
            }
            out.bgra[at + 3] = std::byte{255};
        }
    return out;
}

void write_png(const gf::WindowCapture& capture, const std::filesystem::path& path) {
    std::vector<std::byte> png;
    require(gf::encode_window_capture_png(capture, png), "a capture encodes as a PNG");
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
    require(static_cast<bool>(file), "a preview PNG is written");
}

} // namespace

int main(int argc, char** argv) {
    const std::optional<std::filesystem::path> preview =
        argc > 1 ? std::optional<std::filesystem::path>(argv[1]) : std::nullopt;
    gf::ApplicationConfig config{};
    config.theme.base = gf::ThemeBase::windows_professional;
    config.theme.packages.push_back(games::playsuite_theme());
    gf::ApplicationCreateResult created = gf::Application::create(std::move(config));
    require(static_cast<bool>(created), "the PlaySuite theme compiles");
    gf::OffscreenRasterCreateResult made = gf::OffscreenRaster::create();
    require(made.succeeded(), "an offscreen raster is made");
    std::unique_ptr<gf::OffscreenRaster> raster = made.take_raster();

    std::shared_ptr<Board> board = gf::make_control<Board>(gf::StableId("capture.board"));
    // The capsule's glyphs, on its smoke-toned round buttons (34 by 34, as the capsule
    // lays them out).
    struct GlyphCase {
        const char* name;
        Glyph glyph;
        bool crossed, lit;
    };
    const GlyphCase glyphs[] = {
        {"back", Glyph::back, false, false},          {"more", Glyph::more, false, false},
        {"music", Glyph::music, false, false},        {"music-off", Glyph::music, true, false},
        {"sound", Glyph::sound, false, false},        {"sound-off", Glyph::sound, true, false},
        {"motion", Glyph::motion, false, false},      {"motion-off", Glyph::motion, true, false},
        {"settings", Glyph::settings, false, false},  {"settings-lit", Glyph::settings, false, true},
    };
    double y = 10;
    for (const GlyphCase& entry : glyphs) {
        std::shared_ptr<SuiteButton> native = gf::make_control<SuiteButton>(
            gf::StableId(std::string("capture.native.") + entry.name), "", GlossTone::smoke);
        (*native).set_radius(SuiteButton::round);
        (*native).set_glyph(entry.glyph, entry.crossed);
        (*native).set_checked(entry.lit);
        (*board).add({entry.name,
                    gf::make_control<LegacyGlyphButton>(gf::StableId(std::string("capture.legacy.") + entry.name),
                                                        entry.glyph, entry.crossed, entry.lit),
                    native, {20, y, 40, 40}});
        y += 44;
    }
    const gf::Size board_size{column * 2, y + 10};
    gf::Window window(board, board_size);
    window.perform_layout();
    gf::OffscreenAttachment attached(*raster, window);

    std::vector<Shot> shots;
    take_shot(attached, shots, "rest-1x", 1);
    take_shot(attached, shots, "rest-2x", 2);
    // Hover the native lit settings switch; its twin is hovered just after, so each board
    // shows one hovered face.
    const Pair& lit = (*board).pairs.back();
    const gf::Point lit_centre{lit.left.x + column + lit.left.width * .5, lit.left.y + lit.left.height * .5};
    send_pointer(window, gf::PointerAction::move, lit_centre);
    take_shot(attached, shots, "hover-native-1x", 1);
    take_shot(attached, shots, "hover-native-2x", 2);
    send_pointer(window, gf::PointerAction::move, {lit.left.x + lit.left.width * .5, lit.left.y + lit.left.height * .5});
    take_shot(attached, shots, "hover-legacy-1x", 1);
    take_shot(attached, shots, "hover-legacy-2x", 2);

    // Every native glyph draws ink where the old one did: somewhere in the middle of its
    // face, a pixel differs from the face's own colour at its edge.
    const gf::WindowCapture& rest = shots.front().capture;
    for (const Pair& pair : (*board).pairs) {
        const double cx = pair.left.x + column + pair.left.width * .5, cy = pair.left.y + pair.left.height * .5;
        const Pixel face = pixel_at(rest, cx - 13, cy);
        int strongest = 0;
        for (double dy = -7; dy <= 7; dy += 1)
            for (double dx = -7; dx <= 7; dx += 1)
                strongest = std::max(strongest, distance(pixel_at(rest, cx + dx, cy + dy), face));
        require(strongest > 40, "a native glyph is drawn");
    }
    for (const Shot& shot : shots) {
        std::cout << shot.name << ':';
        for (const Pair& pair : (*board).pairs) {
            const Difference d = compare(shot.capture, pair.left);
            std::cout << ' ' << pair.name << " mean " << d.mean << " far " << std::lround(d.share * 1000) / 10.0
                      << '%';
        }
        std::cout << '\n';
        if (preview) {
            write_png(shot.capture, *preview / (std::string("native-capsule-") + shot.name + ".png"));
            write_png(difference_image(shot.capture),
                      *preview / (std::string("native-capsule-") + shot.name + "-difference.png"));
        }
    }
    std::cout << "native capsule captures: " << shots.size() << " boards, " << (*board).pairs.size() << " pairs"
              << (preview ? ", PNGs written" : "") << '\n';
    return 0;
}
