/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Format.cppm
 * @brief Partition `aest.colors:format`: the std::formatter specialization
 *        for every ColorType.
 */
export module aest.colors:format;

import std;
import :color;

/**
 * @brief Formats a color as `TYPE(channels..., alpha)`, every channel in
 *        order, then alpha: `SRGB(1.000, 0.500, 0.000, 1.000)`.
 *
 * The format spec is a floating-point spec applied to every channel, so
 * `{:.1f}` prints one decimal each; an empty spec prints three decimals.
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
    constexpr auto parse(std::format_parse_context& ctx)
    {
        _useDefault = ctx.begin() == ctx.end() || *ctx.begin() == '}';
        return _useDefault ? ctx.begin() : _channel.parse(ctx);
    }

    /**
     * @brief Write the formatted color to the output of @p ctx.
     * @param[in] color The color to format
     * @param[in,out] ctx The format context to write to
     * @return The output iterator past the written characters.
     */
    auto format(const Color& color, std::format_context& ctx) const
    {
        auto out = std::format_to(ctx.out(), "{}(", Color::TYPE);
        for (const float value : color.channels())
        {
            out = write(value, ctx, out);
            out = std::ranges::copy(std::string_view{", "}, out).out;
        }
        out    = write(color.alpha(), ctx, out);
        *out++ = ')';
        return out;
    }

private:
    /**
     * @brief Write one channel value with the parsed spec.
     * @param[in] value The channel value
     * @param[in,out] ctx The format context to write to
     * @param[in] out Where to write, in the output of @p ctx
     * @return The output iterator past the written characters.
     */
    auto write(const float value, std::format_context& ctx, std::format_context::iterator out) const
    {
        if (_useDefault)
            return std::format_to(out, "{:.3f}", value);
        ctx.advance_to(out);
        return _channel.format(value, ctx);
    }

    std::formatter<float> _channel; ///< Formatter for each channel, set by a non-empty spec
    bool _useDefault = true;        ///< Whether the spec was empty, printing three decimals
};
