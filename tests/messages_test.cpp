// What a program and a provider say to each other: how it is written, that nothing else is read as a message, how it goes over a
// stream, what a key is, and where a popup goes.
import std;
import boost.ut;
import opensal.keys;
import opensal.stream;
import opensal.surface;
import openhal.input;

using namespace boost::ut;
using namespace opensal;
using namespace opensal::surface;

namespace {

const std::vector<Message> kAll{
    openhal::provider::Hello{.interfaces = {std::string(kInterface)}, .parts = {"surface"}}, openhal::provider::Refused{{"why"}}, openhal::provider::Ended{"why"},
    openhal::provider::There{.number = 1}, openhal::provider::Gone{1, "away"}, openhal::provider::Memory{1, 4096}, openhal::provider::Forget{1},
    Open{.surface = 1, .title = "a window", .name = "it", .width = 640, .height = 480}, Pop{.surface = 2, .of = 1, .x = fine(1), .side = Side::left, .takes = Takes::pointer, .width = 9, .height = 9},
    Shut{1}, State{1, 2, 640, 480, 960, 720, 180, is::typed_to | is::seen, 60000}, Frame{1, 2, 3, 4, 0, 2560, 640, 480, {0, 0, 4, 4}}, Shown{1, 2, 3}, Title{1, "b"}, Icon{1, 2, 0, 64},
    Limits{1, 10, 10, 0, 0}, Resize{1, 5, 5}, Become{1, As::whole_screen, 7}, Asked{1}, Stay{1}, Areas{1, {0, 1, 2, 3, 4}}, Menu{1, 2, 3, 4}, Cursor{.surface = 1, .name = "text"},
    Hold{1, true, false, 9}, Key{1, 2, 3, Press::repeated, 30, 'a', mod::shift}, Pointer{1, 2, 3, Does::presses, fine(1.5), fine(-2), button::left, 0},
    Wheel{1, 2, 3, 4, 0, static_cast<std::uint32_t>(-120), 0}, Moved{1, 2, 3, 4}, Touch{1, 2, 3, Does::moves, 4, 5, 6, 7}, Pen{1, 2, 3, Does::presses, 4, 5, 6, 7, 8, pen::touches},
    Typing{1, true, 2, 3, 4, 5, Purpose::lines}, Text{1, false, "ni", 0, 2}, Offer{.number = 4, .surface = 1, .act = 2, .types = {"text/plain"}}, Ask{4, "text/plain", 2},
    Give{4, "text/plain", true, 9}, Files{4, {"a", "b"}, true}, Drag{.number = 5, .surface = 1, .act = 2, .types = {"text/plain"}}, Dragged{5, true}, Looks{Known::yes, Known::no, 0xff336699},
    Speaks{"openmui.tree@0.1", 1, "main"}, Reader{1, "openmui.tree@0.1", "agent:ada", May::reversible}, Shifted{1, 0, 40, 640, 400, 0, 0}, File{4, "a letter.txt", false, 700},
    Pick{.number = kPicked + 6, .surface = 1, .act = 2, .what = What::save, .title = "Save", .name = "a letter.txt", .endings = {"txt"}},
    Plays{true}, Pad{1, true, "a gamepad", {0, 0, 255}}, Played{1, 1, 2, 3, {1}}, Shake{1, 65535, 0, 200}};

std::vector<std::byte> bytes_of(std::string_view s) {
    std::vector<std::byte> out;
    for (const char c : s) out.push_back(static_cast<std::byte>(c));
    return out;
}

}  // namespace

int main() {
    "every message is written and read, by its number"_test = [] {
        std::set<std::uint32_t> seen;
        for (const auto& m : kAll) {
            const auto bytes = encode(m);
            const auto read = decode(bytes);
            const bool same = read && read->index() == m.index() && encode(*read) == bytes;
            expect(same) << openhal::wire::number_of(m);
            seen.insert(openhal::wire::number_of(m));
            expect(!decode(std::span(bytes).first(bytes.size() - 1)));
            auto longer = bytes;
            longer.push_back(std::byte{0});
            expect(!decode(longer));
        }
        expect(seen.size() == kAll.size() && seen.size() == std::variant_size_v<Message>) << "every message is examined";
        expect(*seen.rbegin() == 296u && *std::ranges::lower_bound(seen, 8u) == kFirst);
        std::mt19937_64 random{20261226};
        for (int round = 0; round < 30'000; ++round) {
            auto bytes = encode(kAll[random() % kAll.size()]);
            for (auto n = random() % 5; n > 0; --n) bytes[random() % bytes.size()] = static_cast<std::byte>(random());
            bytes.resize(random() % (bytes.size() + 1));
            const auto read = decode(bytes);
            expect(read.has_value() || !read.error().empty());
        }
    };

    "a stream carries what would be in memory, in whatever pieces it comes"_test = [] {
        std::mt19937_64 random{8};
        std::vector<stream::Carried> sent;
        std::vector<std::byte> all;
        for (const auto& m : kAll) {
            const auto size = stream::content_of(m);
            if (!size) continue;
            // Runs, as a picture has, and noise, which nothing makes shorter.
            stream::Carried c{m, std::vector<std::byte>(static_cast<std::size_t>(*size))};
            for (std::size_t i = 0; i < c.content.size(); ++i) c.content[i] = static_cast<std::byte>(sent.size() % 2 ? random() : i / 100);
            const auto packed = stream::pack(c);
            expect(fatal(packed.has_value()));
            all.insert(all.end(), packed->begin(), packed->end());
            sent.push_back(std::move(c));
        }
        expect(eq(kAll.size() - sent.size(), 4uz)) << "memory, forget, files and a reader";
        for (const std::size_t most : {all.size(), std::size_t{7000}, std::size_t{13}}) {
            stream::Reader reader;
            std::size_t    at = 0, whole = 0;
            while (at < all.size()) {
                const auto n = std::min<std::size_t>(all.size() - at, 1 + random() % most);
                reader.feed(std::span(all).subspan(at, n));
                at += n;
                while (true) {
                    auto c = reader.next();
                    expect(fatal(c.has_value()));
                    if (!*c) break;
                    const bool same = whole < sent.size() && encode((*c)->message) == encode(sent[whole].message) && (*c)->content == sent[whole].content;
                    expect(same) << whole;
                    ++whole;
                }
            }
            expect(eq(whole, sent.size()));
        }
        expect(!stream::pack({Frame{.width = 2, .height = 2}, std::vector<std::byte>(3)}));
        for (int round = 0; round < 3'000; ++round) {
            auto bytes = all;
            bytes[random() % 2000] = static_cast<std::byte>(random());
            bytes.resize(2000);
            stream::Reader reader;
            reader.feed(bytes);
            while (true)
                if (const auto c = reader.next(); !c || !*c) break;
        }
    };

    "what is compressed is what it was"_test = [] {
        std::mt19937_64 random{4};
        for (std::size_t n : {0uz, 1uz, 12uz, 13uz, 64uz, 300uz, 70'000uz, 1'000'000uz}) {
            std::vector<std::byte> in(n);
            for (std::size_t i = 0; i < n; ++i) in[i] = static_cast<std::byte>(i % 1000 < 900 ? i / 4000 : random());
            const auto packed = stream::compress(in);
            expect(stream::expand(packed, n) == in) << n;
            expect(!stream::expand(packed, n + 1));
        }
        expect(!stream::expand(bytes_of("\x1f"), 100) && !stream::expand(bytes_of("\x04"), 8)) << "a match before the beginning";
    };

    "a key is what is printed there"_test = [] {
        keys::Layout us;
        expect(us.symbol(30, 0) == 'a' && us.symbol(30, mod::shift) == 'A' && us.symbol(30, mod::caps) == 'A' && us.symbol(30, mod::caps | mod::shift) == 'a');
        expect(us.symbol(2, mod::caps) == '1' && us.symbol(2, mod::shift) == '!' && us.symbol(28, 0) == keys::sym::enter && us.symbol(63, 0) == keys::sym::f1 + 4);
        expect(us.symbol(71, 0) == 0xff95 && us.symbol(71, mod::num) == 0xffb7 && us.modifier(100) == mod::alt && us.symbol(100, 0) == 0xffeau && us.symbol(250, 0) == 0);
        // A German keyboard, told in two parts.
        using openhal::input::Event;
        keys::Layout de;
        const auto key = [](std::uint16_t code, std::uint16_t level, char32_t c) { return Event{code, level, static_cast<std::int32_t>(c)}.packed(); };
        de.hear({"de", true, {key(21, 0, U'z'), key(21, 1, U'Z'), key(16, 0, U'q'), key(16, 2, U'@')}});
        de.hear({"de", false, {key(26, 0, U'ü'), key(26, 1, U'Ü'), key(18, 2, U'€')}});
        expect(de.name() == "de" && de.symbol(21, 0) == 'z' && de.symbol(26, mod::caps) == 0xdcu && de.symbol(18, mod::altgr) == 0x010020acu && de.symbol(16, mod::altgr) == '@');
        expect(de.modifier(100) == mod::altgr && de.symbol(57, 0) == ' ' && de.symbol(44, 0) == 0);
        keys::Keyboard keyboard;
        expect(keyboard.strikes(42, 1).modifiers == mod::shift && keyboard.strikes(30, 1).symbol == 'A' && keyboard.strikes(30, 0).symbol == 'A' && keyboard.strikes(42, 0).modifiers == 0);
        keyboard.strikes(58, 1), keyboard.strikes(58, 0);
        expect(keyboard.modifiers() == mod::caps && keyboard.strikes(30, 2).symbol == 'A');
        expect(keys::written('a', mod::shift) == U'a' && keys::written('a', mod::ctrl) == 0 && keys::written(keys::sym::enter, 0) == 0);
        expect(keys::utf8(U'a') == "a" && keys::utf8(U'é') == "é" && keys::utf8(U'中') == "中" && keys::utf8(U'\U0001F600') == "😀");
        for (const char32_t c : {U'a', U'~', U'ü', U'中', U'\U0001F600'}) expect(keys::character_of(keys::symbol_of(c)) == c);
    };

    "keys together are read as a person writes them"_test = [] {
        using keys::Chord, keys::chord_of;
        expect(chord_of("Ctrl+Shift+v") == Chord{mod::ctrl | mod::shift, 'v'} && chord_of("cmd+Left") == Chord{mod::super, keys::sym::left} && chord_of("F12") == Chord{0, 0xffc9});
        expect(chord_of("ctrl++") == Chord{mod::ctrl, '+'} && chord_of("+") == Chord{0, '+'} && chord_of("esc") == Chord{0, keys::sym::escape} && chord_of("中") == Chord{0, 0x01004e2d});
        for (const auto* wrong : {"", "Ctrl+", "Hyper+a", "ab", "F25", "Ctrl+Nothing", "\xff"}) expect(!chord_of(wrong)) << wrong;
        for (const std::uint32_t s : {0x61u, 0x41u, 0x21u, 0x20u, keys::sym::enter, keys::sym::f1 + 11, keys::sym::f1 + 23}) {
            const auto stroke = keys::stroke_of(s);
            expect(stroke && keys::Layout{}.symbol(stroke->code, stroke->shift ? mod::shift : 0) == s) << s;
        }
        expect(keys::pastes('v', mod::ctrl) && keys::pastes('V', mod::super | mod::shift) && keys::pastes(keys::sym::insert, mod::shift | mod::num));
        expect(!keys::pastes('v', 0) && !keys::pastes('v', mod::ctrl | mod::alt) && !keys::pastes('c', mod::ctrl) && !keys::pastes(keys::sym::insert, 0));
    };

    "a popup goes where there is room"_test = [] {
        const Rect room{0, 0, 100, 100};
        expect(placed({10, 10, 20, 5}, Side::below, 30, 40, room) == Rect{10, 15, 30, 40});
        expect(placed({10, 80, 20, 5}, Side::below, 30, 40, room) == Rect{10, 40, 30, 40}) << "above, as there is no room below";
        expect(placed({90, 10, 5, 5}, Side::below, 30, 40, room) == Rect{70, 15, 30, 40}) << "moved along";
        expect(placed({60, 10, 20, 5}, Side::right, 30, 40, room) == Rect{30, 10, 30, 40} && placed({5, 10, 20, 5}, Side::left, 30, 40, room) == Rect{25, 10, 30, 40});
        expect(placed({10, 50, 20, 5}, Side::below, 30, 90, room) == Rect{10, 10, 30, 90}) << "room at neither side";
        expect(device(640, 180) == 960u && logical_of(960, 180) == 640u && logical_of(1, 600) == 1u && device(1, 1) == 1u && device(3, 160) == 4u && logical(fine(-3.25)) == -3.25);
        expect(cursor_named("grab") == "grab" && cursor_named("col-resize") == "ew-resize" && cursor_named("whatever") == "default");
    };
}
