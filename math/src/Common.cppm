/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Common.cppm
 * @brief Partition `aest.math:common`: the GLSL common functions, such as
 *        abs(), clamp(), lerp() and floor().
 *
 * The functions that `<cmath>`, `<algorithm>` or `<numeric>` has under the
 * same name, abs(), floor(), min(), clamp(), lerp() and the others, take
 * vectors only. sign(), fract(), mod(), step(), smoothstep(), round_even(),
 * the `bool` mix() and the bit casts take scalars and vectors.
 */
export module aest.math:common;

import std;
import :vector;
import :vector_like;

// Internal to the module: what the common, epsilon and relational functions
// accept, after GLSL's genType, and the vector-only arguments of the others.
namespace aest::math
{
/**
 * @brief The types behind a scalar argument of the GLSL functions: the
 *        scalar is its own element type and result type.
 * @tparam G The scalar type
 */
template <typename G>
struct GenTraits
{
    /** @brief The element type. */
    using Element = G;

    /**
     * @brief The result type with element type @p U: @p U itself.
     * @tparam U The element type of the result
     */
    template <typename U>
    using Rebind = U;
};

/**
 * @brief The types behind a vector-like argument of the functions: its
 *        element type, and a result that is an aest::math::Vector of its size.
 * @tparam G The vector-like type
 */
template <VectorLike G>
struct GenTraits<G>
{
    /** @brief The element type. */
    using Element = ValueTypeOf<G>;

    /**
     * @brief The result type with element type @p U.
     * @tparam U The element type of the result
     */
    template <typename U>
    using Rebind = Vector<U, SIZE_OF<G>>;
};

/**
 * @brief The element type of a scalar or vector-like type: `float` for both
 *        `float` and `Vec3<float>`.
 * @tparam G The type, ignoring references and cv-qualifiers
 */
template <typename G>
using ElementTypeOf = typename GenTraits<std::remove_cvref_t<G>>::Element;

/**
 * @brief The plain type a function on @p G returns: the scalar for scalars,
 *        the aest::math::Vector of the same size for vector-like types.
 * @tparam G The scalar or vector-like type
 * @tparam U The element type of the result, by default the one of @p G
 */
template <typename G, typename U = ElementTypeOf<G>>
using GenTypeOf = typename GenTraits<std::remove_cvref_t<G>>::template Rebind<U>;

/**
 * @brief GLSL's genType: a scalar or a vector-like type, which the GLSL
 *        functions take alike and apply component by component.
 * @tparam G The type to check, ignoring references and cv-qualifiers
 */
template <typename G>
concept GenType = std::is_arithmetic_v<std::remove_cvref_t<G>> || VectorLike<G>;

/**
 * @brief A GenType of floating-point elements, GLSL genFType.
 * @tparam G The type to check
 */
template <typename G>
concept GenFloat = GenType<G> && std::floating_point<ElementTypeOf<G>>;

/**
 * @brief A GenType of integer or floating-point elements, not `bool`.
 * @tparam G The type to check
 */
template <typename G>
concept GenArithmetic = GenType<G> && Arithmetic<ElementTypeOf<G>>;

/**
 * @brief A GenType of integer elements, not `bool`, GLSL genIType and
 *        genUType together.
 * @tparam G The type to check
 */
template <typename G>
concept GenInteger = GenType<G> && Integer<ElementTypeOf<G>>;

/**
 * @brief A GenType of unsigned integer elements, GLSL genUType.
 * @tparam G The type to check
 */
template <typename G>
concept GenUnsigned = GenInteger<G> && std::unsigned_integral<ElementTypeOf<G>>;

/**
 * @brief A GenType of `bool` elements, GLSL genBType.
 * @tparam G The type to check
 */
template <typename G>
concept GenBool = GenType<G> && std::same_as<ElementTypeOf<G>, bool>;

/**
 * @brief An operand of the same type as @p G: a scalar of the same type, or
 *        a vector-like value of the same element type and size.
 * @tparam A The operand type
 * @tparam G The type of the main argument
 */
template <typename A, typename G>
concept SameGenType =
    (VectorLike<G> && SameShape<A, G>)
    || (!VectorLike<G> && std::same_as<std::remove_cvref_t<A>, std::remove_cvref_t<G>>);

/**
 * @brief An operand that combines with @p G component by component: one of
 *        the same type, or for a vector @p G also a scalar, which applies to
 *        every component (`clamp(v, 0, 1)`). `bool` is no such scalar.
 * @tparam A The operand type
 * @tparam G The type of the main argument
 */
template <typename A, typename G>
concept OperandOf =
    SameGenType<A, G>
    || (VectorLike<G> && std::is_arithmetic_v<std::remove_cvref_t<A>>
        && !std::same_as<std::remove_cvref_t<A>, bool> && std::convertible_to<A, ElementTypeOf<G>>);

/**
 * @brief A vector-like type of floating-point elements: what the
 *        exponential, trigonometric and floating-point geometric functions
 *        take.
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept FloatVectorLike = VectorLike<V> && std::floating_point<ValueTypeOf<V>>;

/**
 * @brief A vector-like type of integer or floating-point elements, not
 *        `bool`: what dot() and the squared lengths take.
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept ArithmeticVectorLike = VectorLike<V> && Arithmetic<ValueTypeOf<V>>;

/**
 * @brief A vector-like type of unsigned integer elements, not `bool`: what
 *        the vector forms of the `<bit>` functions take, as `<bit>` does.
 * @tparam V The type to check, ignoring references and cv-qualifiers
 */
template <typename V>
concept UnsignedVectorLike =
    VectorLike<V> && Integer<ValueTypeOf<V>> && std::unsigned_integral<ValueTypeOf<V>>;
} // namespace aest::math

export namespace aest::math
{
// Sign and magnitude

/**
 * @brief Absolute value.
 * @tparam V A vector-like type of integer or floating-point elements
 * @param[in] x The value
 * @return @p x without its sign, per component.
 */
template <ArithmeticVectorLike V>
constexpr VectorOf<V> abs(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        if constexpr (std::is_unsigned_v<T>)
            return value;
        else
            return value < T{0} ? static_cast<T>(-value) : value;
    }, x);
}

/**
 * @brief Sign.
 * @tparam G A scalar or vector of integers or floating-point numbers
 * @param[in] x The value
 * @return -1, 0 or 1 as @p x is negative, zero or positive, per component;
 *         0 for NaN.
 */
template <GenArithmetic G>
constexpr GenTypeOf<G> sign(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T value)
    {
        if constexpr (std::is_unsigned_v<T>)
            return static_cast<T>(T{0} < value ? 1 : 0);
        else
            return static_cast<T>(T{0} < value ? 1 : value < T{0} ? -1 : 0);
    }, x);
}

// Rounding

/**
 * @brief Rounds down.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return The largest integer not greater than @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> floor(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::floor(value);
    }, x);
}

/**
 * @brief Rounds towards zero.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return The integer part of @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> trunc(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::trunc(value);
    }, x);
}

/**
 * @brief Rounds to the nearest integer, halves away from zero.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return The integer nearest to @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> round(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::round(value);
    }, x);
}

/**
 * @brief Rounds to the nearest integer, halves to the even one, GLSL
 *        `roundEven`.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return The integer nearest to @p x, per component: 2.5 gives 2, 3.5
 *         gives 4.
 */
template <GenFloat G>
inline GenTypeOf<G> round_even(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T value)
    {
        // Halving and doubling are exact, so a tie lands on an even integer
        const T half = T{1} / T{2};
        return std::fabs(value - std::trunc(value)) == half ? T{2} * std::round(value * half)
                                                            : std::round(value);
    }, x);
}

/**
 * @brief Rounds up.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return The smallest integer not less than @p x, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> ceil(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value)
    {
        return std::ceil(value);
    }, x);
}

/**
 * @brief Fractional part.
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] x The value
 * @return `x - floor(x)`, in [0, 1), per component.
 */
template <GenFloat G>
inline GenTypeOf<G> fract(const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T value)
    {
        return value - std::floor(value);
    }, x);
}

/**
 * @brief Modulo with the sign of the divisor.
 * @tparam G A scalar or vector of floating-point numbers
 * @tparam Y The type of @p y: like @p G, or a scalar for a vector @p G
 * @param[in] x The dividend
 * @param[in] y The divisor
 * @return `x - y * floor(x / y)`, per component.
 */
template <GenFloat G, OperandOf<G> Y>
inline GenTypeOf<G> mod(const G& x, const Y& y)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T value, const T divisor)
    {
        return value - divisor * std::floor(value / divisor);
    }, x, y);
}

/**
 * @brief Splits into integer and fractional parts.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @param[out] whole The integer part of @p x, with its sign
 * @return The fractional part of @p x, with its sign, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> modf(const V& x, VectorOf<V>& whole)
{
    VectorOf<V> fraction;
    for (auto [part, integer, value] : std::views::zip(fraction, whole, x))
        part = std::modf(value, &integer);
    return fraction;
}

// Minimum, maximum and interpolation

/**
 * @brief The smaller value.
 * @tparam V A vector-like type of integer or floating-point elements
 * @tparam Y The type of @p y: like @p V, or a scalar
 * @param[in] x The first value
 * @param[in] y The second value
 * @return `y < x ? y : x`, per component.
 */
template <ArithmeticVectorLike V, OperandOf<V> Y>
constexpr VectorOf<V> min(const V& x, const Y& y)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T lhs, const T rhs)
    {
        return rhs < lhs ? rhs : lhs;
    }, x, y);
}

/**
 * @brief The larger value.
 * @tparam V A vector-like type of integer or floating-point elements
 * @tparam Y The type of @p y: like @p V, or a scalar
 * @param[in] x The first value
 * @param[in] y The second value
 * @return `x < y ? y : x`, per component.
 */
template <ArithmeticVectorLike V, OperandOf<V> Y>
constexpr VectorOf<V> max(const V& x, const Y& y)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T lhs, const T rhs)
    {
        return lhs < rhs ? rhs : lhs;
    }, x, y);
}

/**
 * @brief The smallest of three or more values, GLM `min` of 3 and 4
 *        arguments (GTX extended_min_max); for scalars, `std::min({a, b, c})`.
 * @tparam V A vector-like type of integer or floating-point elements
 * @tparam Y The type of @p y: like @p V, or a scalar
 * @tparam Z The type of @p z: like @p V, or a scalar
 * @tparam Rest The types of @p rest: like @p V, or scalars
 * @param[in] x The first value
 * @param[in] y The second value
 * @param[in] z The third value
 * @param[in] rest The other values
 * @return `min(min(x, y), z, rest...)`, per component.
 */
template <ArithmeticVectorLike V, OperandOf<V> Y, OperandOf<V> Z, OperandOf<V>... Rest>
constexpr VectorOf<V> min(const V& x, const Y& y, const Z& z, const Rest&... rest)
{
    return min(min(x, y), z, rest...);
}

/**
 * @brief The largest of three or more values, GLM `max` of 3 and 4
 *        arguments (GTX extended_min_max); for scalars, `std::max({a, b, c})`.
 * @tparam V A vector-like type of integer or floating-point elements
 * @tparam Y The type of @p y: like @p V, or a scalar
 * @tparam Z The type of @p z: like @p V, or a scalar
 * @tparam Rest The types of @p rest: like @p V, or scalars
 * @param[in] x The first value
 * @param[in] y The second value
 * @param[in] z The third value
 * @param[in] rest The other values
 * @return `max(max(x, y), z, rest...)`, per component.
 */
template <ArithmeticVectorLike V, OperandOf<V> Y, OperandOf<V> Z, OperandOf<V>... Rest>
constexpr VectorOf<V> max(const V& x, const Y& y, const Z& z, const Rest&... rest)
{
    return max(max(x, y), z, rest...);
}

/**
 * @brief Limits to a range.
 * @tparam V A vector-like type of integer or floating-point elements
 * @tparam L The type of @p low: like @p V, or a scalar
 * @tparam H The type of @p high: like @p V, or a scalar
 * @param[in] x The value
 * @param[in] low The lower bound
 * @param[in] high The upper bound, not less than @p low
 * @return `min(max(x, low), high)`, per component.
 */
template <ArithmeticVectorLike V, OperandOf<V> L, OperandOf<V> H>
constexpr VectorOf<V> clamp(const V& x, const L& low, const H& high)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value, const T lower, const T upper)
    {
        const T raised = value < lower ? lower : value;
        return upper < raised ? upper : raised;
    }, x, low, high);
}

/**
 * @brief Linear interpolation, `std::lerp` per component, GLSL `mix`.
 *
 * It gives @p a exactly at 0 and @p b exactly at 1, and extrapolates past
 * them.
 *
 * @note Unlike `std::lerp`, the result is not guaranteed to be monotonic
 * in @p t at the last bit: the branches that guarantee it keep the
 * components from vectorizing, at seven times the cost.
 *
 * @tparam V A vector-like type of floating-point elements
 * @tparam B The type of @p b, like @p V
 * @tparam T The type of @p t: like @p V, or a scalar
 * @param[in] a The value at 0
 * @param[in] b The value at 1
 * @param[in] t The position between them
 * @return `a * (1 - t) + b * t`, per component.
 */
template <FloatVectorLike V, SameShape<V> B, OperandOf<V> T>
constexpr VectorOf<V> lerp(const V& a, const B& b, const T& t)
{
    using E = ValueTypeOf<V>;
    return detail::componentwise<E>([](const E from, const E to, const E amount)
    {
        return from * (E{1} - amount) + to * amount;
    }, a, b, t);
}

/**
 * @brief Selects per component, GLSL `mix` with a `bool` selector.
 * @tparam G A scalar or vector of any element type
 * @tparam Y The type of @p y, like @p G
 * @tparam B A `bool` scalar for a scalar @p G, a `bool` vector of the same
 *           size for a vector @p G
 * @param[in] x The value where @p a is false
 * @param[in] y The value where @p a is true
 * @param[in] a The selector
 * @return `a ? y : x`, per component.
 */
template <GenType G, SameGenType<G> Y, GenBool B>
    requires(detail::size_or_zero<G>() == detail::size_or_zero<B>())
constexpr GenTypeOf<G> mix(const G& x, const Y& y, const B& a)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T from, const T to, const bool select)
    {
        return select ? to : from;
    }, x, y, a);
}

/**
 * @brief Step function.
 * @tparam E The type of @p edge: like @p G, or a scalar for a vector @p G
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] edge The edge
 * @param[in] x The value
 * @return 0 where @p x is below @p edge, otherwise 1, per component.
 */
template <typename E, GenFloat G>
    requires OperandOf<E, G>
constexpr GenTypeOf<G> step(const E& edge, const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T threshold, const T value)
    {
        return value < threshold ? T{0} : T{1};
    }, edge, x);
}

/**
 * @brief Smooth Hermite step between two edges.
 * @tparam E0 The type of @p edge0: like @p G, or a scalar for a vector @p G
 * @tparam E1 The type of @p edge1: like @p G, or a scalar for a vector @p G
 * @tparam G A scalar or vector of floating-point numbers
 * @param[in] edge0 The edge where the result is 0
 * @param[in] edge1 The edge where the result is 1, other than @p edge0
 * @param[in] x The value
 * @return `t * t * (3 - 2 * t)` with `t = clamp((x - edge0) / (edge1 - edge0), 0, 1)`,
 *         per component.
 */
template <typename E0, typename E1, GenFloat G>
    requires(OperandOf<E0, G> && OperandOf<E1, G>)
constexpr GenTypeOf<G> smoothstep(const E0& edge0, const E1& edge1, const G& x)
{
    using T = ElementTypeOf<G>;
    return detail::componentwise<T>([](const T from, const T to, const T value)
    {
        const T ratio = (value - from) / (to - from);
        const T t     = ratio < T{0} ? T{0} : (T{1} < ratio ? T{1} : ratio);
        return t * t * (T{3} - T{2} * t);
    }, edge0, edge1, x);
}

// Classification

/**
 * @brief Whether a value is NaN.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return True where @p x is NaN, per component. Compilers flags such as
 *         `-ffast-math` that assume no NaN make it always false.
 */
template <FloatVectorLike V>
constexpr Vector<bool, SIZE_OF<V>> isnan(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<bool>([](const T value)
    {
        return value != value;
    }, x);
}

/**
 * @brief Whether a value is infinite.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @return True where @p x is positive or negative infinity, per component.
 */
template <FloatVectorLike V>
constexpr Vector<bool, SIZE_OF<V>> isinf(const V& x)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<bool>([](const T value)
    {
        constexpr T infinity = std::numeric_limits<T>::infinity();
        return value == infinity || value == -infinity;
    }, x);
}

// Bit casts

/**
 * @brief The bits of a `float` as a signed integer, GLSL `floatBitsToInt`.
 * @tparam G A scalar or vector of `float`
 * @param[in] x The value
 * @return The IEEE 754 encoding of @p x, per component.
 */
template <GenType G>
    requires std::same_as<ElementTypeOf<G>, float>
constexpr GenTypeOf<G, std::int32_t> float_bits_to_int(const G& x)
{
    return detail::componentwise<std::int32_t>([](const float value)
    {
        return std::bit_cast<std::int32_t>(value);
    }, x);
}

/**
 * @brief The bits of a `float` as an unsigned integer, GLSL `floatBitsToUint`.
 * @tparam G A scalar or vector of `float`
 * @param[in] x The value
 * @return The IEEE 754 encoding of @p x, per component.
 */
template <GenType G>
    requires std::same_as<ElementTypeOf<G>, float>
constexpr GenTypeOf<G, std::uint32_t> float_bits_to_uint(const G& x)
{
    return detail::componentwise<std::uint32_t>([](const float value)
    {
        return std::bit_cast<std::uint32_t>(value);
    }, x);
}

/**
 * @brief The `float` with the given bits, GLSL `intBitsToFloat`.
 * @tparam G A scalar or vector of `std::int32_t`
 * @param[in] x The IEEE 754 encoding
 * @return The `float` that @p x encodes, per component.
 */
template <GenType G>
    requires std::same_as<ElementTypeOf<G>, std::int32_t>
constexpr GenTypeOf<G, float> int_bits_to_float(const G& x)
{
    return detail::componentwise<float>([](const std::int32_t value)
    {
        return std::bit_cast<float>(value);
    }, x);
}

/**
 * @brief The `float` with the given bits, GLSL `uintBitsToFloat`.
 * @tparam G A scalar or vector of `std::uint32_t`
 * @param[in] x The IEEE 754 encoding
 * @return The `float` that @p x encodes, per component.
 */
template <GenType G>
    requires std::same_as<ElementTypeOf<G>, std::uint32_t>
constexpr GenTypeOf<G, float> uint_bits_to_float(const G& x)
{
    return detail::componentwise<float>([](const std::uint32_t value)
    {
        return std::bit_cast<float>(value);
    }, x);
}

// Floating-point decomposition

/**
 * @brief Fused multiply-add.
 * @tparam V A vector-like type of floating-point elements
 * @tparam B The type of @p b, like @p V
 * @tparam C The type of @p c, like @p V
 * @param[in] a The first factor
 * @param[in] b The second factor
 * @param[in] c The addend
 * @return `a * b + c` with a single rounding, per component.
 */
template <FloatVectorLike V, SameShape<V> B, SameShape<V> C>
inline VectorOf<V> fma(const V& a, const B& b, const C& c)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T lhs, const T rhs, const T addend)
    {
        return std::fma(lhs, rhs, addend);
    }, a, b, c);
}

/**
 * @brief Splits into a significand and a power of 2.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The value
 * @param[out] exponent The power of 2, per component
 * @return The significand, in [0.5, 1) or 0, per component, so that
 *         `x = significand * 2^exponent`.
 */
template <FloatVectorLike V>
inline VectorOf<V> frexp(const V& x, Vector<std::int32_t, SIZE_OF<V>>& exponent)
{
    VectorOf<V> significand;
    for (auto [part, power, value] : std::views::zip(significand, exponent, x))
        part = std::frexp(value, &power);
    return significand;
}

/**
 * @brief Multiplies by a power of 2.
 * @tparam V A vector-like type of floating-point elements
 * @param[in] x The significand
 * @param[in] exponent The power of 2, per component
 * @return `x * 2^exponent`, per component.
 */
template <FloatVectorLike V>
inline VectorOf<V> ldexp(const V& x, const Vector<std::int32_t, SIZE_OF<V>>& exponent)
{
    using T = ValueTypeOf<V>;
    return detail::componentwise<T>([](const T value, const std::int32_t power)
    {
        return std::ldexp(value, power);
    }, x, exponent);
}
} // namespace aest::math
