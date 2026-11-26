/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file MdIota.cppm
 * @brief Partition `aest.math:md_iota`: a multidimensional `std::views::iota`
 *        over integer vectors, so one ranged-for replaces nested loops:
 *        `for (auto [dx, dy, dz] : mditer(1, 1, 1))`.
 *
 * The range visits every integer vector in a box, bounds included, `x`
 * fastest, like nested loops with `x` innermost. Its iterator holds the
 * box, not a reference to the range, so iterators outlive the range, and
 * the range is a borrowed view. Everything is `constexpr`.
 */
export module aest.math:md_iota;

import std;
import :shape;
import :vector;

export namespace aest::math
{
/**
 * @brief The integer vectors in a box, bounds included, `x` fastest: a
 *        sized forward view whose elements are aest::math::Vector values.
 *
 * aest::math::mditer() builds it.
 *
 * @tparam T The element type, an integer
 * @tparam Size The number of components, 1 to 4
 */
template <Integer T, std::size_t Size>
class MdIota : public std::ranges::view_interface<MdIota<T, Size>>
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
         * @brief Points at a vector of a box.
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
            for (std::size_t axis = 0; axis < Size; ++axis)
            {
                if (_current[axis] < _last[axis])
                {
                    ++_current[axis];
                    break;
                }
                _current[axis] = _first[axis];
            }
            ++_index;
            return *this;
        }

        /** @brief Moves to the next vector. @return The iterator before the move. */
        constexpr Iterator operator++(std::int32_t) noexcept
        {
            Iterator before = *this;
            ++*this;
            return before;
        }

        /**
         * @brief The distance between two iterators over the same box.
         * @param[in] lhs The later iterator
         * @param[in] rhs The earlier iterator
         * @return How many vectors @p rhs is behind @p lhs.
         */
        [[nodiscard]] friend constexpr difference_type operator-(const Iterator& lhs,
                                                                 const Iterator& rhs) noexcept
        {
            return lhs._index - rhs._index;
        }

        /**
         * @brief Whether two iterators over the same box point at the same
         *        vector.
         * @param[in] lhs The first iterator
         * @param[in] rhs The second iterator
         * @return Whether their positions are equal.
         */
        [[nodiscard]] friend constexpr bool operator==(const Iterator& lhs,
                                                       const Iterator& rhs) noexcept
        {
            return lhs._index == rhs._index;
        }

    private:
        Vector<T, Size> _current{}; ///< The vector it points at.
        Vector<T, Size> _first{};   ///< The smallest corner of the box.
        Vector<T, Size> _last{};    ///< The largest corner of the box.
        difference_type _index{};   ///< The position in the iteration.
    };

    /**
     * @brief The box between two corners, bounds included; empty when a
     *        component of @p last is below the one of @p first.
     * @param[in] first The corner with the smallest components, visited first
     * @param[in] last The corner with the largest components, visited last
     */
    constexpr MdIota(const Vector<T, Size>& first, const Vector<T, Size>& last) noexcept
        : _first(first)
        , _last(last)
    {}

    /** @brief The first vector. @return An iterator to @p first, or end() if empty. */
    [[nodiscard]] constexpr Iterator begin() const noexcept { return {_first, _first, _last, 0}; }

    /** @brief One past the last vector. @return The end iterator. */
    [[nodiscard]] constexpr Iterator end() const noexcept
    {
        return {_first, _first, _last, static_cast<std::ptrdiff_t>(size())};
    }

    /**
     * @brief The number of vectors in the box.
     * @return The product of the extents of the box, 0 if it is empty.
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

    /** @brief The corner with the smallest components. @return It. */
    [[nodiscard]] constexpr const Vector<T, Size>& first() const noexcept { return _first; }

    /** @brief The corner with the largest components. @return It. */
    [[nodiscard]] constexpr const Vector<T, Size>& last() const noexcept { return _last; }

private:
    Vector<T, Size> _first; ///< The corner with the smallest components.
    Vector<T, Size> _last;  ///< The corner with the largest components.
};

/**
 * @brief The integer vectors between two corners, bounds included, `x`
 *        fastest: `mditer(Vec2{0, 0}, Vec2{2, 1})` visits (0, 0), (1, 0),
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
[[nodiscard]] constexpr MdIota<ValueTypeOf<F>, SIZE_OF<F>> mditer(const F& first,
                                                                  const L& last) noexcept
{
    return {first, last};
}

/**
 * @brief The integer vectors from `-radius` to `radius`, bounds included,
 *        `x` fastest: the neighborhood of a cell, itself included.
 * @tparam V The type of @p radius, a vector-like type of signed integers
 * @param[in] radius How far to reach on each axis, not negative
 * @return The view over the box, which copies the radii.
 */
template <VectorLike V>
    requires std::signed_integral<ValueTypeOf<V>>
[[nodiscard]] constexpr MdIota<ValueTypeOf<V>, SIZE_OF<V>> mditer(const V& radius) noexcept
{
    return {-radius, radius};
}

/**
 * @brief The integer vectors from `-radius` to `radius`, bounds included,
 *        `x` fastest, one radius per axis: `mditer(1, 1, 1)` visits the 27
 *        vectors from (-1, -1, -1) to (1, 1, 1), replacing three nested
 *        loops.
 * @tparam T The element type, a signed integer
 * @tparam Rest The types of the radii after the first, all @p T
 * @param[in] radius How far to reach along `x`, not negative
 * @param[in] rest How far to reach along `y`, `z` and `w`, as many as the
 *                 vectors have components after `x`
 * @return The view over the box.
 */
template <std::signed_integral T, std::same_as<T>... Rest>
    requires(sizeof...(Rest) <= 3)
[[nodiscard]] constexpr MdIota<T, 1 + sizeof...(Rest)> mditer(const T radius,
                                                              const Rest... rest) noexcept
{
    return mditer(Vector<T, 1 + sizeof...(Rest)>{radius, rest...});
}
} // namespace aest::math

// aest::math::MdIota is borrowed: its iterators hold the box, so they stay
// valid after the view is gone. Hidden from Doxygen, which cannot match a
// specialization of a variable template to its declaration.
/// @cond
template <typename T, std::size_t Size>
constexpr bool std::ranges::enable_borrowed_range<aest::math::MdIota<T, Size>> = true;
/// @endcond
