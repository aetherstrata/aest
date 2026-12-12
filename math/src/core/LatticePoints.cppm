/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file LatticePoints.cppm
 * @brief Partition `aest.math:lattice_points`: the integer lattice points
 *        of a box, a multidimensional `std::views::iota`, so one ranged-for
 *        replaces nested loops: `for (auto [x, y, z] : lattice(4, 4, 4))`,
 *        or `for (auto [dx, dy, dz] : lattice({-1, -1, -1}, {1, 1, 1}))`.
 *
 * The range visits every integer vector in a box, `x` fastest, like nested
 * loops with `x` innermost: from zero up to sizes, as `i < size` does, or
 * between two corners, both included. Its iterator holds the box, not a
 * reference to the range, so iterators outlive the range, and the range is
 * a borrowed view. Everything is `constexpr`.
 */
export module aest.math:lattice_points;

import std;
import :shape;
import :vector;

export namespace aest::math
{
/**
 * @brief The integer lattice points of a box, bounds included, `x`
 *        fastest: a sized forward view whose elements are
 *        aest::math::Vector values.
 *
 * aest::math::lattice() builds it.
 *
 * @tparam T The element type, an integer
 * @tparam Size The number of components, 1 to 4
 */
template <Integer T, std::size_t Size>
class LatticePoints : public std::ranges::view_interface<LatticePoints<T, Size>>
{
public:
    /**
     * @brief A forward iterator over the vectors of the box. A dereference
     *        gives the vector by value, as `std::views::iota` does.
     */
    class Iterator
    {
    public:
        /** @brief The element type. */
        using value_type = Vector<T, Size>;
        /** @brief The type of the distance between two iterators. */
        using difference_type = std::ptrdiff_t;
        /** @brief The type a dereference gives: a vector, not a reference. */
        using reference = Vector<T, Size>;
        /** @brief The iterator category before C++20: input, since a
         *         dereference gives no reference. */
        using iterator_category = std::input_iterator_tag;
        /** @brief The iterator concept: forward. */
        using iterator_concept = std::forward_iterator_tag;

        /** @brief A singular iterator, as the iterator concepts require. */
        constexpr Iterator() noexcept = default;

        /**
         * @brief Points at a vector of a box
         * @param[in] current The vector it points at
         * @param[in] first The corner of the box with the smallest components
         * @param[in] last The corner of the box with the largest components
         * @param[in] index The position of @p current in the iteration
         */
        constexpr Iterator(const Vector<T, Size>& current,
                           const Vector<T, Size>& first,
                           const Vector<T, Size>& last,
                           const difference_type index) noexcept
            : _current(current)
            , _first(first)
            , _last(last)
            , _index(index)
        {}

        /** @brief The vector it points at. @return A copy of it. */
        [[nodiscard]] constexpr reference operator*() const noexcept { return _current; }

        /**
         * @brief Moves to the next vector: steps `x`, and when a component
         *        passes its bound, resets it and steps the next one.
         * @return This iterator.
         */
        constexpr Iterator& operator++() noexcept
        {
            // Every axis is indexed by a constant, never by a loop variable
            // An index known only at run time keeps GCC from holding the vector in registers
            ++_index;
            if (_current[0] < _last[0]) [[likely]]
            {
                ++_current[0];
                return *this;
            }
            _current[0] = _first[0];
            carry<1>();
            return *this;
        }

        /**
         * @brief Moves to the next vector
         * @return The iterator before the move
         */
        constexpr Iterator operator++(std::int32_t) noexcept
        {
            Iterator before = *this;
            ++*this;
            return before;
        }

        /**
         * @brief The distance between two iterators over the same box
         * @param[in] lhs The later iterator
         * @param[in] rhs The earlier iterator
         * @return How many vectors @p rhs is behind @p lhs
         */
        [[nodiscard]] friend constexpr difference_type operator-(const Iterator& lhs,
                                                                 const Iterator& rhs) noexcept
        {
            return lhs._index - rhs._index;
        }

        /**
         * @brief Whether two iterators over the same box point at the same vector
         * @param[in] lhs The first iterator
         * @param[in] rhs The second iterator
         * @return Whether their positions are equal
         */
        [[nodiscard]] friend constexpr bool operator==(const Iterator& lhs,
                                                       const Iterator& rhs) noexcept
        {
            return lhs._index == rhs._index;
        }

    private:
        /**
         * @brief Steps one axis after the one before passed its bound: steps
         *        it, or when it passes its own bound, resets it and steps the
         *        next one. Past the last axis it does nothing.
         * @tparam Axis The axis to step, from 1 to the number of components
         */
        template <std::size_t Axis>
        constexpr void carry() noexcept
        {
            if constexpr (Axis < Size)
            {
                if (_current[Axis] < _last[Axis])
                {
                    ++_current[Axis];
                    return;
                }
                _current[Axis] = _first[Axis];
                carry<Axis + 1>();
            }
        }

        Vector<T, Size> _current{}; ///< The vector it points at
        Vector<T, Size> _first{};   ///< The smallest corner of the box
        Vector<T, Size> _last{};    ///< The largest corner of the box
        difference_type _index{};   ///< The position in the iteration
    };

    /**
     * @brief The box between two corners, bounds included; empty when a
     *        component of @p last is below the one of @p first.
     * @param[in] first The corner with the smallest components, visited first
     * @param[in] last The corner with the largest components, visited last
     */
    constexpr LatticePoints(const Vector<T, Size>& first, const Vector<T, Size>& last) noexcept
        : _first(first)
        , _last(last)
    {}

    /**
     * @brief The first vector
     * @return An iterator to @p first, or end() if empty
     */
    [[nodiscard]] constexpr Iterator begin() const noexcept { return {_first, _first, _last, 0}; }

    /**
     * @brief One past the last vector
     * @return The end iterator
     */
    [[nodiscard]] constexpr Iterator end() const noexcept
    {
        return {_first, _first, _last, static_cast<std::ptrdiff_t>(size())};
    }

    /**
     * @brief The number of vectors in the box
     * @return The product of the extents of the box, 0 if it is empty
     */
    [[nodiscard]] constexpr std::size_t size() const noexcept
    {
        std::size_t count = 1;
        for (std::size_t axis = 0; axis < Size; ++axis)
        {
            if (_last[axis] < _first[axis])
                return 0;
            // Unsigned arithmetic wraps, so the extent is right even when
            // the signed difference would overflow
            count *=
                static_cast<std::size_t>(_last[axis]) - static_cast<std::size_t>(_first[axis]) + 1;
        }
        return count;
    }

    /**
     * @brief The corner with the smallest components
     * @return A read-only view over it
     */
    [[nodiscard]] constexpr const Vector<T, Size>& first() const noexcept { return _first; }

    /**
     * @brief The corner with the largest components
     * @return A read-only view over it
     */
    [[nodiscard]] constexpr const Vector<T, Size>& last() const noexcept { return _last; }

private:
    Vector<T, Size> _first; ///< The corner with the smallest components
    Vector<T, Size> _last;  ///< The corner with the largest components
};

/**
 * @brief The integer vectors between two corners, bounds included, `x`
 *        fastest: `lattice(Vec2{0, 0}, Vec2{2, 1})` visits (0, 0), (1, 0),
 *        (2, 0), (0, 1), (1, 1), (2, 1).
 * @tparam F The type of @p first, a vector-like type of integers
 * @tparam L The type of @p last, of the same shape
 * @param[in] first The corner with the smallest components, visited first
 * @param[in] last The corner with the largest components, visited last
 * @return The view over the box, which copies both corners; empty when a
 *         component of @p last is below the one of @p first.
 */
template <VectorLike F, SameShape<F> L>
requires Integer<ValueTypeOf<F>>
[[nodiscard]] constexpr LatticePoints<ValueTypeOf<F>, SIZE_OF<F>> lattice(const F& first,
                                                                          const L& last) noexcept
{
    return {first, last};
}

/**
 * @brief The integer vectors between two corners given as braced lists,
 *        bounds included, `x` fastest: `lattice({-1, -1, -1}, {1, 1, 1})`
 *        visits the 27 cells around a cell, itself included.
 *
 * A braced list has no type to deduce a vector from, but it deduces the
 * element type and length of an array reference, so this overload is what
 * lets the braces through; the elements all have one type, `int` for plain
 * literals.
 *
 * @tparam T The element type, an integer
 * @tparam Size The number of components, 1 to 4
 * @param[in] first The corner with the smallest components, visited first
 * @param[in] last The corner with the largest components, visited last
 * @return The view over the box; empty when a component of @p last is below
 *         the one of @p first.
 */
template <Integer T, std::size_t Size>
requires(Size >= 1 && Size <= 4)
[[nodiscard]] constexpr LatticePoints<T, Size> lattice(const T (&first)[Size],
                                                       const T (&last)[Size]) noexcept
{
    return {Vector<T, Size>{std::span<const T, Size>{first}},
            Vector<T, Size>{std::span<const T, Size>{last}}};
}

/**
 * @brief The integer vectors from zero up to @p size, excluded, `x`
 *        fastest, as nested `for (i = 0; i < size; ++i)` loops visit them:
 *        `lattice(Vec2{3, 2})` visits (0, 0), (1, 0), (2, 0), (0, 1), (1, 1),
 *        (2, 1).
 * @tparam V The type of @p size, a vector-like type of integers
 * @param[in] size How many integers to visit along each axis; the box is
 *                 empty when one is 0 or less
 * @return The view over the box.
 */
template <VectorLike V>
requires Integer<ValueTypeOf<V>>
[[nodiscard]] constexpr LatticePoints<ValueTypeOf<V>, SIZE_OF<V>> lattice(const V& size) noexcept
{
    const VectorOf<V> extents = size;
    VectorOf<V> first{};
    VectorOf<V> last{};
    for (std::size_t axis = 0; axis < SIZE_OF<V>; ++axis)
    {
        // An empty axis gets the empty bounds (1, 0): for unsigned
        // elements, 0 - 1 would wrap to the largest value instead
        if (extents[axis] > 0)
            last[axis] = static_cast<ValueTypeOf<V>>(extents[axis] - 1);
        else
            first[axis] = 1;
    }
    return {first, last};
}

/**
 * @brief The integer vectors from zero up to one size per axis, excluded,
 *        `x` fastest: `lattice(4, 3)` replaces
 *        `for (y = 0; y < 3; ++y) for (x = 0; x < 4; ++x)`.
 * @tparam T The element type, an integer
 * @tparam Rest The types of the sizes after the first, all @p T
 * @param[in] size How many integers to visit along `x`
 * @param[in] rest How many to visit along `y`, `z` and `w`, as many as the
 *                 vectors have components after `x`
 * @return The view over the box; empty when a size is 0 or less.
 */
template <Integer T, std::same_as<T>... Rest>
requires(sizeof...(Rest) <= 3)
[[nodiscard]] constexpr LatticePoints<T, 1 + sizeof...(Rest)> lattice(const T size,
                                                                      const Rest... rest) noexcept
{
    return lattice(Vector<T, 1 + sizeof...(Rest)>{size, rest...});
}
} // namespace aest::math

// aest::math::LatticePoints is borrowed: its iterators hold the box, so they stay
// valid after the view is gone. Hidden from Doxygen, which cannot match a
// specialization of a variable template to its declaration.
/// @cond
template <typename T, std::size_t Size>
constexpr bool std::ranges::enable_borrowed_range<aest::math::LatticePoints<T, Size>> = true;
/// @endcond
