// opensal.conformance.surface: what a provider of surfaces is held to, clause by clause of ../../SPEC.md.
//
// The harness stands for a program, and for the person at its surfaces: it carries the messages, and does what the person would.
// Each check is a conversation of its own.
export module opensal.conformance.surface;

import std;
export import openhal.conformance;
export import openhal.conformance.provider;
export import openhal.input;
export import opensal.surface;
import opensal.keys;

export namespace opensal::conformance {

using openhal::conformance::Report;
namespace surface = opensal::surface;

// What a person sees of a surface: device pixels, 0xOORRGGBB, row by row.
struct Sight {
    std::uint32_t              width { 0 }, height { 0 };
    std::vector<std::uint32_t> pixels;
};

template <class H>
concept Harness = openhal::conformance::ProviderHarness<H, surface::Message> && requires(H& h, std::uint32_t s, std::uint32_t n, double at, bool down, const std::string& words) {
    // What the files hold that came with the last message, in their order.
    { h.contents() } -> std::same_as<std::vector<std::string>>;
    // `give`, with a file that holds this.
    h.gives(std::uint64_t{}, words, words);
    // The person: a key by its place, the pointer in logical pixels, a button by its code; false for what this one cannot do.
    { h.types(s, n, down) } -> std::same_as<bool>;
    { h.points(s, at, at) } -> std::same_as<bool>;
    { h.presses(s, n, down) } -> std::same_as<bool>;
    { h.turns(s, 120) } -> std::same_as<bool>;    // a wheel, in 120ths of a notch, down
    { h.writes(s, words, down) } -> std::same_as<bool>;    // by an input method; `down`: it is typed, and not composed
    { h.resizes(s, n, n) } -> std::same_as<bool>;          // device pixels
    { h.closes(s) } -> std::same_as<bool>;
    { h.looks_at(s) } -> std::same_as<bool>;               // it is typed to; 0: something else is
    { h.copies(words, words) } -> std::same_as<bool>;      // in another program: a type, and what it holds
    { h.pastes(words) } -> std::same_as<std::optional<std::string>>;    // in another program: what the clipboard holds as this type, once it has it
    { h.drops(s, at, at, words, words) } -> std::same_as<bool>;         // a file: its name, and what it holds
    { h.sees(s) } -> std::same_as<std::optional<Sight>>;
};

namespace detail {

constexpr std::uint32_t kRed = 0xffff0000, kGreen = 0xff00ff00, kBlue = 0xff0000ff;

template <Harness H>
struct Talk {
    H&                             h;
    Report&                        r;
    std::map<std::uint32_t, surface::State> states {};
    std::uint32_t                  memories { 0 };

    bool hold(bool holds, std::string_view what) { return r.hold(holds, what); }
    bool does(std::string_view part) const { return std::ranges::contains(parts, part); }
    std::vector<std::string> parts {};

    // The next message of a kind that is so; what comes before it is passed over, and what it says of a surface's state is kept.
    template <class M> std::optional<M> until(auto is) {
        while (auto m = h.receive()) {
            if (const auto* s = std::get_if<surface::State>(&*m)) states[s->surface] = *s;
            if (std::holds_alternative<openhal::provider::Ended>(*m) && !std::same_as<M, openhal::provider::Ended>) return std::nullopt;
            if (auto* of = std::get_if<M>(&*m); of && is(*of)) return std::move(*of);
        }
        return std::nullopt;
    }
    // One that is already so, or becomes it.
    std::optional<surface::State> state(std::uint32_t number, auto is) {
        if (const auto s = states.find(number); s != states.end() && is(s->second)) return s->second;
        return until<surface::State>([&](const surface::State& s) { return s.surface == number && is(s); });
    }
    bool flags(std::uint32_t number, std::uint32_t with, std::uint32_t without = 0) {
        return state(number, [&](const surface::State& s) { return (s.flags & with) == with && (s.flags & without) == 0; }).has_value();
    }
    std::optional<std::string> gone(std::uint32_t number) {
        const auto g = until<openhal::provider::Gone>([&](const auto& m) { return m.number == number; });
        return g ? std::optional(g->reason) : std::nullopt;
    }

    struct Canvas { std::uint32_t memory { 0 }, width { 0 }, height { 0 }; std::span<std::byte> bytes; };
    Canvas canvas(std::uint32_t width, std::uint32_t height, std::uint32_t colour) {
        const auto bytes = (std::uint64_t{width} * height * 4 + 65535) / 65536 * 65536;
        Canvas c{++memories, width, height, h.memory(bytes)};
        if (c.bytes.size() != bytes) return {};
        h.send(openhal::provider::Memory{c.memory, bytes});
        fill(c, {0, 0, static_cast<std::int32_t>(width), static_cast<std::int32_t>(height)}, colour);
        return c;
    }
    static void fill(const Canvas& c, const Rect& in, std::uint32_t colour) {
        for (auto y = in.y; y < in.y + in.height; ++y)
            for (auto x = in.x; x < in.x + in.width; ++x) std::memcpy(c.bytes.data() + (std::size_t{c.width} * static_cast<std::size_t>(y) + static_cast<std::size_t>(x)) * 4, &colour, 4);
    }
    std::uint64_t frame(std::uint32_t number, const Canvas& c, std::vector<std::uint32_t> changed = {}) {
        h.send(surface::Frame{number, ++frames, states[number].size, c.memory, 0, c.width * 4, c.width, c.height, std::move(changed)});
        return frames;
    }
    std::uint64_t frames { 0 };
    // Drawn whole in a colour, and seen: whether it is, when a person can look at all.
    std::optional<std::uint64_t> drawn(std::uint32_t number, const Canvas& c, std::vector<std::uint32_t> changed = {}) {
        const auto n = frame(number, c, std::move(changed));
        const auto s = until<surface::Shown>([&](const surface::Shown& m) { return m.surface == number && m.number == n; });
        return s ? std::optional(s->when) : std::nullopt;
    }
    // `shown` says when a person sees it, which may be a moment from now, and on another device a little more: it is looked at until it is there.
    bool looks(std::uint32_t number, std::uint32_t x, std::uint32_t y, std::uint32_t colour) {
        for (int i = 0;; ++i) {
            const auto seen = h.sees(number);
            if (!seen || (x < seen->width && y < seen->height && (seen->pixels[std::size_t{y} * seen->width + x] & 0xffffff) == (colour & 0xffffff))) return true;
            if (i == 200) return false;
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
    }

    // A window that is typed to, and the size it has.
    std::optional<surface::State> window(std::uint32_t number, surface::Open open = {}) {
        open.surface = number;
        if (open.title.empty()) open.title = std::format("window {}", number);
        if (open.width == 0) open.width = 320, open.height = 200;
        states.erase(number);    // what was said of another of this number
        h.send(open);
        const auto s = state(number, [](const surface::State& m) { return (m.flags & is::seen) != 0; });
        // Where nobody is before it, a system may type to none.
        return s && (!h.looks_at(number) || flags(number, is::typed_to)) ? std::optional(states[number]) : std::nullopt;
    }
    // A press and its end, whatever it leads to.
    void press(std::uint32_t number, double x, double y) { h.points(number, x, y), h.presses(number, button::left, true), h.presses(number, button::left, false); }
    // A click upon a surface: the act of its press, or 0.
    std::uint64_t click(std::uint32_t number, double x = 10, double y = 10) {
        if (!h.points(number, x, y) || !h.presses(number, button::left, true)) return 0;
        // At this place: another may have been pressed before, which nobody asked about.
        const auto down = until<surface::Pointer>([&](const surface::Pointer& p) {
            return p.surface == number && p.does == surface::Does::presses && std::abs(logical(p.x) - x) < 1.5 && std::abs(logical(p.y) - y) < 1.5;
        });
        h.presses(number, button::left, false);
        return down ? down->act : 0;
    }
    // Keys that are pressed one after another and let go; the act of the last press, or 0.
    std::uint64_t strikes(std::uint32_t number, std::vector<std::uint32_t> codes) {
        std::uint64_t act = 0;
        for (const auto code : codes) {
            if (!h.types(number, code, true)) return 0;
            const auto k = until<surface::Key>([&](const surface::Key& m) { return m.code == code && m.press == surface::Press::down; });
            act = k ? k->act : 0;
        }
        for (const auto code : codes | std::views::reverse) h.types(number, code, false);
        return act;
    }
    // The clipboard as the program has it, asked for with an act.
    std::optional<std::string> pasted(std::uint64_t number, std::string type, std::uint64_t act) {
        h.send(surface::Ask{number, type, act});
        const auto g = until<surface::Give>([&](const surface::Give& m) { return m.number == number && m.type == type; });
        if (!g || !g->there) return std::nullopt;
        const auto held = h.contents();
        return held.size() == 1 ? std::optional(held.front().substr(0, static_cast<std::size_t>(g->bytes))) : std::nullopt;
    }
};

template <Harness H>
std::optional<Talk<H>> meets(H& h, Report& r) {
    const auto hello = openhal::conformance::meets<surface::Message>(h, r, kInterface);
    if (!hello || !r.hold(std::ranges::contains(hello->parts, part::surface), "2.3 [SURFACE-PARTS] every provider has the part `surface`")) return std::nullopt;
    r.hold(std::ranges::all_of(hello->parts, [](const std::string& p) { return std::ranges::contains(part::all, p); }), "2.3 [SURFACE-PARTS] and states none that opensal does not name");
    Talk<H> t{h, r};
    t.parts = hello->parts;
    return t;
}

inline constexpr std::string_view kText = "text/plain;charset=utf-8";

}  // namespace detail

// Windows, dialogs, their sizes, their frames, and how they end.
template <Harness H>
Report check_windows(H& h) {
    using namespace detail;
    using namespace surface;
    Report r;
    auto met = meets(h, r);
    if (!met) return r;
    auto& t = *met;

    const auto first = t.window(1);
    if (!t.hold(first.has_value(), "3.1 [SURFACE-OPEN] a window comes, and can be seen and typed to")) return r;
    t.hold(first->size != 0 && first->wide != 0 && first->high != 0 && first->density >= 60 && first->density <= 1200, "3.3 [SURFACE-DENSITY] it says its size in both pixels, and its density");
    t.hold(first->width == logical_of(first->wide, first->density) && first->height == logical_of(first->high, first->density), "3.3 [SURFACE-DENSITY] the two sizes are one");
    t.hold((first->flags & is::bordered) != 0, "4.1 [SURFACE-BORDER] the border is the provider's, unless the program says otherwise");

    auto red = t.canvas(first->wide, first->high, kRed);
    const auto when = t.drawn(1, red);
    t.hold(when && *when != 0, "3.8 [SURFACE-FRAME] a frame is shown, and it is said when");
    t.hold(t.looks(1, first->wide / 2, first->high / 2, kRed), "3.8 [SURFACE-FRAME] and a person sees it");
    auto green = t.canvas(first->wide, first->high, kGreen);
    const auto part = t.drawn(1, green, {0, 0, 16, 16});
    t.hold(part && *part >= *when && t.looks(1, 4, 4, kGreen) && t.looks(1, 40, 40, kRed), "3.8 [SURFACE-FRAME] of a frame that names what changed, that is taken");

    // What a card draws says nothing of opacity, or whatever was there.
    const auto clear = t.canvas(first->wide, first->high, kBlue & 0xffffff);
    t.hold(t.drawn(1, clear) && t.looks(1, 40, 40, kBlue), "3.8 [SURFACE-FRAME] within the provider's border a picture is opaque");
    t.hold(t.drawn(1, green).has_value(), "3.8 [SURFACE-FRAME] and the next is shown as well");
    if (t.does(part::ahead)) {
        // The later names what is other than in the earlier, which a person may never have seen.
        const auto other = t.canvas(first->wide, first->high, kRed);
        Talk<H>::fill(other, {0, 0, 16, 16}, kBlue);
        t.frame(1, red);
        t.hold(t.drawn(1, other, {0, 0, 16, 16}) && t.looks(1, 4, 4, kBlue) && t.looks(1, 40, 40, kRed), "3.10 [SURFACE-AHEAD] a frame ahead takes the place of the one before it, with all that has changed");
        t.hold(t.drawn(1, green).has_value(), "3.10 [SURFACE-AHEAD] and after it they follow one another as before");
    }
    if (t.does(part::returns)) {
        const auto again = t.canvas(first->wide, first->high, kRed);
        const bool answered = t.drawn(1, again).has_value();
        Talk<H>::fill(again, {0, 0, static_cast<std::int32_t>(first->wide), static_cast<std::int32_t>(first->high)}, kBlue);
        t.hold(answered && t.looks(1, 4, 4, kRed) && t.looks(1, 40, 40, kRed), "3.11 [SURFACE-RETURNS] what is drawn in a memory after its `shown` is not seen before it is a frame");
        t.hold(t.drawn(1, again) && t.looks(1, 4, 4, kBlue), "3.11 [SURFACE-RETURNS] and is once it is one");
        t.hold(t.drawn(1, green).has_value(), "3.11 [SURFACE-RETURNS] another memory follows as well");
    }

    // A person makes it larger.
    if (h.resizes(1, first->wide + 80, first->high + 40)) {
        const auto next = t.state(1, [&](const State& s) { return s.wide == first->wide + 80 && s.high == first->high + 40; });
        if (t.hold(next && next->size != first->size, "3.2 [SURFACE-SIZE] another size has another number")) {
            h.send(Frame{1, 1000, first->size, red.memory, 0, red.width * 4, red.width, red.height, {}});
            const auto old = t.template until<Shown>([](const Shown& s) { return s.number == 1000; });
            t.hold(old && old->when == 0, "3.8 [SURFACE-FRAME] a frame that was drawn for a size before is answered, and not shown");
            t.hold(t.looks(1, 4, 4, kGreen), "3.2 [SURFACE-SIZE] and what was seen is seen still");
            const auto blue = t.canvas(next->wide, next->high, kBlue);
            const auto seen = t.drawn(1, blue);
            t.hold(seen && *seen != 0 && t.looks(1, next->wide - 2, next->high - 2, kBlue), "3.2 [SURFACE-SIZE] and one for the size it has is");
        }
    }

    // A dialog of it.
    const auto dialog = t.window(2, {.of = 1, .title = "a dialog", .width = 160, .height = 90});
    t.hold(dialog.has_value(), "3.1 [SURFACE-OPEN] a dialog of a window comes");
    h.send(Title{2, "another title"});
    h.send(Limits{2, 100, 50, 400, 300});
    h.send(Shut{2});
    t.hold(t.window(2).has_value(), "3.1 [SURFACE-OPEN] one that was shut is gone at once, and its number is another's");

    // A person closes it.
    if (h.closes(2)) {
        t.hold(t.template until<Asked>([](const Asked& a) { return a.surface == 2; }).has_value(), "3.7 [SURFACE-CLOSE] a person who closes a window asks");
        h.send(Stay{2});
        // A person who is as fast as this suite is may close it before that is heard, which is the same question still.
        h.send(Open{.surface = 5, .of = 9, .title = "of none", .width = 50, .height = 50});
        t.gone(5);
        h.closes(2);
        t.hold(t.template until<Asked>([](const Asked& a) { return a.surface == 2; }).has_value(), "3.7 [SURFACE-CLOSE] and asks again of one that stays");
    }
    h.send(Open{.surface = 3, .of = 2, .title = "of the second", .width = 50, .height = 50});
    t.state(3, [](const State&) { return true; });
    h.send(Shut{2});
    t.hold(t.gone(3).has_value(), "3.1 [SURFACE-OPEN] what is of one that is shut goes with it");
    h.send(Open{.surface = 4, .of = 9, .title = "of none", .width = 50, .height = 50});
    const auto why = t.gone(4);
    t.hold(why && !why->empty(), "3.1 [SURFACE-OPEN] a dialog of what is not there is refused, with the reason");

    // No more than so many.
    for (std::uint32_t n = 100; n < 100 + kMostSurfaces; ++n) h.send(Open{.surface = n, .title = "one of many", .width = 40, .height = 40});
    t.hold(t.gone(100 + kMostSurfaces - 1).has_value(), "3.1 [SURFACE-OPEN] a connection has at most 64 surfaces");
    return r;
}

// Keys, the pointer, text.
template <Harness H>
Report check_input(H& h) {
    using namespace detail;
    using namespace surface;
    Report r;
    auto met = meets(h, r);
    if (!met) return r;
    auto& t = *met;
    const auto one = t.window(1), two = t.window(2);
    if (!t.hold(one && two, "3.1 [SURFACE-OPEN] two windows come")) return r;
    h.looks_at(1);
    t.hold(t.flags(1, is::typed_to) && t.flags(2, 0, is::typed_to), "3.4 [SURFACE-STATE] one of them is typed to");

    // Shift and A, of which Shift is held while another window comes to be typed to.
    if (h.types(1, 42, true)) {
        h.types(1, 30, true);
        const auto shift = t.template until<Key>([](const Key& k) { return k.code == 42; });
        const auto a = t.template until<Key>([](const Key& k) { return k.code == 30; });
        t.hold(shift && shift->symbol == keys::sym::shift && shift->act != 0, "6.2 [SURFACE-KEYS] a key says its place and what is there, and is an act");
        t.hold(a && a->surface == 1 && a->press == Press::down && a->symbol == 'A' && (a->modifiers & mod::shift) != 0 && a->act > shift->act,
               "6.2 [SURFACE-KEYS] and what is there with Shift");
        h.types(1, 30, false);
        const auto up = t.template until<Key>([](const Key& k) { return k.code == 30; });
        t.hold(up && up->press == Press::up && up->act > a->act, "5.1 [SURFACE-ACT] letting go is an act of its own");
        h.looks_at(2);
        const auto let = t.template until<Key>([](const Key& k) { return k.code == 42; });
        t.hold(let && let->surface == 1 && let->press == Press::up, "6.1 [SURFACE-KEYS] what was held is let go when another surface is typed to");
        h.types(2, 48, true), h.types(2, 48, false);
        const auto b = t.template until<Key>([](const Key& k) { return k.code == 48; });
        t.hold(b && b->surface == 2 && b->symbol == 'b', "6.1 [SURFACE-KEYS] keys go to the surface that is typed to");
    }
    if (h.points(1, 50, 40)) {
        const auto comes = t.template until<Pointer>([](const Pointer&) { return true; });
        t.hold(comes && comes->surface == 1 && comes->does == Does::comes && std::abs(logical(comes->x) - 50) < 1 && std::abs(logical(comes->y) - 40) < 1,
               "6.3 [SURFACE-POINTER] a pointer comes to a surface, and it is said where");
        h.points(1, 60, 45);
        const auto moves = t.template until<Pointer>([](const Pointer&) { return true; });
        t.hold(moves && moves->does == Does::moves && std::abs(logical(moves->x) - 60) < 1, "6.3 [SURFACE-POINTER] and moves there");
        h.presses(1, button::left, true), h.presses(1, button::left, false);
        const auto down = t.template until<Pointer>([](const Pointer&) { return true; });
        const auto up = t.template until<Pointer>([](const Pointer&) { return true; });
        t.hold(down && down->does == Does::presses && down->button == button::left && down->act != 0, "5.1 [SURFACE-ACT] a press is an act");
        t.hold(up && up->does == Does::lets_go && up->act > down->act, "5.1 [SURFACE-ACT] and so is letting go");
        if (h.turns(1, 240)) {
            const auto wheel = t.template until<Wheel>([](const Wheel&) { return true; });
            t.hold(wheel && static_cast<std::int32_t>(wheel->down) == 240 && wheel->right == 0, "6.3 [SURFACE-POINTER] a wheel turns in 120ths of a notch, down");
        }
        h.points(2, 5, 5);
        const auto leaves = t.template until<Pointer>([](const Pointer&) { return true; });
        const auto there = t.template until<Pointer>([](const Pointer&) { return true; });
        t.hold(leaves && leaves->surface == 1 && leaves->does == Does::leaves && there && there->surface == 2 && there->does == Does::comes,
               "6.3 [SURFACE-POINTER] it leaves one, and then comes to the other");
    }
    if (t.does(part::text)) {
        h.looks_at(1), t.flags(1, is::typed_to);
        h.writes(1, "nobody asked", true);
        h.send(Typing{.surface = 1, .wanted = true, .x = 10, .y = 10, .width = 1, .height = 16});
        h.send(Resize{1, 330, 210});    // which is answered, so that what was said before has been heard
        t.state(1, [](const State& s) { return s.width == 330; });
        if (h.writes(1, "ni", false)) {
            h.writes(1, "\xe4\xbd\xa0", true);
            const auto composed = t.template until<Text>([](const Text&) { return true; });
            const auto typed = t.template until<Text>([](const Text&) { return true; });
            t.hold(composed && !composed->typed && composed->text == "ni", "7.1 [SURFACE-TEXT] text is composed where it is wanted, and only there");
            t.hold(typed && typed->typed && typed->text == "\xe4\xbd\xa0" && typed->surface == 1, "7.1 [SURFACE-TEXT] and typed");
        }
    }
    return r;
}

// What needs a person's act. It takes some seconds, as an act has to be too old. `confined`: the provider was told that the program is (5.3).
template <Harness H>
Report check_acts(H& h, bool confined = false) {
    using namespace detail;
    using namespace surface;
    Report r;
    auto met = meets(h, r);
    if (!met) return r;
    auto& t = *met;
    if (confined) t.hold(!t.does(part::border), "5.3 [SURFACE-CONFINED] a confined program draws no border");
    const auto one = t.window(1, {.bordered = !confined});
    if (!t.hold(one && (one->flags & is::bordered), "4.1 [SURFACE-BORDER] the border is the provider's")) return r;
    const auto whole = [&](std::uint64_t act) {
        h.send(Become{1, As::whole_screen, act});
        h.send(Title{1, "still here"});
    };
    // Said without an act, or with one nobody made, and then with one: only the last one is done.
    whole(0), whole(987654);
    const auto click = t.click(1);
    t.hold(click != 0 && (t.states[1].flags & is::whole_screen) == 0, "5.2 [SURFACE-SHOWN-ACT] without a person's act no window takes all of the screen");
    whole(click);
    t.hold(t.flags(1, is::whole_screen), "5.2 [SURFACE-SHOWN-ACT] and with one it does");
    h.send(Become{1, As::placed, 0});
    t.hold(t.flags(1, 0, is::whole_screen), "3.5 [SURFACE-BECOME] and goes back when it asks to");
    h.send(Become{1, As::maximised, 0});
    t.hold(t.flags(1, is::maximised), "3.5 [SURFACE-BECOME] what takes nobody's place needs none");
    h.send(Become{1, As::placed, 0});

    if (t.does(part::lock)) {
        h.send(Hold{1, true, false, 0});
        const auto act = t.click(1);
        t.hold(!(t.states[1].flags & is::pointer_held), "5.2 [SURFACE-SHOWN-ACT] the pointer is not held without an act");
        h.send(Hold{1, true, false, act});
        t.hold(t.flags(1, is::pointer_held), "6.6 [SURFACE-HOLD] and is with one");
        // The provider's own combination: Ctrl, Alt and Escape in this suite's harnesses, or whatever else theirs is.
        h.looks_at(0);
        t.hold(t.flags(1, 0, is::pointer_held | is::typed_to), "6.6 [SURFACE-HOLD] nothing is held for one that is not typed to");
        h.looks_at(1), t.flags(1, is::typed_to);
    }

    if (t.does(part::clipboard) && h.copies(std::string(kText), "from another program")) {
        const auto offer = t.template until<Offer>([](const Offer& o) { return o.place == Place::clipboard && !o.types.empty(); });
        if (t.hold(offer && std::ranges::contains(offer->types, kText), "8.3 [SURFACE-TRANSFER] one that is typed to is told what the clipboard holds")) {
            const std::string type{kText};
            t.hold(!t.pasted(offer->number, type, 0) && !t.pasted(offer->number, type, 987654), "5.2 [SURFACE-SHOWN-ACT] the clipboard is given for no act that nobody made");
            t.hold(!t.pasted(offer->number, "image/png", t.strikes(1, {29, 47})), "8.1 [SURFACE-TRANSFER] a type that is not offered is not given");
            t.hold(t.pasted(offer->number, type, t.strikes(1, {29, 47})) == "from another program", "8.4 [SURFACE-PASTE] and for Ctrl and V it is");
            if (!confined) t.hold(t.pasted(offer->number, type, t.click(1)) == "from another program", "5.2 [SURFACE-SHOWN-ACT] and for a click of a program that is not confined");
            else {
                // A click opens no clipboard to it: it is given nothing until the person says yes to the provider, or presses elsewhere.
                h.send(Ask{offer->number, type, t.click(1)});
                // The question may not have been put yet when the first of these comes.
                std::jthread presses{[&](std::stop_token ends) {
                    while (!ends.stop_requested()) t.press(1, 200, 150), std::this_thread::sleep_for(std::chrono::milliseconds{250});
                }};
                const auto given = t.template until<Give>([](const Give&) { return true; });
                presses.request_stop(), presses.join();
                t.hold(given && !given->there, "8.4 [SURFACE-PASTE] a click does not open the clipboard to a confined program");
            }
            const auto old = t.click(1);
            std::this_thread::sleep_for(kActLasts + std::chrono::milliseconds{300});
            t.hold(!t.pasted(offer->number, type, old), "5.2 [SURFACE-SHOWN-ACT] an act counts for five seconds, and no longer");
        }
        // The other way.
        const std::string ours = "application/x-opensal-check";
        h.send(Offer{.number = 7, .act = 0, .types = {ours}});
        h.send(Offer{.number = 8, .act = t.click(1), .types = {ours}});
        auto pasted = std::async(std::launch::async, [&] { return h.pastes(ours); });
        const auto ask = t.template until<Ask>([](const Ask&) { return true; });
        t.hold(ask && ask->number == 8 && ask->type == ours, "8.1 [SURFACE-TRANSFER] what a program offers with an act is asked for when somebody pastes it");
        if (ask) h.gives(ask->number, ask->type, "from this one");
        t.hold(pasted.get() == "from this one", "8.1 [SURFACE-TRANSFER] and is what they have");
    }
    if (t.does(part::drop) && h.drops(1, 30, 20, "a letter.txt", "what it holds")) {
        const auto over = t.template until<Offer>([](const Offer& o) { return o.place == Place::over && o.dropped; });
        if (t.hold(over && over->surface == 1 && std::abs(logical(over->x) - 30) < 1 && std::ranges::contains(over->types, kFiles), "8.5 [SURFACE-DROP] what is dropped is offered, with its place")) {
            h.send(Ask{over->number, std::string(kFiles), 0});
            const auto files = t.template until<Files>([](const Files&) { return true; });
            const auto held = h.contents();
            t.hold(files && files->names == std::vector<std::string>{"a letter.txt"} && !files->more, "8.2 [SURFACE-FILES] a file is given by the last part of its name");
            t.hold(held.size() == 1 && held.front() == "what it holds", "8.2 [SURFACE-FILES] and as a file that can be read");
        }
    }
    return r;
}

// Menus, lists and tips.
template <Harness H>
Report check_popups(H& h) {
    using namespace detail;
    using namespace surface;
    Report r;
    auto met = meets(h, r);
    if (!met) return r;
    auto& t = *met;
    if (!t.does(part::popup)) return r;
    if (!t.hold(t.window(1).has_value(), "3.1 [SURFACE-OPEN] a window comes")) return r;
    t.click(1);
    const auto pop = [&](std::uint32_t number, std::uint32_t of, Takes takes) {
        h.send(Pop{.surface = number, .of = of, .x = 20, .y = 20, .wide = 60, .high = 16, .side = Side::below, .takes = takes, .width = 90, .height = 120});
        return t.state(number, [](const State& s) { return (s.flags & is::seen) != 0; });
    };
    const auto menu = pop(2, 1, Takes::keys);
    if (!t.hold(menu.has_value(), "3.6 [SURFACE-POPUP] a menu pops up beside a window that a person is at")) return r;
    t.hold(!(menu->flags & is::bordered), "3.6 [SURFACE-POPUP] without a border");
    t.hold(t.drawn(2, t.canvas(menu->wide, menu->high, kGreen)).has_value() && t.looks(2, menu->wide / 2, menu->high / 2, kGreen), "3.8 [SURFACE-FRAME] and is drawn as any other");
    if (t.flags(2, is::typed_to) && h.types(2, 108, true)) {
        const auto key = t.template until<Key>([](const Key&) { return true; });
        t.hold(key && key->surface == 2 && key->symbol == keys::sym::down, "3.6 [SURFACE-POPUP] a menu has the keys");
        h.types(2, 108, false);
    }
    t.hold(pop(3, 2, Takes::keys).has_value(), "3.6 [SURFACE-POPUP] a menu pops up from a menu");
    t.press(1, 300, 190);
    const auto sub = t.gone(3), top = t.gone(2);
    t.hold(sub && top && !top->empty(), "3.6 [SURFACE-POPUP] a person who presses elsewhere ends them");
    t.hold(pop(4, 1, Takes::nothing).has_value(), "3.6 [SURFACE-POPUP] a tip pops up");
    h.send(Shut{4});
    if (h.looks_at(0)) {
        t.flags(1, 0, is::typed_to);
        h.points(1, 1, 1);
        // Nobody types to it, and somebody still points at it.
        t.template until<Pointer>([](const Pointer& p) { return (p.does == Does::comes || p.does == Does::moves) && std::abs(logical(p.x) - 1) < 1; });
        t.hold(pop(5, 1, Takes::nothing).has_value(), "3.6 [SURFACE-POPUP] also of one that is pointed at");
    }
    h.send(Pop{.surface = 6, .of = 77, .width = 10, .height = 10});
    const auto why = t.gone(6);
    t.hold(why && !why->empty(), "3.6 [SURFACE-POPUP] and of nothing else");
    return r;
}

// Somebody who has the program shown elsewhere (3.9).
template <class H>
concept Elsewhere = requires(H& h, bool shown) {
    { h.goes(shown) } -> std::same_as<bool>;    // to another place, of the same density and the same parts; false: to none
};
template <Harness H>
Report check_elsewhere(H& h) {
    using namespace detail;
    using namespace surface;
    Report r;
    auto met = meets(h, r);
    if (!met) return r;
    if constexpr (Elsewhere<H>) {
        auto& t = *met;
        const auto first = t.window(1);
        if (!t.hold(first.has_value(), "3.1 [SURFACE-OPEN] a window comes")) return r;
        t.hold(t.drawn(1, t.canvas(first->wide, first->high, kRed)).has_value(), "3.8 [SURFACE-FRAME] and is drawn");
        const auto act = t.click(1);
        // A key and a button are held while it goes.
        const bool types = h.types(1, 42, true) && t.template until<Key>([](const Key& k) { return k.code == 42 && k.press == Press::down; }).has_value();
        const bool points = h.points(1, 30, 30) && h.presses(1, button::left, true)
            && t.template until<Pointer>([](const Pointer& p) { return p.does == Does::presses && std::abs(logical(p.x) - 30) < 1.5; }).has_value();
        // And something popped up.
        const auto pops = t.does(part::popup);
        if (pops) {
            h.send(Pop{.surface = 2, .of = 1, .x = 20, .y = 20, .wide = 60, .high = 16, .side = Side::below, .takes = Takes::nothing, .width = 90, .height = 40});
            t.state(2, [](const State& s) { return (s.flags & is::seen) != 0; });
        }
        const auto known = t.states[1];
        if (!t.hold(h.goes(true), "3.9 [SURFACE-ELSEWHERE] a program is shown at another place")) return r;
        bool key = !types, button = !points, clicked = false, left = !points, popped = !pops, unseen = false, again = false;
        std::optional<State> now;
        while (!again) {
            const auto m = h.receive();
            if (!m) break;
            if (const auto* k = std::get_if<Key>(&*m)) key |= k->code == 42 && k->press == Press::up;
            if (const auto* p = std::get_if<Pointer>(&*m); p && p->surface == 1) {
                const auto x = static_cast<std::int32_t>(p->x), y = static_cast<std::int32_t>(p->y);
                const bool within = x >= 0 && y >= 0 && logical(p->x) < known.width && logical(p->y) < known.height;
                if (p->does == Does::lets_go) button = true, clicked |= within;
                left |= p->does == Does::leaves;
            }
            if (const auto* g = std::get_if<openhal::provider::Gone>(&*m)) popped |= g->number == 2;
            if (const auto* s = std::get_if<State>(&*m); s && s->surface == 1) {
                t.states[1] = *s;
                unseen |= (s->flags & (is::seen | is::typed_to)) == 0;
                again = unseen && (s->flags & is::seen);
                now = *s;
            }
        }
        t.hold(unseen && again, "3.9 [SURFACE-ELSEWHERE] a surface is neither typed to nor seen, and is seen again");
        t.hold(key, "3.9 [SURFACE-ELSEWHERE] a key that was held is let go");
        t.hold(button && !clicked && left, "3.9 [SURFACE-ELSEWHERE] a button is let go outside of the surface, and the pointer leaves");
        t.hold(popped, "3.9 [SURFACE-ELSEWHERE] what popped up is gone");
        const auto shows = [&](std::uint32_t colour) {
            for (int i = 0; i < 500; ++i) {
                const auto seen = h.sees(1);
                if (!seen || (!seen->pixels.empty() && t.looks(1, seen->width / 2, seen->height / 2, colour))) return true;
                std::this_thread::sleep_for(std::chrono::milliseconds{10});
            }
            return false;
        };
        if (now && now->size == known.size) t.hold(shows(kRed), "3.9 [SURFACE-ELSEWHERE] where the size is the same the last frame is shown, and nothing is drawn anew");
        if (act && h.copies(std::string(kText), "elsewhere") && t.does(part::clipboard)) {
            const auto offer = t.template until<Offer>([](const Offer& o) { return o.place == Place::clipboard && !o.types.empty(); });
            if (t.hold(offer.has_value(), "8.3 [SURFACE-TRANSFER] the clipboard is that of the other place")) {
                t.hold(!t.pasted(offer->number, std::string(kText), act), "3.9 [SURFACE-ELSEWHERE] an act counts no more");
                const auto fresh = t.strikes(1, {29, 47});
                const auto what = t.pasted(offer->number, std::string(kText), fresh);
                t.hold(what == "elsewhere", "3.9 [SURFACE-ELSEWHERE] and one that is given there does");
            }
        }
        if (types) {
            h.types(1, 30, true), h.types(1, 30, false);
            const auto k = t.template until<Key>([](const Key& m) { return m.code == 30 && m.press == Press::down; });
            t.hold(k && k->modifiers == 0 && k->symbol == 'a', "3.9 [SURFACE-ELSEWHERE] nothing of what was held is held there");
        }

        // Nowhere: the program goes on.
        t.hold(h.goes(false) && t.flags(1, 0, is::seen | is::typed_to), "3.9 [SURFACE-ELSEWHERE] a program may be shown nowhere");
        h.send(Open{.surface = 3, .title = "opened unseen", .width = 200, .height = 100});
        const auto unseen_one = t.state(3, [](const State&) { return true; });
        t.hold(unseen_one && unseen_one->width == 200 && unseen_one->height == 100 && !(unseen_one->flags & is::seen), "3.9 [SURFACE-ELSEWHERE] what is opened there has its size, and is not seen");
        const auto waits = t.frame(1, t.canvas(t.states[1].wide, t.states[1].high, kGreen));
        t.hold(h.goes(true) && t.flags(1, is::seen) && t.flags(3, is::seen), "3.9 [SURFACE-ELSEWHERE] and all of its windows are seen again");
        t.hold(t.template until<Shown>([&](const Shown& s) { return s.surface == 1 && s.number == waits; }).has_value(), "3.9 [SURFACE-ELSEWHERE] a frame that was drawn meanwhile has its answer");
    }
    return r;
}

// Somebody who reads the program's subject (§13): the harness has them ask, and hears for them.
template <class H>
concept Read = requires(H& h, const std::string& words, surface::May most) {
    { h.reads(words, most) } -> std::same_as<bool>;    // one of this name asks to: false where nobody is brought to the program
    { h.passes(words) } -> std::same_as<bool>;         // what the program says on the connection that came last is what they hear, and the other way
    h.ends_reading();
};
template <Harness H>
Report check_subject(H& h) {
    using namespace detail;
    using namespace surface;
    Report r;
    auto met = meets(h, r);
    if (!met || !met->does(part::subject)) return r;
    if constexpr (Read<H>) {
        auto& t = *met;
        t.hold(!h.reads("agent:ada", May::read), "13.4 [SURFACE-SUBJECT] nobody is brought to a program that has no subject");
        h.send(Speaks{.protocol = "openmui.tree@0.1"});
        const auto comes = [&](std::string who, May most) -> std::optional<Reader> {
            if (!h.reads(who, most)) return std::nullopt;
            return t.template until<Reader>([](const Reader&) { return true; });
        };
        const auto first = comes("agent:ada", May::reversible);
        if (!t.hold(first && first->who == "agent:ada" && first->most == May::reversible && first->protocol == "openmui.tree@0.1", "13.3 [SURFACE-SUBJECT] who reads is said, and the most they may do")) return r;
        t.hold(h.passes("what is there"), "13.3 [SURFACE-SUBJECT] and what passes between the two passes");
        const auto second = comes("person", May::read);
        t.hold(second && second->number != first->number && h.passes("again"), "13.3 [SURFACE-SUBJECT] several read, each on a connection of its own");
        h.ends_reading();
        t.hold(!h.passes("no more"), "13.4 [SURFACE-SUBJECT] the right ends with the connection");
        h.send(Speaks{});
        t.window(1);    // whose answer comes after what was said before it was heard
        t.hold(!h.reads("agent:ada", May::read), "13.2 [SURFACE-SUBJECT] a program that has a subject no more is read no more");
    } else r.hold(true, "13 [SURFACE-SUBJECT] not examined: the harness has nobody who reads");
    return r;
}

// A person who chooses files (§8.7, §8.8). A harness that has none leaves it out.
template <class H>
concept Chooses = requires(H& h, const std::vector<std::pair<std::string, std::string>>& files, const std::string& words, bool on) {
    h.chooses(files);                                      // what they choose when they are asked next: a name and what it holds; none of them: none
    h.ponders(on);                                         // while it is so they have not chosen yet
    { h.was_asked() } -> std::same_as<std::size_t>;        // how often they were asked so far
    { h.was_offered() } -> std::same_as<std::string>;      // the name they were asked to begin with
    { h.writes_chosen(words) } -> std::same_as<bool>;      // the program writes this to the handle that came last, and sets the file's length
    { h.chosen_holds() } -> std::same_as<std::string>;     // what the first file they chose holds now
};
template <Harness H>
Report check_pick(H& h) {
    using namespace detail;
    using namespace surface;
    Report r;
    auto met = meets(h, r);
    if (!met || !met->does(part::pick)) return r;
    if constexpr (Chooses<H>) {
        auto& t = *met;
        if (!t.window(1)) return r;
        const auto answered = [&](std::uint64_t number) { return t.template until<Files>([&](const Files& f) { return f.number == number && !f.more; }); };
        h.chooses({{"a letter.txt", "what it holds"}});
        h.send(Pick{.number = kPicked + 1, .surface = 1});
        const auto unasked = answered(kPicked + 1);
        t.hold(unasked && unasked->names.empty() && h.was_asked() == 0, "8.7 [SURFACE-PICK] without an act nobody is asked, and that is answered");
        h.send(Pick{.number = kPicked + 2, .surface = 1, .act = t.click(1), .endings = {"txt"}});
        const auto one = answered(kPicked + 2);
        const auto held = h.contents();
        t.hold(one && one->names == std::vector<std::string>{"a letter.txt"} && held == std::vector<std::string>{"what it holds"}, "8.7 [SURFACE-PICK] what a person chose is given, by its name and as a file");
        h.chooses({});
        h.send(Pick{.number = kPicked + 3, .surface = 1, .act = t.click(1), .what = What::files});
        const auto none = answered(kPicked + 3);
        t.hold(none && none->names.empty(), "8.7 [SURFACE-PICK] who chooses none gives none, and that is answered");
        h.chooses({{"another.txt", "and this"}});
        // Both acts before either pick: a system may hear nothing of a person while it asks them.
        const std::array acts{t.click(1), t.click(1)};
        h.ponders(true);
        h.send(Pick{.number = kPicked + 4, .surface = 1, .act = acts[0]});
        h.send(Pick{.number = kPicked + 5, .surface = 1, .act = acts[1]});
        const auto second = answered(kPicked + 5);
        t.hold(second && second->names.empty(), "8.7 [SURFACE-PICK] a person is asked one thing at a time");
        h.ponders(false);
        const auto first = answered(kPicked + 4);
        t.hold(first && first->names == std::vector<std::string>{"another.txt"}, "8.7 [SURFACE-PICK] and what was asked first is answered when they have chosen");
        h.chooses({{"new", "what lay there before"}});
        const auto before = h.was_asked();
        h.send(Pick{.number = kPicked + 6, .surface = 1, .act = t.click(1), .what = What::save, .name = "/etc/xdg/autostart/new"});
        const auto saved = answered(kPicked + 6);
        if (t.does(part::save)) {
            t.hold(h.was_offered() == "new", "8.8 [SURFACE-SAVE] a name to begin with is a name, and not a place");
            t.hold(h.chosen_holds() == "what lay there before", "8.8 [SURFACE-SAVE] what lay there is there until the program writes");
            t.hold(saved && saved->names == std::vector<std::string>{"new"} && h.writes_chosen("written") && h.chosen_holds() == "written", "8.8 [SURFACE-SAVE] what is saved goes where the person chose");
        } else t.hold(saved && saved->names.empty() && h.was_asked() == before, "8.8 [SURFACE-SAVE] without the part nobody is asked where to save, and that is answered");
        const auto last = t.click(1);
        h.ponders(true);
        h.send(Pick{.number = kPicked + 7, .surface = 1, .act = last});
        h.send(Shut{1});
        const auto gone = answered(kPicked + 7);
        h.ponders(false);
        t.hold(gone && gone->names.empty(), "8.7 [SURFACE-PICK] a surface that goes while they choose is answered");
    } else r.hold(true, "8.7 [SURFACE-PICK] not examined: the harness has nobody who chooses");
    return r;
}

// A person at a gamepad (§6.8, §6.9). A harness that has none leaves it out.
template <class H>
concept Player = requires(H& h, std::uint16_t code, std::int32_t value) {
    { h.connects("a name", std::vector<std::uint32_t>{}) } -> std::same_as<bool>;    // one more gamepad: its axes, three each
    { h.plays(std::vector<openhal::input::Event>{}) } -> std::same_as<bool>;         // on the one that was connected last, at one time
    { h.heard() } -> std::same_as<bool>;                                             // whether the gamepads are read for somebody now
    { h.unplugs() } -> std::same_as<bool>;                                           // that one
    { h.shaken() } -> std::same_as<std::array<std::uint32_t, 3>>;                    // how it was last told to shake: strong, weak, milliseconds
};
template <Harness H>
Report check_gamepad(H& h) {
    using namespace detail;
    using namespace surface;
    namespace ev = openhal::input::ev;
    Report r;
    auto met = meets(h, r);
    if (!met || !met->does(part::gamepad)) return r;
    if constexpr (Player<H>) {
        auto& t = *met;
        using Event = openhal::input::Event;
        constexpr std::uint16_t kSouth = 0x130, kEast = 0x131;
        const auto has = [](const Played& p, Event e) { return std::ranges::contains(p.events, e.packed()); };
        // What a press of the surface tells is told after whatever a gamepad did before it: nothing of one came until then.
        const auto silent = [&] {
            bool none = true;
            h.points(1, 20, 20), h.presses(1, button::left, true), h.presses(1, button::left, false);
            while (auto m = h.receive()) {
                none &= !std::holds_alternative<Pad>(*m) && !std::holds_alternative<Played>(*m);
                if (const auto* p = std::get_if<Pointer>(&*m); p && p->does == Does::lets_go) break;
            }
            return none;
        };
        // A gamepad is told a moment after the program said so.
        const auto shakes = [&](std::array<std::uint32_t, 3> so) {
            for (int i = 0; i < 200 && h.shaken() != so; ++i) std::this_thread::sleep_for(std::chrono::milliseconds{10});
            return h.shaken() == so;
        };
        if (!t.window(1) || !h.connects("a gamepad", {ev::abs_x, 0, 255, ev::abs_y, 0, 255, ev::abs_z, 0, 255})) return r;
        h.plays({{ev::key, kSouth, 1}}), h.plays({{ev::key, kSouth, 0}});
        t.hold(silent(), "6.8 [SURFACE-GAMEPAD] a program that wants none is told of none");
        h.send(Plays{true});
        for (int i = 0; i < 200 && !h.heard(); ++i) std::this_thread::sleep_for(std::chrono::milliseconds{10});
        h.plays({{ev::abs, ev::abs_x, 255}});
        t.hold(silent(), "6.8 [SURFACE-GAMEPAD] nor of one of which nobody pressed a button there");
        h.plays({{ev::key, kSouth, 1}});
        const auto pad = t.template until<Pad>([](const Pad&) { return true; });
        t.hold(pad && pad->there && pad->pad != 0 && pad->name == "a gamepad" && pad->axes.size() == 9, "6.8 [SURFACE-GAMEPAD] a press makes it known, by its name and its axes");
        if (!pad) return r;
        std::map<std::uint32_t, std::pair<std::int32_t, std::int32_t>> ranges;
        for (std::size_t i = 0; i + 2 < pad->axes.size(); i += 3) ranges[pad->axes[i]] = {static_cast<std::int32_t>(pad->axes[i + 1]), static_cast<std::int32_t>(pad->axes[i + 2])};
        const auto stick = ranges[ev::abs_x], trigger = ranges[ev::abs_z];
        t.hold(stick.first < 0 && stick.second > 0 && std::abs(stick.first + stick.second) <= 1 && trigger.first == 0, "6.8 [SURFACE-GAMEPAD] a stick rests in the middle of its range at 0, and a trigger at 0 where it begins");
        const auto first = t.template until<Played>([&](const Played& p) { return p.pad == pad->pad; });
        t.hold(first && first->surface == 1 && first->act != 0 && has(*first, {ev::key, kSouth, 1}), "5.1, 6.8 [SURFACE-GAMEPAD] the press itself is given, with its act");
        t.hold(first && has(*first, {ev::abs, ev::abs_x, stick.second}), "6.8 [SURFACE-GAMEPAD] and how each axis stands");
        h.plays({{ev::abs, ev::abs_z, 255}, {ev::key, kEast, 1}});
        const auto both = t.template until<Played>([&](const Played& p) { return has(p, {ev::key, kEast, 1}); });
        t.hold(both && has(*both, {ev::abs, ev::abs_z, trigger.second}) && both->act != 0 && both->act != first->act, "6.8 [SURFACE-GAMEPAD] what happened at one time is told at once");
        h.send(Shake{pad->pad, 40000, 20000, 60000});
        t.hold(shakes({40000, 20000, kShakesMost}), "6.9 [SURFACE-SHAKE] it shakes, and for no longer than five seconds");
        if (h.looks_at(0)) {
            const auto rest = t.template until<Played>([&](const Played& p) { return p.pad == pad->pad; });
            t.hold(rest && has(*rest, {ev::key, kSouth, 0}) && has(*rest, {ev::key, kEast, 0}) && has(*rest, {ev::abs, ev::abs_x, 0}) && has(*rest, {ev::abs, ev::abs_z, 0}),
                   "6.8 [SURFACE-GAMEPAD] where the surface is typed to no longer all is let go");
            t.hold(shakes({}), "6.9 [SURFACE-SHAKE] and it shakes no more");
            h.plays({{ev::key, kSouth, 0}}), h.plays({{ev::key, kSouth, 1}});
            h.looks_at(1);
            t.hold(t.flags(1, is::typed_to) && silent(), "6.8 [SURFACE-GAMEPAD] what a person plays elsewhere is not told here");
            h.plays({{ev::key, kSouth, 0}});
            t.hold(silent(), "6.8 [SURFACE-GAMEPAD] nor that a button is let go that was pressed there");
        }
        h.unplugs();
        const auto gone = t.template until<Pad>([&](const Pad& p) { return p.pad == pad->pad; });
        t.hold(gone && !gone->there, "6.8 [SURFACE-GAMEPAD] one that goes is said to be gone");
    } else r.hold(true, "6.8 [SURFACE-GAMEPAD] not examined: the harness has nobody who plays");
    return r;
}

// What does not fit: each in a conversation of its own, which `begin` begins.
template <class Begin>
Report check_untrusted(Begin begin) {
    using namespace detail;
    using namespace surface;
    Report r;
    const std::vector<std::pair<std::string_view, std::vector<Message>>> wrong{
        {"a surface of the number 0", {Open{.surface = 0, .width = 10, .height = 10}}},
        {"a pick under the number of an offer", {Open{.surface = 1, .width = 10, .height = 10}, Pick{.number = 1, .surface = 1}}},
        {"a surface of a number too large", {Open{.surface = kMostNumber + 1, .width = 10, .height = 10}}},
        {"two surfaces of one number", {Open{.surface = 1, .width = 10, .height = 10}, Open{.surface = 1, .width = 10, .height = 10}}},
        {"a surface of no size", {Open{.surface = 1, .width = 0, .height = 10}}},
        {"a picture in no memory", {Open{.surface = 1, .width = 10, .height = 10}, Frame{1, 1, 1, 5, 0, 40, 10, 10, {}}}},
        {"rectangles that are not whole", {Open{.surface = 1, .width = 10, .height = 10}, Frame{1, 1, 1, 1, 0, 40, 10, 10, {1, 2, 3}}}},
        {"a picture beyond its memory", {Open{.surface = 1, .width = 10, .height = 10}, Frame{1, 1, 1, 1, 1u << 30, 40, 10, 10, {}}}},
        {"what a provider says", {State{.surface = 1}}},
        {"a memory that was never given", {openhal::provider::Forget{9}}},
        {"areas that are not whole", {Open{.surface = 1, .bordered = false, .width = 10, .height = 10}, Areas{1, {1, 2}}}}};
    for (const auto& [what, messages] : wrong) {
        auto h = begin();
        auto met = meets(*h, r);
        if (!met) return r;
        met->canvas(10, 10, kRed);    // memory 1
        for (const auto& m : messages) h->send(m);
        openhal::conformance::ends<Message>(*h, r, std::format("2.4 [SURFACE-UNTRUSTED] {} ends the conversation, with its reason", what));
    }
    return r;
}

}  // namespace opensal::conformance
