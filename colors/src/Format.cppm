/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Format.cppm
 * @brief Partition `aest.colors:format`: the std::formatter specialization
 *        and the stream output operator for every ColorType.
 */
export module aest.colors:format;

import std;
import :color;

/**
 * @brief Formats a color as `TYPE(channels..., alpha)`, every channel in
 *        order, then alpha: `SRGB(1, 0.5, 0, 1)`.
 *
 * The format spec is a floating-point spec applied to every channel, so
 * `{:.1f}` prints one decimal each; an empty spec prints each channel as
 * `{}` prints a float, in the shortest form that reads back the same value.
 * @tparam Color The color type to format
 */
template <aest::colors::ColorType Color>
struct std::formatter<Color>
{
    /**
     * @brief Parse the spec that every channel is formatted with.
     * @param[in,out] ctx The parse context, positioned at the spec
     * @return The iterator past the parsed spec.
     */
    constexpr auto parse(std::format_parse_context& ctx) { return _channel.parse(ctx); }

    /**
     * @brief Write the formatted color to the output of @p ctx.
     * @param[in] color The color to format
     * @param[in,out] ctx The format context to write to
     * @return The output iterator past the written characters.
     */
    auto format(const Color& color, std::format_context& ctx) const
    {
        ctx.advance_to(std::format_to(ctx.out(), "{}(", Color::TYPE));
        for (const float value : color.channels())
        {
            ctx.advance_to(_channel.format(value, ctx));
            ctx.advance_to(std::ranges::copy(std::string_view{", "}, ctx.out()).out);
        }
        auto out = _channel.format(color.alpha(), ctx);
        *out++   = ')';
        return out;
    }

private:
    std::formatter<float> _channel; ///< Formatter for each channel, set by the spec
};

export namespace aest::colors
{
/**
 * @brief Writes a color to a stream as `TYPE(channels..., alpha)`, each
 *        channel as the stream writes a float: `SRGB(1, 0.5, 0, 1)`.
 *
 * The channels follow the number format of the stream: its precision,
 * `std::fixed`, `std::scientific` and the other float flags,
 * `std::showpos`, `std::uppercase` and its locale. `std::setw`, the fill and
 * the alignment apply once, to the whole text.
 *
 * @tparam Color The color type to write
 * @param[in,out] stream The stream to write to
 * @param[in] color The color to write
 * @return @p stream.
 */
template <ColorType Color>
std::ostream& operator<<(std::ostream& stream, const Color& color)
{
    std::ostringstream text;
    text.copyfmt(stream);
    text.width(0);
    text << Color::TYPE << '(';
    for (const float value : color.channels())
        text << value << ", ";
    text << color.alpha() << ')';
    return stream << std::move(text).str();
}
} // namespace aest::colors
