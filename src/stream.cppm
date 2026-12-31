// opensal.stream: the same conversation where the two sides share no memory and pass no handles (SPEC.md §10): over a network, or a
// machine's channel. What a message would have in memory or in a file comes after it, compressed where that is shorter.
export module opensal.stream;

import std;
export import opensal.surface;

export namespace opensal::stream {

// A message, and what belongs to it: a picture's rows without gaps, of a frame those of each changed rectangle in turn; what is given.
struct Carried {
    surface::Message       message;
    std::vector<std::byte> content;
};

inline constexpr std::uint64_t kMostContent = 1u << 28;
// How many bytes belong to a message; the error says why a stream does not carry it.
std::expected<std::uint64_t, std::string> content_of(const surface::Message& message);

// As it goes. The content is as long as `content_of` says; nothing where it is not, or a stream carries no such message.
std::optional<std::vector<std::byte>> pack(const Carried& carried);

// What comes, in whatever pieces.
class Reader {
public:
    void feed(std::span<const std::byte> bytes) { come_.insert(come_.end(), bytes.begin(), bytes.end()); }
    // The next that is whole; nothing while there is none. An error ends the conversation.
    std::expected<std::optional<Carried>, std::string> next();

private:
    std::vector<std::byte> come_;
    std::size_t            taken_ { 0 };
};

// One block of LZ4 (lz4.org, "LZ4 Block Format Description"), and what it holds, where that is so many bytes.
std::vector<std::byte> compress(std::span<const std::byte> in);
std::optional<std::vector<std::byte>> expand(std::span<const std::byte> in, std::size_t size);

}  // namespace opensal::stream

module :private;

namespace opensal::stream {

namespace provider = openhal::provider;
namespace wire = openhal::wire;

std::expected<std::uint64_t, std::string> content_of(const surface::Message& message) {
    const auto picture = [](std::uint32_t memory, std::uint64_t width, std::uint64_t height) { return memory ? width * height * 4 : 0; };
    const auto bytes = std::visit([&]<class M>(const M& m) -> std::optional<std::uint64_t> {
        if constexpr (std::same_as<M, provider::Memory> || std::same_as<M, provider::Forget> || std::same_as<M, surface::Files> || std::same_as<M, surface::Reader>) return std::nullopt;
        else if constexpr (std::same_as<M, surface::Frame>) {
            if (m.width > 16384 || m.height > 16384 || m.changed.size() % 4 != 0) return std::nullopt;
            if (m.changed.empty()) return std::uint64_t{m.width} * m.height * 4;
            std::uint64_t all = 0;
            for (std::size_t i = 0; i < m.changed.size(); i += 4) {
                const std::uint64_t x = m.changed[i], y = m.changed[i + 1], w = m.changed[i + 2], h = m.changed[i + 3];
                if (x + w > m.width || y + h > m.height) return std::nullopt;
                all += w * h * 4;
            }
            return all;
        } else if constexpr (std::same_as<M, surface::Icon>) return picture(m.memory, m.side, m.side);
        else if constexpr (std::same_as<M, surface::Cursor> || std::same_as<M, surface::Drag>) return picture(m.memory, m.width, m.height);
        else if constexpr (std::same_as<M, surface::Give>) return m.there ? m.bytes : 0;
        else if constexpr (std::same_as<M, surface::File>) return m.bytes;
        else return 0;
    }, message);
    if (!bytes) return std::unexpected(std::format("a stream does not carry this message {}", wire::number_of(message)));
    if (*bytes > kMostContent) return std::unexpected("more than a stream carries at once");
    return *bytes;
}

std::optional<std::vector<std::byte>> pack(const Carried& c) {
    const auto size = content_of(c.message);
    if (!size || *size != c.content.size()) return std::nullopt;
    const auto message = surface::encode(c.message);
    wire::Writer out;
    out.put(static_cast<std::uint32_t>(message.size()));
    out.out.insert(out.out.end(), message.begin(), message.end());
    if (*size == 0) return std::move(out.out);
    const auto packed = compress(c.content);
    const bool shorter = packed.size() < c.content.size();
    const std::span<const std::byte> goes = shorter ? std::span(packed) : std::span(c.content);
    out.put(static_cast<std::uint32_t>(goes.size()));
    out.out.insert(out.out.end(), goes.begin(), goes.end());
    return std::move(out.out);
}

std::expected<std::optional<Carried>, std::string> Reader::next() {
    const auto there = std::span<const std::byte>(come_).subspan(taken_);
    const auto number = [&](std::size_t at) { return static_cast<std::uint32_t>(wire::Reader{there.subspan(at)}.number(4)); };
    if (there.size() < 4) return std::nullopt;
    const std::size_t length = number(0);
    if (length > wire::kMaxMessage) return std::unexpected("a message longer than one is");
    if (there.size() < 4 + length) return std::nullopt;
    auto message = surface::decode(there.subspan(4, length));
    if (!message) return std::unexpected(message.error());
    const auto size = content_of(*message);
    if (!size) return std::unexpected(size.error());
    Carried     c{*std::move(message), {}};
    std::size_t end = 4 + length;
    if (*size > 0) {
        if (there.size() < end + 4) return std::nullopt;
        const std::size_t goes = number(end);
        if (goes > *size) return std::unexpected("more follows a message than belongs to it");
        if (there.size() < end + 4 + goes) return std::nullopt;
        const auto bytes = there.subspan(end + 4, goes);
        if (goes == *size) c.content.assign(bytes.begin(), bytes.end());
        else if (auto whole = expand(bytes, static_cast<std::size_t>(*size))) c.content = *std::move(whole);
        else return std::unexpected("what follows a message is not what it says");
        end += 4 + goes;
    }
    taken_ += end;
    if (taken_ == come_.size() || taken_ > 1u << 20) come_.erase(come_.begin(), come_.begin() + static_cast<std::ptrdiff_t>(taken_)), taken_ = 0;
    return c;
}

// ── LZ4 ─────────────────────────────────────────────────────────────

namespace {
constexpr std::size_t kLeastMatch = 4, kLastLiterals = 5, kMatchesEnd = 12, kFarthest = 0xffff;
constexpr int         kHashBits = 14;

void put_length(std::vector<std::byte>& out, std::size_t n) {
    for (; n >= 255; n -= 255) out.push_back(std::byte{255});
    out.push_back(static_cast<std::byte>(n));
}
}  // namespace

// A greedy one: where the last four bytes with the same hash were is all it remembers, which suffices for a picture's runs.
std::vector<std::byte> compress(std::span<const std::byte> in) {
    const auto four = [&](std::size_t at) {
        std::uint32_t v;
        std::memcpy(&v, in.data() + at, 4);
        return v;
    };
    std::vector<std::byte> out;
    out.reserve(in.size() / 2 + 16);
    std::vector<std::uint32_t> last(std::size_t{1} << kHashBits, 0);
    std::size_t                 begun = 0;
    const auto put = [&](std::size_t literals_end, std::size_t match, std::size_t back) {
        const std::size_t literals = literals_end - begun, more = match ? match - kLeastMatch : 0;
        out.push_back(static_cast<std::byte>(std::min<std::size_t>(literals, 15) << 4 | std::min<std::size_t>(more, 15)));
        if (literals >= 15) put_length(out, literals - 15);
        const auto from = in.subspan(begun, literals);
        out.insert(out.end(), from.begin(), from.end());
        if (!match) return;
        out.push_back(static_cast<std::byte>(back)), out.push_back(static_cast<std::byte>(back >> 8));
        if (more >= 15) put_length(out, more - 15);
    };
    if (in.size() > kMatchesEnd)
        for (std::size_t i = 0; i < in.size() - kMatchesEnd;) {
            auto&             slot = last[(four(i) * 2654435761u) >> (32 - kHashBits)];
            const std::size_t there = std::exchange(slot, static_cast<std::uint32_t>(i));
            if (there >= i || i - there > kFarthest || four(there) != four(i)) {
                ++i;
                continue;
            }
            std::size_t length = kLeastMatch;
            while (length < in.size() - kLastLiterals - i && in[there + length] == in[i + length]) ++length;
            put(i, length, i - there);
            begun = i += length;
        }
    put(in.size(), 0, 0);
    return out;
}

std::optional<std::vector<std::byte>> expand(std::span<const std::byte> in, std::size_t size) {
    std::vector<std::byte> out;
    out.reserve(size);
    std::size_t at = 0;
    const auto  length = [&](std::size_t n) -> std::optional<std::size_t> {
        for (bool more = n == 15; more;) {
            if (at == in.size()) return std::nullopt;
            const auto b = std::to_integer<std::size_t>(in[at++]);
            n += b;
            more = b == 255;
        }
        return n;
    };
    while (at < in.size()) {
        const auto token = std::to_integer<std::size_t>(in[at++]);
        const auto literals = length(token >> 4);
        if (!literals || *literals > in.size() - at || *literals > size - out.size()) return std::nullopt;
        const auto from = in.subspan(at, *literals);
        out.insert(out.end(), from.begin(), from.end());
        at += *literals;
        if (at == in.size()) break;    // the last sequence has no match
        if (in.size() - at < 2) return std::nullopt;
        const auto back = std::to_integer<std::size_t>(in[at]) | std::to_integer<std::size_t>(in[at + 1]) << 8;
        at += 2;
        const auto match = length(token & 15);
        if (!match || back == 0 || back > out.size() || *match + kLeastMatch > size - out.size()) return std::nullopt;
        // One after another: a match may reach into what it makes.
        for (std::size_t i = 0; i < *match + kLeastMatch; ++i) out.push_back(out[out.size() - back]);
    }
    if (out.size() != size) return std::nullopt;
    return out;
}

}  // namespace opensal::stream
