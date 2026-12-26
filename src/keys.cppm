// opensal.keys: what a key is (SPEC.md §6.2). A key arrives as its place upon the keyboard, by the number Linux's input layer has
// for it; what is printed there is the person's layout, and is said as an X11 keysym, which every toolkit has a table of.
export module opensal.keys;

import std;
import opensal;
import openhal.input;

export namespace opensal::keys {

// The keysyms of keys that print nothing, as far as one is asked about by name here.
namespace sym {
inline constexpr std::uint32_t back_space = 0xff08, tab = 0xff09, enter = 0xff0d, escape = 0xff1b, home = 0xff50, left = 0xff51, up = 0xff52, right = 0xff53, down = 0xff54,
                               page_up = 0xff55, page_down = 0xff56, end = 0xff57, insert = 0xff63, menu = 0xff67, f1 = 0xffbe, shift = 0xffe1, ctrl = 0xffe3, caps = 0xffe5,
                               alt = 0xffe9, altgr = 0xfe03, super = 0xffeb, num = 0xff7f, del = 0xffff;
}

// A character's keysym, and the character a keysym prints (0: none).
std::uint32_t symbol_of(char32_t character);
char32_t      character_of(std::uint32_t symbol);

// What the keys are upon one keyboard: as in the United States until a provider of input has told (openhal §6.12).
class Layout {
public:
    void hear(const openhal::input::Layout& layout);
    // With these modifiers in effect; 0 for a place that has none.
    std::uint32_t symbol(std::uint32_t code, std::uint32_t modifiers) const;
    // The modifier a place is, or 0: the right Alt is AltGr where a layout prints something with it. Caps and Num are in effect
    // from one press to the next, the others while they are held.
    std::uint32_t modifier(std::uint32_t code) const;
    const std::string& name() const { return name_; }

private:
    bool third() const { return std::ranges::any_of(printed_, [](const auto& p) { return p.first.second > 1; }); }
    std::string                                                   name_ { "us" };
    std::map<std::pair<std::uint32_t, std::uint32_t>, char32_t> printed_;    // by place and level; none: the first of all layouts
};

// A keyboard in use: its layout, and which modifiers are in effect.
class Keyboard {
public:
    void hear(const openhal::input::Layout& layout) { layout_.hear(layout); }
    // A key goes down (1), comes again (2) or up (0): what is there now, and with which modifiers.
    struct Struck { std::uint32_t symbol { 0 }, modifiers { 0 }; };
    Struck strikes(std::uint32_t code, std::int32_t value);
    std::uint32_t modifiers() const;

private:
    Layout                  layout_;
    std::set<std::uint32_t> held_;
    std::uint32_t           toggled_ { 0 };
};

// The character a key writes where no input method does it, or 0: what is printed there, unless the key is a command.
char32_t written(std::uint32_t symbol, std::uint32_t modifiers);
std::string utf8(char32_t character);

// The key that types a keysym in the United States, for one who presses keys by what they are.
struct Stroke {
    std::uint32_t code { 0 };
    bool          shift { false };
    bool operator==(const Stroke&) const = default;
};
std::optional<Stroke> stroke_of(std::uint32_t symbol);

// Keys together, as a person writes them: `Ctrl+Shift+V`, `F5`, `Super+Left`, `a`. Nothing where one of them is no key.
struct Chord {
    std::uint32_t modifiers { 0 }, symbol { 0 };
    bool operator==(const Chord&) const = default;
};
std::optional<Chord> chord_of(std::string_view words);

// Whether this is how a person pastes: Ctrl+V, Super+V, Shift+Insert, or with Shift beside the first two (§8.4).
bool pastes(std::uint32_t symbol, std::uint32_t modifiers);

}  // namespace opensal::keys

module :private;

namespace opensal::keys {
namespace {

// The printing keys of the United States: the place, and what is there without Shift and with it.
struct Printed { std::uint32_t code; char plain, shifted; };
constexpr std::array<Printed, 48> kUs{{{2, '1', '!'}, {3, '2', '@'}, {4, '3', '#'}, {5, '4', '$'}, {6, '5', '%'}, {7, '6', '^'}, {8, '7', '&'}, {9, '8', '*'}, {10, '9', '('},
                                       {11, '0', ')'}, {12, '-', '_'}, {13, '=', '+'}, {16, 'q', 'Q'}, {17, 'w', 'W'}, {18, 'e', 'E'}, {19, 'r', 'R'}, {20, 't', 'T'}, {21, 'y', 'Y'},
                                       {22, 'u', 'U'}, {23, 'i', 'I'}, {24, 'o', 'O'}, {25, 'p', 'P'}, {26, '[', '{'}, {27, ']', '}'}, {30, 'a', 'A'}, {31, 's', 'S'}, {32, 'd', 'D'},
                                       {33, 'f', 'F'}, {34, 'g', 'G'}, {35, 'h', 'H'}, {36, 'j', 'J'}, {37, 'k', 'K'}, {38, 'l', 'L'}, {39, ';', ':'}, {40, '\'', '"'}, {41, '`', '~'},
                                       {43, '\\', '|'}, {44, 'z', 'Z'}, {45, 'x', 'X'}, {46, 'c', 'C'}, {47, 'v', 'V'}, {48, 'b', 'B'}, {49, 'n', 'N'}, {50, 'm', 'M'}, {51, ',', '<'},
                                       {52, '.', '>'}, {53, '/', '?'}, {57, ' ', ' '}}};

// The keys that print nothing. Several places may be one key: the first is the one that is pressed for it.
struct Named { std::uint32_t code, symbol; std::string_view name; };
constexpr std::array<Named, 45> kNamed{{{1, sym::escape, "Escape"}, {14, sym::back_space, "Backspace"}, {15, sym::tab, "Tab"}, {28, sym::enter, "Enter"}, {29, sym::ctrl, "Ctrl"},
                                        {42, sym::shift, "Shift"}, {54, 0xffe2, ""}, {56, sym::alt, "Alt"}, {58, sym::caps, "CapsLock"}, {69, sym::num, "NumLock"}, {70, 0xff14, "ScrollLock"},
                                        {87, 0xffc8, "F11"}, {88, 0xffc9, "F12"}, {96, 0xff8d, ""}, {97, 0xffe4, ""}, {99, 0xff61, "PrintScreen"}, {100, sym::altgr, "AltGr"},
                                        {102, sym::home, "Home"}, {103, sym::up, "Up"}, {104, sym::page_up, "PageUp"}, {105, sym::left, "Left"}, {106, sym::right, "Right"},
                                        {107, sym::end, "End"}, {108, sym::down, "Down"}, {109, sym::page_down, "PageDown"}, {110, sym::insert, "Insert"}, {111, sym::del, "Delete"},
                                        {113, 0x1008ff12, "Mute"}, {114, 0x1008ff11, "VolumeDown"}, {115, 0x1008ff13, "VolumeUp"}, {119, 0xff13, "Pause"}, {125, sym::super, "Super"},
                                        {126, 0xffec, ""}, {127, sym::menu, "Menu"}, {158, 0x1008ff26, "Back"}, {159, 0x1008ff27, "Forward"}, {163, 0x1008ff17, "NextTrack"},
                                        {164, 0x1008ff14, "Play"}, {165, 0x1008ff16, "PreviousTrack"}, {166, 0x1008ff15, "Stop"}, {55, 0xffaa, ""}, {74, 0xffad, ""}, {78, 0xffab, ""},
                                        {98, 0xffaf, ""}, {117, 0xffbd, ""}}};
// The digits' keys of the block at the side: what each is with Num in effect, and without.
struct Pad { std::uint32_t code, with, without; };
constexpr std::array<Pad, 11> kPad{{{71, 0xffb7, 0xff95}, {72, 0xffb8, 0xff97}, {73, 0xffb9, 0xff9a}, {75, 0xffb4, 0xff96}, {76, 0xffb5, 0xff9d}, {77, 0xffb6, 0xff98}, {79, 0xffb1, 0xff9c},
                                    {80, 0xffb2, 0xff99}, {81, 0xffb3, 0xff9b}, {82, 0xffb0, 0xff9e}, {83, 0xffae, 0xff9f}}};

std::uint32_t function_key(std::uint32_t code) {
    if (code >= 59 && code <= 68) return sym::f1 + (code - 59);
    if (code >= 183 && code <= 194) return sym::f1 + 12 + (code - 183);
    return 0;
}

bool same_word(std::string_view a, std::string_view b) {
    const auto low = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; };
    return std::ranges::equal(a, b, {}, low, low);
}

// The character a name of one is, where it is one character of UTF-8.
char32_t one_character(std::string_view s) {
    if (s.empty()) return 0;
    const auto at = [&](std::size_t i) { return static_cast<unsigned char>(s[i]); };
    const std::size_t length = at(0) < 0x80 ? 1 : at(0) >= 0xf0 ? 4 : at(0) >= 0xe0 ? 3 : at(0) >= 0xc0 ? 2 : 0;
    if (length != s.size()) return 0;
    char32_t c = length == 1 ? at(0) : at(0) & (0xffu >> (length + 1));
    for (std::size_t i = 1; i < length; ++i) {
        if ((at(i) & 0xc0) != 0x80) return 0;
        c = c << 6 | (at(i) & 0x3f);
    }
    return c;
}

}  // namespace

std::uint32_t symbol_of(char32_t c) {
    if (c == '\n' || c == '\r') return sym::enter;
    if (c == '\t') return sym::tab;
    if ((c >= 0x20 && c < 0x7f) || (c >= 0xa0 && c <= 0xff)) return static_cast<std::uint32_t>(c);
    return c > 0xff && c <= 0x10ffff ? 0x01000000u | static_cast<std::uint32_t>(c) : 0;
}

char32_t character_of(std::uint32_t s) {
    if ((s >= 0x20 && s < 0x7f) || (s >= 0xa0 && s <= 0xff)) return s;
    if (s > 0x01000000u && s <= 0x0110ffffu) return s & 0x00ffffffu;
    if (s >= 0xffb0 && s <= 0xffb9) return U'0' + (s - 0xffb0);
    static constexpr std::array<std::pair<std::uint32_t, char32_t>, 6> kBlock{{{0xffaa, U'*'}, {0xffab, U'+'}, {0xffad, U'-'}, {0xffae, U'.'}, {0xffaf, U'/'}, {0xffbd, U'='}}};
    const auto at = std::ranges::find(kBlock, s, &std::pair<std::uint32_t, char32_t>::first);
    return at == kBlock.end() ? 0 : at->second;
}

void Layout::hear(const openhal::input::Layout& layout) {
    if (layout.first) name_ = layout.name, printed_.clear();
    for (const auto packed : layout.keys) {
        const auto e = openhal::input::Event::of(packed);
        if (e.code < 4) printed_[{e.type, e.code}] = static_cast<char32_t>(e.value);
    }
}

std::uint32_t Layout::symbol(std::uint32_t code, std::uint32_t modifiers) const {
    if (code == 100 && !third()) return 0xffea;
    if (const auto at = std::ranges::find(kNamed, code, &Named::code); at != kNamed.end()) return at->symbol;
    if (const auto f = function_key(code)) return f;
    if (const auto at = std::ranges::find(kPad, code, &Pad::code); at != kPad.end()) return modifiers & mod::num ? at->with : at->without;
    const auto shift = (modifiers & mod::shift) != 0, caps = (modifiers & mod::caps) != 0;
    const auto at = [&](std::uint32_t level) -> char32_t {
        if (const auto found = printed_.find({code, level}); found != printed_.end()) return found->second;
        const auto us = std::ranges::find(kUs, code, &Printed::code);
        if ((!printed_.empty() && code != 57) || us == kUs.end() || level > 1) return 0;
        return static_cast<unsigned char>(level == 0 ? us->plain : us->shifted);
    };
    // Caps is Shift for letters alone: where the two levels are one letter's two cases.
    const auto letter = [](char32_t low, char32_t high) {
        return (low >= U'a' && low <= U'z' && high == low - 32) || (low >= 0xe0 && low <= 0xfe && low != 0xf7 && high == low - 32) || (low >= 0x430 && low <= 0x44f && high == low - 32)
               || (low >= 0x450 && low <= 0x45f && high == low - 80) || (low >= 0x3b1 && low <= 0x3c9 && high == low - 32) || (low > 0xff && high + 1 == low);
    };
    const std::uint32_t above = modifiers & mod::altgr ? 2 : 0;
    const auto          low = at(above), high = at(above + 1);
    const bool          upper = caps && letter(low, high) ? !shift : shift;
    const auto          c = upper && high ? high : low;
    if (c) return symbol_of(c);
    return above ? symbol(code, modifiers & ~mod::altgr) : 0;    // nothing is printed there with AltGr
}

std::uint32_t Layout::modifier(std::uint32_t code) const {
    switch (code) {
        case 42: case 54:   return mod::shift;
        case 29: case 97:   return mod::ctrl;
        case 56:            return mod::alt;
        case 100:           return third() ? mod::altgr : mod::alt;
        case 125: case 126: return mod::super;
        case 58:            return mod::caps;
        case 69:            return mod::num;
        default:            return 0;
    }
}

std::uint32_t Keyboard::modifiers() const {
    std::uint32_t all = toggled_;
    for (const auto code : held_) all |= layout_.modifier(code);
    return all;
}

Keyboard::Struck Keyboard::strikes(std::uint32_t code, std::int32_t value) {
    const auto m = layout_.modifier(code);
    if (m == mod::caps || m == mod::num) toggled_ ^= value == 1 ? m : 0;
    else if (m) value ? void(held_.insert(code)) : void(held_.erase(code));
    const auto in_effect = modifiers();
    return {layout_.symbol(code, in_effect), in_effect};
}

char32_t written(std::uint32_t symbol, std::uint32_t modifiers) { return modifiers & (mod::ctrl | mod::alt | mod::super) ? 0 : character_of(symbol); }

std::string utf8(char32_t c) {
    std::string out;
    const auto put = [&](std::uint32_t v) { out.push_back(static_cast<char>(v)); };
    if (c < 0x80) put(c);
    else if (c < 0x800) put(0xc0 | c >> 6), put(0x80 | (c & 0x3f));
    else if (c < 0x10000) put(0xe0 | c >> 12), put(0x80 | (c >> 6 & 0x3f)), put(0x80 | (c & 0x3f));
    else put(0xf0 | c >> 18), put(0x80 | (c >> 12 & 0x3f)), put(0x80 | (c >> 6 & 0x3f)), put(0x80 | (c & 0x3f));
    return out;
}

std::optional<Stroke> stroke_of(std::uint32_t symbol) {
    if (const auto at = std::ranges::find(kNamed, symbol, &Named::symbol); at != kNamed.end()) return Stroke{at->code, false};
    if (symbol >= sym::f1 && symbol < sym::f1 + 10) return Stroke{59 + (symbol - sym::f1), false};
    if (symbol >= sym::f1 + 12 && symbol < sym::f1 + 24) return Stroke{183 + (symbol - sym::f1 - 12), false};
    for (const auto& k : kUs) {
        if (static_cast<unsigned char>(k.plain) == symbol) return Stroke{k.code, false};
        if (static_cast<unsigned char>(k.shifted) == symbol) return Stroke{k.code, true};
    }
    return std::nullopt;
}

std::optional<Chord> chord_of(std::string_view words) {
    static constexpr std::array<std::pair<std::string_view, std::uint32_t>, 9> kModifiers{{{"shift", mod::shift}, {"ctrl", mod::ctrl}, {"control", mod::ctrl}, {"alt", mod::alt},
                                                                                          {"option", mod::alt}, {"super", mod::super}, {"cmd", mod::super}, {"win", mod::super},
                                                                                          {"altgr", mod::altgr}}};
    Chord chord;
    while (true) {
        // The key after the last plus may be the plus itself.
        const auto plus = words.find('+');
        if (plus == words.npos || plus + 1 >= words.size() || plus == 0) break;
        const auto word = words.substr(0, plus);
        const auto at = std::ranges::find_if(kModifiers, [&](const auto& m) { return same_word(m.first, word); });
        if (at == kModifiers.end()) return std::nullopt;
        chord.modifiers |= at->second;
        words.remove_prefix(plus + 1);
    }
    if (const auto c = one_character(words); c > 0x20 && c != 0x7f) {
        chord.symbol = symbol_of(c);
        return chord;
    }
    if (same_word(words, "space")) return chord.symbol = ' ', chord;
    if (same_word(words, "return")) words = "Enter";
    if (same_word(words, "esc")) words = "Escape";
    if (same_word(words, "cmd") || same_word(words, "win")) words = "Super";
    if (const auto at = std::ranges::find_if(kNamed, [&](const Named& n) { return !n.name.empty() && same_word(n.name, words); }); at != kNamed.end())
        return chord.symbol = at->symbol, chord;
    if (words.size() >= 2 && words.size() <= 3 && (words[0] == 'F' || words[0] == 'f')) {
        std::uint32_t n = 0;
        const auto [end, wrong] = std::from_chars(words.data() + 1, words.data() + words.size(), n);
        if (wrong == std::errc{} && end == words.data() + words.size() && n >= 1 && n <= 24) return chord.symbol = sym::f1 + n - 1, chord;
    }
    return std::nullopt;
}

bool pastes(std::uint32_t symbol, std::uint32_t modifiers) {
    const auto held = modifiers & (mod::shift | mod::ctrl | mod::alt | mod::super | mod::altgr);
    if (symbol == sym::insert) return held == mod::shift;
    if (symbol != 'v' && symbol != 'V') return false;
    return (held & ~mod::shift) == mod::ctrl || (held & ~mod::shift) == mod::super;
}

}  // namespace opensal::keys
