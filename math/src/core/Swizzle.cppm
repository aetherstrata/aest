/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Swizzle.cppm
 * @brief Partition `aest.math:swizzle`: GLSL swizzles as `swizzle<2, 1, 0>(v)`,
 *        which the members such as `v.zyx()` call, and the Swizzle view that
 *        writes through to a vector.
 *
 * aest::math::letters names the indices `X` to `W`: `swizzle<Z, Y, X>(v)`.
 */
export module aest.math:swizzle;

import std;
import :component_iterator;
import :swizzle_members;
import :shape;

/**
 * @brief The indices of the components by their GLSL letters, `X` to `W`:
 *        `swizzle<Z, Y, X>(v)`, and the axes of Euler angles,
 *        `rotate<Y, X, Z>(a, b, c)`.
 *
 * Opt in with `using namespace aest::math::letters;`.
 */
export namespace aest::math::letters
{
/** @brief The index of the first component, `x`. */
inline constexpr std::size_t X = 0;
/** @brief The index of the second component, `y`. */
inline constexpr std::size_t Y = 1;
/** @brief The index of the third component, `z`. */
inline constexpr std::size_t Z = 2;
/** @brief The index of the fourth component, `w`. */
inline constexpr std::size_t W = 3;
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

// Defined after aest::math::Swizzle, which befriends it
struct SwizzleAccess;
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief A view of some components of a vector, in any order, that reads
 *        and writes through to it: what `v.xz()` returns on a
 *        non-const vector.
 *
 * It is vector-like, so it works in every operation; assigning to it, or
 * any compound assignment, writes the components of the vector it views.
 * Copy it into a vector, such as `Vec2<float> a = v.xy();`, to keep the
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
     *        vector can be swapped: `v.xy() = v.yx()`.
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
     *        algorithms: `for (float& c : v.zx()) c = 0;`.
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
        return {&_vector, std::ptrdiff_t{SIZE}};
    }

    /** @brief The number of viewed components. @return #SIZE. */
    [[nodiscard]] static constexpr std::size_t size() noexcept { return SIZE; }

    /**
     * @brief A viewed component by a constant index, for structured
     *        bindings: `const auto [x, y] = v.zx();`.
     *
     * Unlike the subscript it returns a copy, so the names bound from a
     * view hold values, as they do from a vector, and outlive the vector.
     *
     * @tparam I The index in the view, less than #SIZE
     * @return The component.
     */
    template <std::size_t I>
        requires(I < SIZE)
    [[nodiscard]] constexpr ValueType get() const noexcept
    {
        return _vector[INDICES[I]];
    }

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

private:
    friend struct detail::SwizzleAccess;

    /** @brief The indices of the viewed components in the vector. */
    static constexpr std::array<std::size_t, sizeof...(Indices)> INDICES{Indices...};

    V& _vector; ///< The viewed vector.
};

} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief The shape of aest::math::Swizzle: a vector of the element type
 *        and size of the view, not of the viewed vector.
 * @tparam V The type of the viewed vector
 * @tparam Indices The viewed components
 */
template <typename V, std::size_t... Indices>
struct Shape<Swizzle<V, Indices...>>
{
    /** @brief The element type. */
    using Element = ValueTypeOf<V>;

    /** @brief The rank: 1. */
    static constexpr std::size_t RANK = 1;

    /** @brief The extents: the number of viewed components. */
    static constexpr std::array<std::size_t, 1> EXTENTS{sizeof...(Indices)};
};

/**
 * @brief Reaches the vector a view views, for the swizzle() of a view,
 *        which folds both swizzles into one view of that vector.
 */
struct SwizzleAccess
{
    /**
     * @brief The vector a view views.
     * @tparam V The type of the viewed vector
     * @tparam Indices The viewed components
     * @param[in] view The view
     * @return The viewed vector, which a const view writes through too.
     */
    template <typename V, std::size_t... Indices>
    [[nodiscard]] static constexpr V& vector(const Swizzle<V, Indices...>& view) noexcept
    {
        return view._vector;
    }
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
 *        so that they can be assigned: `swizzle<2, 0>(v) = Vec2{1.F, 2.F}`.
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

/**
 * @brief Swizzles a view, as GLSL's `v.xyz.zx`: positions in the view map
 *        to the components of the viewed vector, `swizzle<1, 0>(v.zx())`
 *        picks `v.x` and `v.z`.
 *
 * A view of the viewed vector when the picked components are all
 * different, so `v.xyz().zx() = Vec2{1.F, 2.F}` writes `v.z` and `v.x`;
 * a copy when they repeat. A view writes through even when const, as its
 * subscript does.
 *
 * @tparam Picked Positions in the view: 2 to 4, each less than its size
 * @tparam V The type of the viewed vector
 * @tparam Indices The components the view views
 * @param[in] view The view
 * @return A view of the viewed vector, or a vector of the components.
 */
template <std::size_t... Picked, typename V, std::size_t... Indices>
    requires(detail::valid_swizzle<sizeof...(Indices), Picked...>())
constexpr auto swizzle(const Swizzle<V, Indices...>& view) noexcept
{
    constexpr std::array<std::size_t, sizeof...(Indices)> viewed{Indices...};
    if constexpr (detail::distinct_indices<viewed[Picked]...>())
        return Swizzle<V, viewed[Picked]...>{detail::SwizzleAccess::vector(view)};
    else
        return Vector<ValueTypeOf<V>, sizeof...(Picked)>{view[Picked]...};
}
} // namespace aest::math

/**
 * @brief The number of components of aest::math::Swizzle, for structured bindings.
 * @tparam V The type of the viewed vector
 * @tparam Indices The viewed components
 */
template <typename V, std::size_t... Indices>
struct std::tuple_size<aest::math::Swizzle<V, Indices...>>
    : std::integral_constant<std::size_t, sizeof...(Indices)>
{};

/**
 * @brief The type of a component of aest::math::Swizzle, for structured
 *        bindings: the element type, as get() returns a copy.
 * @tparam I The index in the view
 * @tparam V The type of the viewed vector
 * @tparam Indices The viewed components
 */
template <std::size_t I, typename V, std::size_t... Indices>
struct std::tuple_element<I, aest::math::Swizzle<V, Indices...>>
{
    using type = aest::math::ValueTypeOf<V>; ///< The element type.
};
