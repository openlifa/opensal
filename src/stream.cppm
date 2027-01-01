// opensal.stream: the same conversation where the two sides share no memory and pass no handles (SPEC.md §10): over a network, or a
// machine's channel. What a message would have in memory or in a file comes after it, compressed where that is shorter.
export module opensal.stream;

import std;
export import openhal.stream;
export import opensal.surface;

export namespace opensal::stream {

// A message, and what belongs to it: a picture's rows without gaps, of a frame those of each changed rectangle in turn; what is given.
struct Carried {
    surface::Message       message;
    std::vector<std::byte> content;
};

inline constexpr std::uint64_t kMostContent = openhal::stream::kMostContent;
// How many bytes belong to a message; the error says why a stream does not carry it. The second is of one as it is written, for whoever
// carries messages without reading them (openhal.stream).
std::expected<std::uint64_t, std::string> content_of(const surface::Message& message);
std::expected<std::uint64_t, std::string> measure(std::span<const std::byte> message);

// As it goes. The content is as long as `content_of` says; nothing where it is not, or a stream carries no such message.
std::optional<std::vector<std::byte>> pack(const Carried& carried);

// What comes, in whatever pieces.
class Reader {
public:
    void feed(std::span<const std::byte> bytes) { reads_.feed(bytes); }
    // The next that is whole; nothing while there is none. An error ends the conversation.
    std::expected<std::optional<Carried>, std::string> next();

private:
    openhal::stream::Reader reads_ { measure };
};

using openhal::stream::compress, openhal::stream::expand;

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
            const auto size = openhal::stream::picture(m.width, m.height, m.changed);
            return size ? std::optional{*size} : std::nullopt;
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

std::expected<std::uint64_t, std::string> measure(std::span<const std::byte> message) { return surface::decode(message).and_then(content_of); }

std::optional<std::vector<std::byte>> pack(const Carried& c) { return openhal::stream::pack({surface::encode(c.message), c.content}, measure); }

std::expected<std::optional<Carried>, std::string> Reader::next() {
    auto one = reads_.next();
    if (!one) return std::unexpected(one.error());
    if (!*one) return std::nullopt;
    return surface::decode((*one)->message).transform([&](surface::Message message) { return std::optional{Carried{std::move(message), std::move((*one)->content)}}; });
}

}  // namespace opensal::stream
