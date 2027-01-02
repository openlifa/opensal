// opensal: a program's surfaces upon a screen it shares (SPEC.md) -- what a program and whoever shows its surfaces agree upon,
// before and besides what they say to each other (`opensal.surface`).
//
// Values, and nothing of any system: a picture, a memory and the place of a key are openhal's.
export module opensal;

import std;
export import openhal.provider;

export namespace opensal {

inline constexpr std::string_view kInterface = "opensal.surface@0.8";
// The path of a provider, or `local:` and the name at which one listens (§2.1).
inline constexpr std::string_view kVariable = "OPENSAL";

// What a provider has, whole or not at all (§2.3).
namespace part {
inline constexpr std::string_view surface = "surface", popup = "popup", border = "border", picture = "cursor-picture", lock = "lock", grab = "grab", touch = "touch",
                                  pen = "pen", gamepad = "gamepad", text = "text", clipboard = "clipboard", drop = "drop", drag = "drag", pick = "pick", save = "save", subject = "subject",
                                  ahead = "ahead", returns = "returns", far = "far";
inline constexpr std::array all{surface, popup, border, picture, lock, grab, touch, pen, gamepad, text, clipboard, drop, drag, pick, save, subject, ahead, returns, far};
}

inline constexpr std::size_t   kMostSurfaces = 64;                            // of one program (§3.1)
inline constexpr std::uint32_t kMostNumber = 0x3fff'ffff;                     // of a surface
inline constexpr auto          kActLasts = std::chrono::seconds{5};             // how long a person's act counts (§5.2)
inline constexpr std::uint32_t kShakesMost = 5000;                            // milliseconds a gamepad shakes (§6.9)
inline constexpr auto          kAnswerWithin = std::chrono::seconds{5};         // to a person who closes a window (§3.7)

// How a surface is (§3.4). The first five are openhal's of a display.
namespace is {
inline constexpr std::uint32_t typed_to = 1, seen = 2, maximised = 4, whole_screen = 8, put_away = 16, pointer_held = 32, keys_held = 64, bordered = 128;
}
// The modifiers in effect (§6.2).
namespace mod {
inline constexpr std::uint32_t shift = 1, ctrl = 2, alt = 4, super = 8, altgr = 16, caps = 32, num = 64;
}
// A press of a pointer: openhal's codes of the buttons.
namespace button {
inline constexpr std::uint32_t left = 0x110, right = 0x111, middle = 0x112, back = 0x113, forward = 0x114;
}

// ── measures ────────────────────────────────────────────────────────

// Places are in 256ths of a logical pixel, two's complement (§6.3).
constexpr std::uint32_t fine(double logical) { return static_cast<std::uint32_t>(static_cast<std::int32_t>(logical * 256 + (logical < 0 ? -0.5 : 0.5))); }
constexpr double logical(std::uint32_t fine) { return static_cast<std::int32_t>(fine) / 256.0; }

inline constexpr std::uint32_t kDensity = 120;    // one device pixel a logical one
// Device pixels of so many logical ones, and the other way: the nearest, and never none.
constexpr std::uint32_t device(std::uint32_t logical, std::uint32_t density) {
    return std::max<std::uint32_t>(1, static_cast<std::uint32_t>((std::uint64_t{logical} * density + kDensity / 2) / kDensity));
}
constexpr std::uint32_t logical_of(std::uint32_t device, std::uint32_t density) {
    return std::max<std::uint32_t>(1, static_cast<std::uint32_t>((std::uint64_t{device} * kDensity + density / 2) / density));
}

struct Rect {    // logical pixels
    std::int32_t x { 0 }, y { 0 }, width { 0 }, height { 0 };
    bool operator==(const Rect&) const = default;
};

// Where a popup of so much room goes beside what it belongs to (§3.6): at the side that was asked for, at the other where there
// is no room, and then moved along until it is all within `room`; everything from the same corner.
enum class Side : std::uint8_t { below, above, right, left };
Rect placed(const Rect& anchor, Side side, std::int32_t width, std::int32_t height, const Rect& room);

// ── the pointer's pictures by name (§6.5) ───────────────────────────

// CSS's names, which every toolkit has.
inline constexpr std::array<std::string_view, 16> kCursors{"default", "text", "pointer", "grab", "grabbing", "move", "ew-resize", "ns-resize", "nwse-resize",
                                                           "nesw-resize", "crosshair", "wait", "progress", "not-allowed", "help", "none"};
// The one of them that stands for a name of CSS's or of X's: itself, its nearest ("col-resize" is "ew-resize"), else "default".
std::string_view cursor_named(std::string_view name);
inline constexpr std::uint32_t kMostCursor = 256;    // the side of a picture of one's own

}  // namespace opensal

module :private;

namespace opensal {

Rect placed(const Rect& a, Side side, std::int32_t width, std::int32_t height, const Rect& room) {
    const bool beneath = side == Side::below || side == Side::above;
    // Along the axis it stands off on: after what it belongs to, or before it.
    const auto off = [](std::int32_t at, std::int32_t size, std::int32_t length, std::int32_t from, std::int32_t to, bool after) {
        const auto behind = at + size, before = at - length;
        const bool fits_behind = behind + length <= to, fits_before = before >= from;
        if (after ? fits_behind || !fits_before : !fits_before && fits_behind) return behind;
        return before;
    };
    const auto within = [](std::int32_t at, std::int32_t length, std::int32_t from, std::int32_t to) { return std::max(from, std::min(at, to - length)); };
    const auto right = room.x + room.width, bottom = room.y + room.height;
    Rect r{a.x, a.y, width, height};
    if (beneath) r.y = off(a.y, a.height, height, room.y, bottom, side == Side::below);
    else r.x = off(a.x, a.width, width, room.x, right, side == Side::right);
    r.x = within(r.x, width, room.x, right);
    r.y = within(r.y, height, room.y, bottom);
    return r;
}

std::string_view cursor_named(std::string_view name) {
    if (const auto own = std::ranges::find(kCursors, name); own != kCursors.end()) return *own;
    using Alias = std::pair<std::string_view, std::string_view>;
    static constexpr std::array<Alias, 27> kAliases{{
        {"e-resize", "ew-resize"}, {"w-resize", "ew-resize"}, {"col-resize", "ew-resize"}, {"sb_h_double_arrow", "ew-resize"},
        {"n-resize", "ns-resize"}, {"s-resize", "ns-resize"}, {"row-resize", "ns-resize"}, {"sb_v_double_arrow", "ns-resize"},
        {"ne-resize", "nesw-resize"}, {"sw-resize", "nesw-resize"}, {"nw-resize", "nwse-resize"}, {"se-resize", "nwse-resize"},
        {"all-scroll", "move"}, {"all-resize", "move"}, {"fleur", "move"}, {"no-drop", "not-allowed"},
        {"crossed_circle", "not-allowed"}, {"vertical-text", "text"}, {"xterm", "text"}, {"cell", "crosshair"},
        {"hand1", "pointer"}, {"hand2", "pointer"}, {"watch", "wait"}, {"left_ptr_watch", "progress"},
        {"question_arrow", "help"}, {"left_ptr", "default"}, {"dnd-move", "grabbing"}}};
    const auto at = std::ranges::find(kAliases, name, &Alias::first);
    return at == kAliases.end() ? "default" : at->second;
}

}  // namespace opensal
