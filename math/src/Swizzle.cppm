/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Swizzle.cppm
 * @brief Partition `aest.math:swizzle`: GLSL swizzles as `swizzle<2, 1, 0>(v)`
 *        and `v.swizzle<2, 1, 0>()` or `v.swizzle(Z, Y, X)`, and the Swizzle
 *        view that writes through to a vector.
 *
 * aest::math::letters names the indices `X` to `W`, `R` to `A` and `S` to
 * `Q`: `swizzle<B, G, R>(color)`.
 */
export module aest.math:swizzle;

import std;
import :component_iterator;
import :swizzle_members;
import :vector_like;

export namespace aest::math
{
/**
 * @brief A component index carried in a type: what the letters of
 *        aest::math::letters are.
 *
 * Passed as an argument, it gives the index to a member template by
 * deduction, so `v.swizzle(Z, Y, X)` needs no `.template` in generic code.
 * It converts to its index, so a letter also works where a
 * `std::size_t` is expected, as in `swizzle<Z, Y, X>(v)`.
 *
 * @tparam I The index
 */
template <std::size_t I>
struct ComponentIndex
{
    /** @brief The index. */
    static constexpr std::size_t VALUE = I;

    /**
     * @brief The index, for template arguments and subscripts.
     * @return @p I.
     */
    [[nodiscard]] constexpr operator std::size_t() const noexcept { return I; }
};
} // namespace aest::math

/**
 * @brief The swizzle indices by their GLSL letters, as positions (`X` to
 *        `W`), colors (`R` to `A`) and texture coordinates (`S` to `Q`).
 *
 * In a namespace of their own, so that `using namespace aest::math;` does
 * not bring single-letter names along: opt in with
 * `using namespace aest::math::letters;`.
 */
export namespace aest::math::letters
{
/** @brief The index of the first component, `x` as a position. */
inline constexpr ComponentIndex<0> X{};
/** @brief The index of the second component, `y` as a position. */
inline constexpr ComponentIndex<1> Y{};
/** @brief The index of the third component, `z` as a position. */
inline constexpr ComponentIndex<2> Z{};
/** @brief The index of the fourth component, `w` as a position. */
inline constexpr ComponentIndex<3> W{};
/** @brief The index of the first component, `r` as a color. */
inline constexpr ComponentIndex<0> R{};
/** @brief The index of the second component, `g` as a color. */
inline constexpr ComponentIndex<1> G{};
/** @brief The index of the third component, `b` as a color. */
inline constexpr ComponentIndex<2> B{};
/** @brief The index of the fourth component, `a` as a color. */
inline constexpr ComponentIndex<3> A{};
/** @brief The index of the first component, `s` as a texture coordinate. */
inline constexpr ComponentIndex<0> S{};
/** @brief The index of the second component, `t` as a texture coordinate. */
inline constexpr ComponentIndex<1> T{};
/** @brief The index of the third component, `p` as a texture coordinate. */
inline constexpr ComponentIndex<2> P{};
/** @brief The index of the fourth component, `q` as a texture coordinate. */
inline constexpr ComponentIndex<3> Q{};
} // namespace aest::math::letters

namespace aest::math::detail
{
/**
 * @brief Whether a list of component indices is a swizzle of a vector of
 *        @p Size components: 2 to 4 indices, each less than @p Size.
 * @tparam Size The number of components of the vector
 * @tparam Indices The indices
 * @return True when the indices are valid.
 */
template <std::size_t Size, std::size_t... Indices>
consteval bool valid_swizzle()
{
    return sizeof...(Indices) >= 2 && sizeof...(Indices) <= 4 && ((Indices < Size) && ...);
}

/**
 * @brief Whether a list of component indices names each component once.
 * @tparam Indices The indices
 * @return True when no index repeats.
 */
template <std::size_t... Indices>
consteval bool distinct_indices()
{
    std::array<std::size_t, sizeof...(Indices)> indices{Indices...};
    std::ranges::sort(indices);
    return std::ranges::adjacent_find(indices) == indices.end();
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief A view of some components of a vector, in any order, that reads
 *        and writes through to it: what `swizzle<0, 2>(v)` returns on a
 *        non-const vector.
 *
 * It is vector-like, so it works in every operation; assigning to it, or
 * any compound assignment, writes the components of the vector it views.
 * Copy it into a vector, such as `Vec2<float> a = v.swizzle<0, 1>();`, to keep the
 * values: `auto` keeps the view, which must not outlive the vector.
 *
 * @tparam V The type of the viewed vector, an aest::math::Vector
 * @tparam Indices The viewed components: 2 to 4 of them, all different
 */
template <typename V, std::size_t... Indices>
    requires(VectorLike<V> && std::same_as<V, VectorOf<V>>
             && detail::valid_swizzle<SIZE_OF<V>, Indices...>()
             && detail::distinct_indices<Indices...>())
class Swizzle : public detail::SwizzleMembers<sizeof...(Indices)>
{
public:
    /** @brief The element type. */
    using ValueType = ValueTypeOf<V>;

    /** @brief The number of viewed components. */
    static constexpr std::size_t SIZE = sizeof...(Indices);

    /** @brief The vector type the view reads as. */
    using ViewVector = Vector<ValueType, SIZE>;

    /**
     * @brief Views components of @p vector.
     * @param[in,out] vector The vector to view, which must outlive the view
     */
    explicit constexpr Swizzle(V& vector) noexcept
        : _vector(vector)
    {}

    /** @brief Copies a view: both view the same vector. */
    constexpr Swizzle(const Swizzle&) noexcept = default;

    /**
     * @brief Writes the components of @p other into the viewed ones.
     * @param[in] other The view to read
     * @return This view.
     */
    constexpr Swizzle& operator=(const Swizzle& other) noexcept
    {
        return *this = ViewVector(other);
    }

    /**
     * @brief Writes the components of @p values into the viewed ones.
     * @param[in] values The new values, in the order of the view
     * @return This view.
     */
    constexpr Swizzle& operator=(const ViewVector& values) noexcept
    {
        std::ranges::copy(values, begin());
        return *this;
    }

    /**
     * @brief Writes the components of any vector-like value into the viewed
     *        ones, reading all of them first so that views of the same
     *        vector can be swapped: `swizzle<0, 1>(v) = swizzle<1, 0>(v)`.
     * @tparam R The type of @p values
     * @param[in] values The new values, in the order of the view
     * @return This view.
     */
    template <typename R>
        requires(SameShape<Swizzle, R> && !std::is_same_v<std::remove_cvref_t<R>, Swizzle>
                 && !std::is_same_v<std::remove_cvref_t<R>, ViewVector>)
    constexpr Swizzle& operator=(const R& values) noexcept
    {
        ViewVector copy;
        std::ranges::copy(values, copy.begin());
        return *this = copy;
    }

    /**
     * @brief Reads the viewed components into a vector.
     * @return The vector of the viewed components, in the order of the view.
     */
    constexpr operator ViewVector() const noexcept
    {
        ViewVector result;
        std::ranges::copy(*this, result.begin());
        return result;
    }

    /**
     * @brief Accesses a viewed component.
     * @param[in] index The index in the view
     * @return The component of the vector.
     */
    [[nodiscard]] constexpr ValueType& operator[](const std::size_t index) const noexcept
    {
        return _vector[INDICES[index]];
    }

    /**
     * @brief The first viewed component, for ranged-for and the standard
     *        algorithms: `for (float& c : v.swizzle<2, 0>()) c = 0;`.
     * @return A writable iterator into the viewed vector, in the order of
     *         the view; it needs the vector alive, not the view.
     */
    [[nodiscard]] constexpr ComponentIterator<V, Indices...> begin() const noexcept
    {
        return {&_vector, 0};
    }

    /** @brief One past the last viewed component. @return A writable iterator. */
    [[nodiscard]] constexpr ComponentIterator<V, Indices...> end() const noexcept
    {
        return {&_vector, static_cast<std::ptrdiff_t>(SIZE)};
    }

    /** @brief The number of viewed components. @return #SIZE. */
    [[nodiscard]] static constexpr std::size_t size() noexcept { return SIZE; }

    /**
     * @brief Adds @p rhs to the viewed components.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The value to add
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy += value; }
    constexpr Swizzle& operator+=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy += rhs;
        return *this = copy;
    }

    /**
     * @brief Subtracts @p rhs from the viewed components.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The value to subtract
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy -= value; }
    constexpr Swizzle& operator-=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy -= rhs;
        return *this = copy;
    }

    /**
     * @brief Multiplies the viewed components by @p rhs.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The value to multiply by
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy *= value; }
    constexpr Swizzle& operator*=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy *= rhs;
        return *this = copy;
    }

    /**
     * @brief Divides the viewed components by @p rhs.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The value to divide by
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy /= value; }
    constexpr Swizzle& operator/=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy /= rhs;
        return *this = copy;
    }

    /**
     * @brief Replaces the viewed components with their remainder by @p rhs;
     *        integer elements only.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The divisor
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy %= value; }
    constexpr Swizzle& operator%=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy %= rhs;
        return *this = copy;
    }

    /**
     * @brief Applies a bitwise and with @p rhs to the viewed components;
     *        integer elements only.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The other operand
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy &= value; }
    constexpr Swizzle& operator&=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy &= rhs;
        return *this = copy;
    }

    /**
     * @brief Applies a bitwise or with @p rhs to the viewed components;
     *        integer elements only.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The other operand
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy |= value; }
    constexpr Swizzle& operator|=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy |= rhs;
        return *this = copy;
    }

    /**
     * @brief Applies a bitwise exclusive or with @p rhs to the viewed
     *        components; integer elements only.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The other operand
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy ^= value; }
    constexpr Swizzle& operator^=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy ^= rhs;
        return *this = copy;
    }

    /**
     * @brief Shifts the viewed components left by @p rhs bits; integer
     *        elements only.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The number of bits
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy <<= value; }
    constexpr Swizzle& operator<<=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy <<= rhs;
        return *this = copy;
    }

    /**
     * @brief Shifts the viewed components right by @p rhs bits; integer
     *        elements only.
     * @tparam R A vector-like type of the same shape, or the element type
     * @param[in] rhs The number of bits
     * @return This view.
     */
    template <typename R>
        requires requires(ViewVector& copy, const R& value) { copy >>= value; }
    constexpr Swizzle& operator>>=(const R& rhs) noexcept
    {
        ViewVector copy(*this);
        copy >>= rhs;
        return *this = copy;
    }

    /**
     * @brief Adds 1 to each viewed component.
     * @return This view, after the increment.
     */
    constexpr Swizzle& operator++() noexcept
        requires requires(ViewVector& copy) { ++copy; }
    {
        ViewVector copy(*this);
        ++copy;
        return *this = copy;
    }

    /**
     * @brief Subtracts 1 from each viewed component.
     * @return This view, after the decrement.
     */
    constexpr Swizzle& operator--() noexcept
        requires requires(ViewVector& copy) { --copy; }
    {
        ViewVector copy(*this);
        --copy;
        return *this = copy;
    }

    /**
     * @brief Adds 1 to each viewed component.
     * @return A copy of the viewed components from before the increment.
     */
    constexpr ViewVector operator++(int) noexcept
        requires requires(ViewVector& copy) { ++copy; }
    {
        const ViewVector previous(*this);
        ++*this;
        return previous;
    }

    /**
     * @brief Subtracts 1 from each viewed component.
     * @return A copy of the viewed components from before the decrement.
     */
    constexpr ViewVector operator--(int) noexcept
        requires requires(ViewVector& copy) { --copy; }
    {
        const ViewVector previous(*this);
        --*this;
        return previous;
    }

    /**
     * @brief Swizzles the view, as GLSL's `v.xyz.zx`: positions in the view
     *        map to the components of the viewed vector.
     *
     * A view of the vector when the picked components are all different, so
     * that `v.xyz().zx() = Vec2<float>{1, 2}` writes `v.z` and `v.x`; a copy
     * when they repeat. A view writes through even when const, as
     * operator[]() does.
     *
     * @tparam Picked Positions in the view: 2 to 4, each less than #SIZE
     * @return A view of the viewed vector, or a vector of the components.
     */
    template <std::size_t... Picked>
        requires(detail::valid_swizzle<SIZE, Picked...>())
    [[nodiscard]] constexpr auto swizzle() const noexcept
    {
        if constexpr (detail::distinct_indices<INDICES[Picked]...>())
            return Swizzle<V, INDICES[Picked]...>{_vector};
        else
            return Vector<ValueType, sizeof...(Picked)>{_vector[INDICES[Picked]]...};
    }

private:
    /** @brief The indices of the viewed components in the vector. */
    static constexpr std::array<std::size_t, sizeof...(Indices)> INDICES{Indices...};

    V& _vector; ///< The viewed vector.
};

} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief The element type and size of aest::math::Swizzle: those of the
 *        view, not of the viewed vector.
 * @tparam V The type of the viewed vector
 * @tparam Indices The viewed components
 */
template <typename V, std::size_t... Indices>
struct VectorShape<Swizzle<V, Indices...>>
{
    /** @brief The element type. */
    using ValueType = ValueTypeOf<V>;

    /** @brief The number of viewed components. */
    static constexpr std::size_t SIZE = sizeof...(Indices);
};
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief Reads components of a vector-like value, in any order and
 *        repeated, as GLSL's `v.zyx`: `swizzle<2, 1, 0>(v)`.
 *
 * Chosen for const values, temporaries, views and indices that repeat; a
 * non-const aest::math::Vector with distinct indices gets the writable
 * view instead.
 *
 * @tparam Indices The components to read: 2 to 4, each less than the size
 * @tparam V The vector-like type
 * @param[in] vector The value to read
 * @return A vector of the components, in the order of @p Indices.
 */
template <std::size_t... Indices, VectorLike V>
    requires(detail::valid_swizzle<SIZE_OF<V>, Indices...>())
constexpr Vector<ValueTypeOf<V>, sizeof...(Indices)> swizzle(const V& vector)
{
    return {vector[Indices]...};
}

/**
 * @brief Views components of a vector, in any order,
 *        so that they can be assigned: `swizzle<2, 0>(v) = Vec2<float>{1, 2}`.
 *
 * Chosen over the copying overload for non-const vectors whose indices are
 * all different.
 *
 * @tparam Indices The components to view: 2 to 4, all different, each less
 *                 than the size
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] vector The vector to view, which must outlive the view
 * @return A view of the components, in the order of @p Indices.
 */
template <std::size_t... Indices, typename T, std::size_t Size>
    requires(detail::valid_swizzle<Size, Indices...>() && detail::distinct_indices<Indices...>())
constexpr Swizzle<Vector<T, Size>, Indices...> swizzle(Vector<T, Size>& vector)
{
    return Swizzle<Vector<T, Size>, Indices...>{vector};
}
} // namespace aest::math
