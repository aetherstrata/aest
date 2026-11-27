/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Color.cppm
 * @brief Partition `aest.colors:color`: color types, their shared base and
 *        the ColorType concept.
 */
export module aest.colors:color;

import std;

namespace aest::colors
{
/** @brief Maximum value for an 8-bit color channel. */
inline constexpr std::uint8_t BYTE_MAX = 255;

/**
 * @brief Clamp a floating-point value to the 0-1 range.
 * @param[in] value The value to clamp
 * @return The clamped value
 */
constexpr float clamp(const float value)
{
    return std::clamp(value, 0.F, 1.F);
}

/**
 * @brief Clamp a floating-point value to be non-negative, leaving it unbounded above.
 * @param[in] value The value to clamp
 * @return The value, or 0 when it is negative
 */
constexpr float non_negative(const float value)
{
    return std::max(value, 0.F);
}

/**
 * @brief Convert an 8-bit color channel value to a float in the 0-1 range.
 * @param[in] value The 8-bit color channel value
 * @return The corresponding float value in the 0-1 range
 */
constexpr float to_float(const std::uint8_t value)
{
    return static_cast<float>(value) / BYTE_MAX;
}

/**
 * @brief Convert a float in the 0-1 range to a 8-bit color channel value.
 * @param[in] value The color value in the 0-1 range.
 * @return The nearest 8-bit representation.
 */
constexpr std::uint8_t to_byte(const float value)
{
    return static_cast<std::uint8_t>(value * BYTE_MAX + 0.5F);
}

/**
 * @brief Extract one byte of a 32-bit word.
 * @param[in] word The word to read
 * @param[in] index Position of the byte, 0 being the least significant
 * @return The byte at @p index.
 */
constexpr std::uint8_t byte_at(const std::uint32_t word, const std::uint32_t index)
{
    return static_cast<std::uint8_t>(word >> index * 8);
}

/**
 * @brief Pack four bytes into a 32-bit word, most significant first.
 * @param[in] byte3 The most significant byte
 * @param[in] byte2 The second byte
 * @param[in] byte1 The third byte
 * @param[in] byte0 The least significant byte
 * @return The word with @p byte3 in the top byte and @p byte0 in the bottom one.
 */
constexpr std::uint32_t pack(const std::uint8_t byte3,
                             const std::uint8_t byte2,
                             const std::uint8_t byte1,
                             const std::uint8_t byte0)
{
    return std::uint32_t{byte3} << 24 | std::uint32_t{byte2} << 16 | std::uint32_t{byte1} << 8
         | byte0;
}

/**
 * @brief Concatenate names into a character array, for a color space name
 *        built at compile time.
 * @tparam Size The total length of @p parts
 * @param[in] parts The names to join, in order
 * @return The characters of @p parts, without a terminator.
 */
template <std::size_t Size>
constexpr std::array<char, Size> join_names(const std::initializer_list<std::string_view> parts)
{
    std::array<char, Size> chars{};
    auto out = chars.begin();
    for (const std::string_view part : parts)
        out = std::ranges::copy(part, out).out;
    return chars;
}

/** @brief Degrees in a radian. */
constexpr double DEGREES_PER_RADIAN = 180.0 / std::numbers::pi;

/**
 * @brief Wrap a hue angle to the [0, 360) range.
 * @param[in] hue The hue in degrees, any finite value whose whole turns fit a
 *            std::int64_t.
 * @return The equivalent hue in the [0, 360) range.
 */
constexpr float wrap_hue(const float hue)
{
    // Degrees in a full turn of the hue circle
    constexpr double fullTurn = 360.;

    // std::fmod is not constexpr on every supported compiler yet. The quotient is truncated in
    // double, where it cannot round up to the next whole turn, and the subtraction is exact
    const auto turns = static_cast<std::int64_t>(hue / fullTurn);
    auto wrapped     = static_cast<float>(hue - static_cast<double>(turns) * fullTurn);

    // The remainder keeps the sign of hue, and a tiny negative one + 360 rounds to 360
    if (wrapped < 0)
        wrapped += static_cast<float>(fullTurn);

    return wrapped == fullTurn ? 0.F : wrapped;
}

/**
 * @brief Base class for color representations: N channels and alpha.
 *
 * The channels are stored in order, as the derived space names them, and
 * read-only from outside: each space clamps or wraps them in its
 * constructor, and alpha always stays in the 0-1 range.
 *
 * @tparam Derived The derived color class
 * @tparam N The number of channels, alpha excluded: 3 for every space today,
 *           1 for a grayscale one, 4 for CMYK
 */
export template <typename Derived, std::size_t N = 3>
    requires(N >= 1)
struct ColorBase
{
    /// Lets the derived color reach the private constructor and channels.
    friend Derived;

    /** @brief The number of channels, alpha excluded. */
    static constexpr std::size_t CHANNELS = N;

private:
    float _a;                       ///< Alpha channel value in the 0-1 range.
    std::array<float, N> _channels; ///< The channel values, in order

    /**
     * @brief Construct a color from raw channel values.
     * @tparam Channels The channel types, all `float`
     * @param[in] alpha Alpha channel value, clamped to the 0-1 range
     * @param[in] channels The N channel values, in order, stored as is
     */
    template <std::same_as<float>... Channels>
        requires(sizeof...(Channels) == N)
    explicit constexpr ColorBase(const float alpha, const Channels... channels)
        : _a(clamp(alpha))
        , _channels{channels...}
    {}

public:
    /// @name Observers
    /// @{
    /**
     * @brief Get the alpha channel value in the 0-1 range.
     * @return The alpha channel value
     */
    [[nodiscard]] constexpr float alpha() const noexcept { return _a; }

    /**
     * @brief Get a channel value by its compile-time index.
     * @tparam I The index of the channel, from 0
     * @return The channel value
     * @note There are no guarantees on the value range.
     *       Refer to the derived class for more information.
     */
    template <std::size_t I>
        requires(I < N)
    [[nodiscard]] constexpr float ch() const noexcept
    {
        return std::get<I>(_channels);
    }

    /**
     * @brief Get the channel values, in order, alpha excluded.
     * @return The N channels, which the derived color is constructible from
     *         together with an alpha: `Derived{color.channels(), alpha}`
     */
    [[nodiscard]] constexpr const std::array<float, N>& channels() const noexcept
    {
        return _channels;
    }

    /**
     * @brief Get the first channel value
     * @return The first channel value
     * @note There are no guarantees on the value range.
     *       Refer to the derived class for more information.
     */
    [[nodiscard]] constexpr float ch1() const noexcept { return ch<0>(); }

    /**
     * @brief Get the second channel value
     * @return The second channel value
     * @note There are no guarantees on the value range.
     *       Refer to the derived class for more information.
     */
    [[nodiscard]] constexpr float ch2() const noexcept
        requires(N >= 2)
    {
        return ch<1>();
    }

    /**
     * @brief Get the third channel value
     * @return The third channel value
     * @note There are no guarantees on the value range.
     *       Refer to the derived class for more information.
     */
    [[nodiscard]] constexpr float ch3() const noexcept
        requires(N >= 3)
    {
        return ch<2>();
    }

    /// @}
    /// @name Modifiers
    /// @{
    /**
     * @brief Returns a new color with the same channels and the specified alpha value.
     * @param[in] alpha The new alpha value for the returned color, in the 0-1 range.
     * @return a new color with the desired opacity.
     */
    [[nodiscard]] constexpr Derived opacity(const float alpha) const
    {
        return Derived{_channels, alpha};
    }

    /// @}
    /// @name Identity operators
    /// @{
    /**
     * @brief Compare two colors of same type by checking each channel for equality.
     * @param[in] color1 First color
     * @param[in] color2 Second color
     * @return <c>true</c> if all channels have the same value, <c>false</c> otherwise.
     */
    friend constexpr bool operator==(const Derived color1, const Derived color2)
    {
        return color1._channels == color2._channels && color1._a == color2._a;
    }

    ///@}
};

/**
 * @brief Mixin adding channel-wise arithmetic operators to a color type.
 *
 * Inherit it only in color spaces where adding and multiplying channel values
 * is meaningful, such as LinSRGB. Every operator combines both operands on
 * all four channels, alpha included: two half-transparent colors add up to an
 * opaque one, and `a - a` is fully transparent. The results are built through
 * the derived type's `(ch1, ch2, ch3, alpha)` constructor, so they are clamped
 * like any other value of that type: LinSRGB channels stop at 0 but not at 1,
 * and alpha stays in the 0-1 range.
 *
 * The scalar operators are the exception: `color * s` and `color / s` scale
 * the light, the three color channels, and keep alpha, as exposure or a
 * light's intensity would.
 *
 * @tparam Derived The derived color class
 */
export template <typename Derived>
struct ColorArithmetic
{
    ///@name Arithmetic operators
    ///@{
    /**
     * @brief Adds two colors together, channel by channel.
     * @param[in] lhs The left-hand color.
     * @param[in] rhs The right-hand color.
     * @return A new Color containing the component-wise sum.
     */
    friend constexpr Derived operator+(const Derived& lhs, const Derived& rhs) noexcept
    {
        return Derived{lhs.ch1() + rhs.ch1(), lhs.ch2() + rhs.ch2(), lhs.ch3() + rhs.ch3(),
                       lhs.alpha() + rhs.alpha()};
    }

    /**
     * @brief Subtracts a color from another, channel by channel.
     * @param[in] lhs The color to subtract from.
     * @param[in] rhs The color to subtract.
     * @return A new Color containing the component-wise difference.
     */
    friend constexpr Derived operator-(const Derived& lhs, const Derived& rhs) noexcept
    {
        return Derived{lhs.ch1() - rhs.ch1(), lhs.ch2() - rhs.ch2(), lhs.ch3() - rhs.ch3(),
                       lhs.alpha() - rhs.alpha()};
    }

    /**
     * @brief Multiplies two colors, channel by channel.
     * @param[in] lhs The left-hand color.
     * @param[in] rhs The right-hand color.
     * @return A new Color containing the component-wise product.
     */
    friend constexpr Derived operator*(const Derived& lhs, const Derived& rhs) noexcept
    {
        return Derived{lhs.ch1() * rhs.ch1(), lhs.ch2() * rhs.ch2(), lhs.ch3() * rhs.ch3(),
                       lhs.alpha() * rhs.alpha()};
    }

    /**
     * @brief Adds another color to this color in place.
     * @param[in] other The color to add.
     * @return Reference to this color after modification.
     */
    constexpr Derived& operator+=(const Derived& other) noexcept { return self() = self() + other; }

    /**
     * @brief Subtracts another color from this color in place.
     * @param[in] other The color to subtract.
     * @return Reference to this color after modification.
     */
    constexpr Derived& operator-=(const Derived& other) noexcept { return self() = self() - other; }

    /**
     * @brief Multiplies this color by another color in place.
     * @param[in] other The color to multiply by.
     * @return Reference to this color after modification.
     */
    constexpr Derived& operator*=(const Derived& other) noexcept { return self() = self() * other; }
    ///@}

    ///@name Scalar operators
    ///@{
    /**
     * @brief Scales the color channels of a color, keeping its alpha.
     * @param[in] color The color to scale.
     * @param[in] scalar The factor applied to each color channel.
     * @return A new Color with the scaled channels and the alpha of @p color.
     * @pre @p scalar is finite.
     */
    friend constexpr Derived operator*(const Derived& color, const float scalar) noexcept
    {
        return Derived{color.ch1() * scalar, color.ch2() * scalar, color.ch3() * scalar,
                       color.alpha()};
    }

    /**
     * @brief Scales the color channels of a color, keeping its alpha.
     * @param[in] scalar The factor applied to each color channel.
     * @param[in] color The color to scale.
     * @return A new Color with the scaled channels and the alpha of @p color.
     * @pre @p scalar is finite.
     */
    friend constexpr Derived operator*(const float scalar, const Derived& color) noexcept
    {
        return color * scalar;
    }

    /**
     * @brief Divides the color channels of a color, keeping its alpha.
     * @param[in] color The color to divide.
     * @param[in] scalar The divisor of each color channel.
     * @return A new Color with the divided channels and the alpha of @p color.
     * @pre @p scalar is finite and not 0.
     */
    friend constexpr Derived operator/(const Derived& color, const float scalar) noexcept
    {
        return Derived{color.ch1() / scalar, color.ch2() / scalar, color.ch3() / scalar,
                       color.alpha()};
    }

    /**
     * @brief Scales the color channels of this color in place, keeping its alpha.
     * @param[in] scalar The factor applied to each color channel.
     * @return Reference to this color after modification.
     * @pre @p scalar is finite.
     */
    constexpr Derived& operator*=(const float scalar) noexcept { return self() = self() * scalar; }

    /**
     * @brief Divides the color channels of this color in place, keeping its alpha.
     * @param[in] scalar The divisor of each color channel.
     * @return Reference to this color after modification.
     * @pre @p scalar is finite and not 0.
     */
    constexpr Derived& operator/=(const float scalar) noexcept { return self() = self() / scalar; }
    ///@}

private:
    /**
     * @brief Access this object as the derived color type.
     * @return Reference to the derived color.
     */
    constexpr Derived& self() noexcept { return *static_cast<Derived*>(this); }
};

/**
 * @brief A color in the CIE 1931 XYZ color space, relative to the D65 white
 * point.
 *
 * XYZ describes any color the eye can see, independently of a display's
 * primaries, and links the RGB gamuts: it is the root of the conversion tree.
 * Y is the relative luminance, so the white of LinSRGB is
 * `(0.9505, 1, 1.0891)`. Channels are not clamped: XYZ itself has no bounds,
 * and colors outside a gamut clip only when converted to it. Like LinSRGB, it
 * is linear in light, so it has the arithmetic operators.
 * @see @ref colors_ref_spaces "CIE 015:2018"
 */
export class XYZ final : public ColorBase<XYZ>, public ColorArithmetic<XYZ>
{
public:
    /** @brief Color space name, used by the std::formatter specialization. */
    static constexpr std::string_view TYPE = "XYZ";

    /** @brief Default constructor initializes the color to opaque black (0, 0, 0, 1). */
    constexpr XYZ()
        : ColorBase(1.0F, 0.0F, 0.0F, 0.0F)
    {}

    /**
     * @brief Construct a color from XYZ tristimulus values and alpha.
     * @param[in] x X tristimulus value, stored as is
     * @param[in] y Y tristimulus value, the relative luminance, stored as is
     * @param[in] z Z tristimulus value, stored as is
     * @param[in] a Alpha channel value (default 1.0)
     * @pre Every channel is finite: NaN and infinities are undefined behavior.
     */
    constexpr XYZ(const float x, const float y, const float z, const float a = 1.0F)
        : ColorBase(a, x, y, z)
    {}

    /**
     * @brief Construct a color from its channels in order, then alpha, as
     *        channels() and alpha() read them back.
     * @param[in] channels The X, Y and Z tristimulus values, as the channel constructor takes them
     * @param[in] a Alpha channel value (default 1.0)
     * @pre Every channel is finite: NaN and infinities are undefined behavior.
     */
    explicit constexpr XYZ(const std::array<float, 3> channels, const float a = 1.0F)
        : XYZ(std::get<0>(channels), std::get<1>(channels), std::get<2>(channels), a)
    {}

    ///@name Color Channels
    ///@{
    /**
     * @brief Get the X tristimulus value.
     * @return The X value
     */
    [[nodiscard]] constexpr float x() const noexcept { return ch1(); }

    /**
     * @brief Get the Y tristimulus value, the relative luminance.
     * @return The Y value
     */
    [[nodiscard]] constexpr float y() const noexcept { return ch2(); }

    /**
     * @brief Get the Z tristimulus value.
     * @return The Z value
     */
    [[nodiscard]] constexpr float z() const noexcept { return ch3(); }
    ///@}
};

/**
 * @brief Whether @p T reads each channel through `ch<I>()`.
 * @tparam T The type to check
 * @tparam I The channel indices, 0 to `T::CHANNELS - 1`
 * @return `true` if every channel reads as a `float`.
 */
template <typename T, std::size_t... I>
consteval bool has_channels(std::index_sequence<I...> /*indices*/)
{
    return (requires(const T& color) {
        { color.template ch<I>() } -> std::same_as<float>;
    } && ...);
}

/**
 * @brief Concept to check if a type is a color
 * @tparam T the type to check
 *
 * A type satisfies the ColorType concept if it has the following members,
 * as aest::colors::ColorBase gives them:
 * - a static CHANNELS, the number of channels, alpha excluded, at least 1
 * - float ch<I>() const for each channel index I below CHANNELS
 * - channels() const, the CHANNELS channel values in order, alpha
 *   excluded, as a range of float
 * - float alpha() const
 * - a static TYPE convertible to std::string_view
 * - a constructor taking a `std::array<float, CHANNELS>` of the channels,
 *   then alpha, used by the operations to build results
 * - a constructor taking what channels() returns, then alpha, so that
 *   `T{color.channels(), color.alpha()}` copies a color
 */
export template <typename T>
concept ColorType =
    requires(const T& color) {
        { T::CHANNELS } -> std::convertible_to<std::size_t>;
        { color.alpha() } -> std::same_as<float>;
        { color.channels() } -> std::ranges::sized_range;
        requires std::same_as<std::ranges::range_value_t<decltype(color.channels())>, float>;
        requires std::constructible_from<T, decltype(color.channels()), float>;
        { T::TYPE } -> std::convertible_to<std::string_view>;
    } && T::CHANNELS >= 1 && has_channels<T>(std::make_index_sequence<T::CHANNELS>{})
    && std::constructible_from<T, std::array<float, T::CHANNELS>, float>;
} // namespace aest::colors
