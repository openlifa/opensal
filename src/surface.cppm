// opensal.surface: what a program and a provider say to each other of the program's surfaces (SPEC.md §3 to §9 and §13, the numbers §11).
//
// The conversation is openhal's (openhal §3.5 to §3.12), and so are its first words, shared memory and its end. Pictures are not
// among these messages: they lie in memory both sides map.
export module opensal.surface;

import std;
export import opensal;

export namespace opensal::surface {

namespace provider = openhal::provider;
namespace wire = openhal::wire;

inline constexpr std::uint32_t kFirst = 256;    // of 64 numbers no class of devices has

// ── surfaces ────────────────────────────────────────────────────────

// Program → provider. The number is the program's to choose, from 1 to `kMostNumber`.
struct Open {
    static constexpr std::uint32_t kNumber = 256;
    std::uint32_t surface { 0 }, of { 0 };             // the window it is a dialog of, or 0
    bool          modal { false }, bordered { true };
    std::string   title, name;                         // `name`: the program's, by which a desktop knows its windows
    std::uint32_t width { 0 }, height { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.of, m.modal, m.bordered, m.title, m.name, m.width, m.height); }
};
enum class Takes : std::uint8_t { nothing, pointer, keys };    // each with those before it
struct Pop {
    static constexpr std::uint32_t kNumber = 257;
    std::uint32_t surface { 0 }, of { 0 };
    std::uint32_t x { 0 }, y { 0 }, wide { 0 }, high { 0 };    // what of that it belongs to; places two's complement
    Side          side { Side::below };
    Takes         takes { Takes::keys };
    std::uint32_t width { 0 }, height { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.of, m.x, m.y, m.wide, m.high, m.side, m.takes, m.width, m.height); }
};
struct Shut {
    static constexpr std::uint32_t kNumber = 258;
    std::uint32_t surface { 0 };
    static void members(auto& m, auto&& f) { f(m.surface); }
};
struct State {                                         // provider → program
    static constexpr std::uint32_t kNumber = 259;
    std::uint32_t surface { 0 }, size { 0 };           // the size's number: another where it, or the density, is another
    std::uint32_t width { 0 }, height { 0 };           // logical pixels
    std::uint32_t wide { 0 }, high { 0 };              // and device pixels, which a frame has
    std::uint32_t density { kDensity }, flags { 0 }, refresh { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.size, m.width, m.height, m.wide, m.high, m.density, m.flags, m.refresh); }
};
struct Frame {
    static constexpr std::uint32_t kNumber = 260;
    std::uint32_t              surface { 0 };
    std::uint64_t              number { 0 };
    std::uint32_t              size { 0 };             // the number of the one it was drawn for
    std::uint32_t              memory { 0 };
    std::uint64_t              offset { 0 };
    std::uint32_t              stride { 0 }, width { 0 }, height { 0 };
    std::vector<std::uint32_t> changed;                // four a rectangle; none: all of it
    static void members(auto& m, auto&& f) { f(m.surface, m.number, m.size, m.memory, m.offset, m.stride, m.width, m.height, m.changed); }
};
struct Shown {                                         // provider → program
    static constexpr std::uint32_t kNumber = 261;
    std::uint32_t surface { 0 };
    std::uint64_t number { 0 }, when { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.number, m.when); }
};
struct Title {
    static constexpr std::uint32_t kNumber = 262;
    std::uint32_t surface { 0 };
    std::string   title;
    static void members(auto& m, auto&& f) { f(m.surface, m.title); }
};
struct Icon {
    static constexpr std::uint32_t kNumber = 263;
    std::uint32_t surface { 0 }, memory { 0 };         // 0: none
    std::uint64_t offset { 0 };
    std::uint32_t side { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.memory, m.offset, m.side); }
};
struct Limits {
    static constexpr std::uint32_t kNumber = 264;
    std::uint32_t surface { 0 }, least_width { 0 }, least_height { 0 }, most_width { 0 }, most_height { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.least_width, m.least_height, m.most_width, m.most_height); }
};
struct Resize {
    static constexpr std::uint32_t kNumber = 265;
    std::uint32_t surface { 0 }, width { 0 }, height { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.width, m.height); }
};
enum class As : std::uint8_t { placed, maximised, whole_screen, put_away, before_others };
struct Become {
    static constexpr std::uint32_t kNumber = 266;
    std::uint32_t surface { 0 };
    As            as { As::placed };
    std::uint64_t act { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.as, m.act); }
};
struct Asked {                                         // provider → program: a person closes it
    static constexpr std::uint32_t kNumber = 267;
    std::uint32_t surface { 0 };
    static void members(auto& m, auto&& f) { f(m.surface); }
};
struct Stay {                                          // it does not close
    static constexpr std::uint32_t kNumber = 268;
    std::uint32_t surface { 0 };
    static void members(auto& m, auto&& f) { f(m.surface); }
};

// Part `border` (§4): what of the picture a person moves the window by, and the like; openhal's numbers of the areas.
struct Areas {
    static constexpr std::uint32_t kNumber = 269;
    std::uint32_t              surface { 0 };
    std::vector<std::uint32_t> areas;                  // five each: what, and a rectangle
    static void members(auto& m, auto&& f) { f(m.surface, m.areas); }
};
struct Menu {
    static constexpr std::uint32_t kNumber = 270;
    std::uint32_t surface { 0 }, x { 0 }, y { 0 };
    std::uint64_t act { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.x, m.y, m.act); }
};

// ── the pointer, keys, touches and pens (§6) ────────────────────────

struct Cursor {
    static constexpr std::uint32_t kNumber = 271;
    std::uint32_t surface { 0 };
    std::string   name;                                // one of `kCursors`, or
    std::uint32_t memory { 0 };                        // a picture; neither: none is shown
    std::uint64_t offset { 0 };
    std::uint32_t width { 0 }, height { 0 }, hot_x { 0 }, hot_y { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.name, m.memory, m.offset, m.width, m.height, m.hot_x, m.hot_y); }
};
struct Hold {
    static constexpr std::uint32_t kNumber = 272;
    std::uint32_t surface { 0 };
    bool          pointer { false }, keys { false };
    std::uint64_t act { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.pointer, m.keys, m.act); }
};
// Provider → program, all of these. `act` is a person's, to be shown for what §5 names; 0 where it is none.
enum class Press : std::uint8_t { up, down, repeated };
struct Key {
    static constexpr std::uint32_t kNumber = 273;
    std::uint32_t surface { 0 };
    std::uint64_t act { 0 }, when { 0 };
    Press         press { Press::down };
    std::uint32_t code { 0 }, symbol { 0 }, modifiers { 0 };    // its place (openhal §6.10), what it is there (`opensal.keys`)
    static void members(auto& m, auto&& f) { f(m.surface, m.act, m.when, m.press, m.code, m.symbol, m.modifiers); }
};
enum class Does : std::uint8_t { comes, moves, presses, lets_go, leaves };
struct Pointer {
    static constexpr std::uint32_t kNumber = 274;
    std::uint32_t surface { 0 };
    std::uint64_t act { 0 }, when { 0 };
    Does          does { Does::moves };
    std::uint32_t x { 0 }, y { 0 }, button { 0 }, modifiers { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.act, m.when, m.does, m.x, m.y, m.button, m.modifiers); }
};
struct Wheel {
    static constexpr std::uint32_t kNumber = 275;
    std::uint32_t surface { 0 };
    std::uint64_t when { 0 };
    std::uint32_t x { 0 }, y { 0 }, right { 0 }, down { 0 }, modifiers { 0 };    // 120ths of a notch, two's complement
    static void members(auto& m, auto&& f) { f(m.surface, m.when, m.x, m.y, m.right, m.down, m.modifiers); }
};
struct Moved {                                         // while the pointer is held
    static constexpr std::uint32_t kNumber = 276;
    std::uint32_t surface { 0 };
    std::uint64_t when { 0 };
    std::uint32_t right { 0 }, down { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.when, m.right, m.down); }
};
struct Touch {
    static constexpr std::uint32_t kNumber = 277;
    std::uint32_t surface { 0 };
    std::uint64_t act { 0 }, when { 0 };
    Does          does { Does::presses };              // `leaves`: it was not meant, and undoes what it began
    std::uint32_t finger { 0 }, x { 0 }, y { 0 }, pressure { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.act, m.when, m.does, m.finger, m.x, m.y, m.pressure); }
};
namespace pen { inline constexpr std::uint32_t touches = 1, button = 2, second = 4, eraser = 8; }
struct Pen {
    static constexpr std::uint32_t kNumber = 278;
    std::uint32_t surface { 0 };
    std::uint64_t act { 0 }, when { 0 };
    Does          does { Does::moves };
    std::uint32_t x { 0 }, y { 0 }, pressure { 0 }, tilt_x { 0 }, tilt_y { 0 }, flags { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.act, m.when, m.does, m.x, m.y, m.pressure, m.tilt_x, m.tilt_y, m.flags); }
};

// ── text (§7) ───────────────────────────────────────────────────────

enum class Purpose : std::uint8_t { text, secret, number, address, lines };
struct Typing {
    static constexpr std::uint32_t kNumber = 279;
    std::uint32_t surface { 0 };
    bool          wanted { false };
    std::uint32_t x { 0 }, y { 0 }, width { 0 }, height { 0 };    // logical pixels
    Purpose       purpose { Purpose::text };
    static void members(auto& m, auto&& f) { f(m.surface, m.wanted, m.x, m.y, m.width, m.height, m.purpose); }
};
struct Text {                                          // provider → program
    static constexpr std::uint32_t kNumber = 280;
    std::uint32_t surface { 0 };
    bool          typed { true };
    std::string   text;
    std::uint32_t begin { 0 }, end { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.typed, m.text, m.begin, m.end); }
};

// ── what passes between programs (§8) ───────────────────────────────

inline constexpr std::string_view kFiles = "text/uri-list";    // what is offered as this is given by `files`
enum class Place : std::uint8_t { clipboard, over };
struct Offer {                                         // both
    static constexpr std::uint32_t kNumber = 281;
    Place                    place { Place::clipboard };
    std::uint64_t            number { 0 };
    std::uint32_t            surface { 0 }, x { 0 }, y { 0 };
    bool                     dropped { false };
    std::uint64_t            act { 0 };
    std::vector<std::string> types;
    static void members(auto& m, auto&& f) { f(m.place, m.number, m.surface, m.x, m.y, m.dropped, m.act, m.types); }
};
struct Ask {                                           // both
    static constexpr std::uint32_t kNumber = 282;
    std::uint64_t number { 0 };
    std::string   type;
    std::uint64_t act { 0 };
    static void members(auto& m, auto&& f) { f(m.number, m.type, m.act); }
};
struct Give {                                          // both; + the file, where it is there
    static constexpr std::uint32_t kNumber = 283;
    std::uint64_t number { 0 };
    std::string   type;
    bool          there { false };
    std::uint64_t bytes { 0 };
    std::size_t handles() const { return there ? 1 : 0; }
    static void members(auto& m, auto&& f) { f(m.number, m.type, m.there, m.bytes); }
};
struct Files {                                         // provider → program; + a handle for each
    static constexpr std::uint32_t kNumber = 284;
    std::uint64_t            number { 0 };
    std::vector<std::string> names;
    bool                     more { false };
    std::size_t handles() const { return names.size(); }
    static void members(auto& m, auto&& f) { f(m.number, m.names, m.more); }
};
struct Drag {
    static constexpr std::uint32_t kNumber = 285;
    std::uint64_t            number { 0 };
    std::uint32_t            surface { 0 };
    std::uint64_t            act { 0 };
    std::vector<std::string> types;
    std::uint32_t            memory { 0 };             // what is drawn at the pointer meanwhile, or 0
    std::uint64_t            offset { 0 };
    std::uint32_t            width { 0 }, height { 0 }, hot_x { 0 }, hot_y { 0 };
    static void members(auto& m, auto&& f) { f(m.number, m.surface, m.act, m.types, m.memory, m.offset, m.width, m.height, m.hot_x, m.hot_y); }
};
struct Dragged {                                       // provider → program: where it ended
    static constexpr std::uint32_t kNumber = 286;
    std::uint64_t number { 0 };
    bool          taken { false };
    static void members(auto& m, auto&& f) { f(m.number, m.taken); }
};

// ── a person chooses files (§8.7, §8.8) ─────────────────────────────

inline constexpr std::uint64_t kPicked = 1ull << 63;      // the first number of a `Pick`
enum class What : std::uint8_t { file, files, directory, save };    // the last two are the part `save`'s
struct Pick {                                          // answered by `Files` of this number, once
    static constexpr std::uint32_t kNumber = 292;
    std::uint64_t            number { 0 };
    std::uint32_t            surface { 0 };
    std::uint64_t            act { 0 };
    What                     what { What::file };
    std::string              title, name;              // `name`: to begin with; its last part counts
    std::vector<std::string> endings;                  // "png"; none: any
    static void members(auto& m, auto&& f) { f(m.number, m.surface, m.act, m.what, m.title, m.name, m.endings); }
};

// ── gamepads (§6.8, §6.9) ───────────────────────────────────────────

struct Plays {
    static constexpr std::uint32_t kNumber = 293;
    bool wanted { false };
    static void members(auto& m, auto&& f) { f(m.wanted); }
};
struct Pad {                                           // provider → program
    static constexpr std::uint32_t kNumber = 294;
    std::uint32_t              pad { 0 };
    bool                       there { false };
    std::string                name;
    std::vector<std::uint32_t> axes;                   // three each: openhal's code, least, most
    static void members(auto& m, auto&& f) { f(m.pad, m.there, m.name, m.axes); }
};
struct Played {                                        // provider → program
    static constexpr std::uint32_t kNumber = 295;
    std::uint32_t              surface { 0 }, pad { 0 };
    std::uint64_t              act { 0 }, when { 0 };
    std::vector<std::uint64_t> events;                 // `openhal::input::Event::packed`, of one time and whole
    static void members(auto& m, auto&& f) { f(m.surface, m.pad, m.act, m.when, m.events); }
};
struct Shake {
    static constexpr std::uint32_t kNumber = 296;
    std::uint32_t pad { 0 }, strong { 0 }, weak { 0 }, milliseconds { 0 };
    static void members(auto& m, auto&& f) { f(m.pad, m.strong, m.weak, m.milliseconds); }
};

// ── how the person has it (§9) ──────────────────────────────────────

enum class Known : std::uint8_t { unknown, no, yes };
struct Looks {                                         // provider → program
    static constexpr std::uint32_t kNumber = 287;
    Known         dark { Known::unknown }, still { Known::unknown };
    std::uint32_t accent { 0 };                        // opaque ARGB, or 0: not known
    static void members(auto& m, auto&& f) { f(m.dark, m.still, m.accent); }
};

// ── the program's subject (§13) ─────────────────────────────────────

struct Speaks {
    static constexpr std::uint32_t kNumber = 288;
    std::string   protocol;                            // "openmui.tree@0.1"; empty: none any more
    std::uint32_t surface { 0 };                       // whose picture is of `node`; 0: the program as a whole
    std::string   node;
    static void members(auto& m, auto&& f) { f(m.protocol, m.surface, m.node); }
};
// The most a reader may do: openas's effects.
enum class May : std::uint8_t { read, reversible, irreversible, external };
struct Reader {                                        // provider → program; + the program's end of the connection
    static constexpr std::uint32_t kNumber = 289;
    std::uint64_t number { 0 };
    std::string   protocol, who;                       // `who` as openas writes an actor
    May           most { May::read };
    std::size_t handles() const { return 1; }
    static void members(auto& m, auto&& f) { f(m.number, m.protocol, m.who, m.most); }
};

// ── over a stream alone (§10) ───────────────────────────────────────

struct Shifted {                                       // before a frame: what lay there lies here now; device pixels
    static constexpr std::uint32_t kNumber = 290;
    std::uint32_t surface { 0 }, left { 0 }, top { 0 }, width { 0 }, height { 0 }, x { 0 }, y { 0 };
    static void members(auto& m, auto&& f) { f(m.surface, m.left, m.top, m.width, m.height, m.x, m.y); }
};
struct File {                                          // provider → program; what it holds follows
    static constexpr std::uint32_t kNumber = 291;
    std::uint64_t number { 0 };
    std::string   name;                                // its last part; empty: there is none to give
    bool          more { false };
    std::uint64_t bytes { 0 };
    static void members(auto& m, auto&& f) { f(m.number, m.name, m.more, m.bytes); }
};

using Own = std::variant<Open, Pop, Shut, State, Frame, Shown, Title, Icon, Limits, Resize, Become, Asked, Stay, Areas, Menu, Cursor, Hold, Key, Pointer, Wheel,
                         Moved, Touch, Pen, Typing, Text, Offer, Ask, Give, Files, Drag, Dragged, Looks, Speaks, Reader, Shifted, File, Pick, Plays, Pad, Played, Shake>;
using Message = wire::Join<provider::Common, Own>;

std::vector<std::byte> encode(const Message& message);
std::expected<Message, std::string> decode(std::span<const std::byte> bytes);

}  // namespace opensal::surface

module :private;

namespace opensal::surface {
template <class E, E Last> struct From0 { static constexpr E first {}, last { Last }; };
}
template <> struct openhal::wire::Range<opensal::Side> : opensal::surface::From0<opensal::Side, opensal::Side::left> {};
template <> struct openhal::wire::Range<opensal::surface::Takes> : opensal::surface::From0<opensal::surface::Takes, opensal::surface::Takes::keys> {};
template <> struct openhal::wire::Range<opensal::surface::As> : opensal::surface::From0<opensal::surface::As, opensal::surface::As::before_others> {};
template <> struct openhal::wire::Range<opensal::surface::Press> : opensal::surface::From0<opensal::surface::Press, opensal::surface::Press::repeated> {};
template <> struct openhal::wire::Range<opensal::surface::Does> : opensal::surface::From0<opensal::surface::Does, opensal::surface::Does::leaves> {};
template <> struct openhal::wire::Range<opensal::surface::Purpose> : opensal::surface::From0<opensal::surface::Purpose, opensal::surface::Purpose::lines> {};
template <> struct openhal::wire::Range<opensal::surface::Place> : opensal::surface::From0<opensal::surface::Place, opensal::surface::Place::over> {};
template <> struct openhal::wire::Range<opensal::surface::What> : opensal::surface::From0<opensal::surface::What, opensal::surface::What::save> {};
template <> struct openhal::wire::Range<opensal::surface::Known> : opensal::surface::From0<opensal::surface::Known, opensal::surface::Known::yes> {};
template <> struct openhal::wire::Range<opensal::surface::May> : opensal::surface::From0<opensal::surface::May, opensal::surface::May::external> {};

namespace opensal::surface {

std::vector<std::byte> encode(const Message& message) { return wire::encode(message); }
std::expected<Message, std::string> decode(std::span<const std::byte> bytes) { return wire::decode<Message>(bytes); }

}  // namespace opensal::surface
