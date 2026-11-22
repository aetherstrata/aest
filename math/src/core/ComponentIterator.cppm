/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file ComponentIterator.cppm
 * @brief Partition `aest.math:component_iterator`: the iterator over the
 *        components a swizzle view picks, for ranged-for and the standard
 *        algorithms: `for (float& c : v.zx()) c = 0;`.
 *
 * A view's components are scattered through the viewed vector, in its own
 * order, so the iterator holds the vector and a position, and maps the
 * position through the view's indices; vectors themselves iterate with
 * plain pointers. Everything is `constexpr`.
 */
export module aest.math:component_iterator;

import std;

export namespace aest::math
{
/**
 * @brief A random-access iterator over the components a swizzle view
 *        picks, or over every component of a vector in order.
 *
 * It holds a pointer to the vector, not a copy, so writes through it reach
 * the vector, and it must not outlive the vector, as with `std::array`. A
 * view's iterator points at the viewed vector itself, so it does not
 * depend on the view staying alive.
 *
 * @tparam V The vector type, `const`-qualified for a read-only iterator
 * @tparam Indices The components a swizzle view picks, in its order; none
 *                 to visit every component in order
 */
template <typename V, std::size_t... Indices>
class ComponentIterator
{
public:
    /** @brief The element type, without `const`. */
    using value_type = std::remove_cv_t<std::remove_reference_t<decltype(std::declval<V&>()[0])>>;
    /** @brief The type of the distance between two iterators. */
    using difference_type = std::ptrdiff_t;
    /** @brief The type a dereference gives: a reference to the component. */
    using reference = decltype(std::declval<V&>()[0]);
    /** @brief The iterator category, for the algorithms before C++20. */
    using iterator_category = std::random_access_iterator_tag;
    /** @brief The iterator concept: random access, not contiguous. */
    using iterator_concept = std::random_access_iterator_tag;

    /** @brief A singular iterator, as the iterator concepts require. */
    constexpr ComponentIterator() noexcept = default;

    /**
     * @brief Points at a component.
     * @param[in] vector The vector, which must outlive the iterator
     * @param[in] index The position, from 0 to one past the last component
     */
    constexpr ComponentIterator(V* vector, const difference_type index) noexcept
        : _vector(vector)
        , _index(index)
    {}

    /**
     * @brief Converts a mutable iterator to a read-only one.
     * @tparam U The non-`const` vector type
     * @param[in] other The mutable iterator
     */
    template <typename U>
        requires(std::is_const_v<V> && std::same_as<const U, V>)
    constexpr ComponentIterator(const ComponentIterator<U, Indices...>& other) noexcept
        : _vector(other._vector)
        , _index(other._index)
    {}

    /** @brief The component it points at. @return A reference to it. */
    [[nodiscard]] constexpr reference operator*() const noexcept
    {
        return (*_vector)[component(_index)];
    }

    /**
     * @brief A component at an offset.
     * @param[in] offset How far from this one
     * @return A reference to it.
     */
    [[nodiscard]] constexpr reference operator[](const difference_type offset) const noexcept
    {
        return (*_vector)[component(_index + offset)];
    }

    /** @brief Moves to the next component. @return This iterator. */
    constexpr ComponentIterator& operator++() noexcept
    {
        ++_index;
        return *this;
    }

    /** @brief Moves to the next component. @return The iterator before the move. */
    constexpr ComponentIterator operator++(std::int32_t) noexcept
    {
        ComponentIterator before = *this;
        ++_index;
        return before;
    }

    /** @brief Moves to the previous component. @return This iterator. */
    constexpr ComponentIterator& operator--() noexcept
    {
        --_index;
        return *this;
    }

    /** @brief Moves to the previous component. @return The iterator before the move. */
    constexpr ComponentIterator operator--(std::int32_t) noexcept
    {
        ComponentIterator before = *this;
        --_index;
        return before;
    }

    /**
     * @brief Moves by an offset.
     * @param[in] offset How many components to move, negative to go back
     * @return This iterator.
     */
    constexpr ComponentIterator& operator+=(const difference_type offset) noexcept
    {
        _index += offset;
        return *this;
    }

    /**
     * @brief Moves back by an offset.
     * @param[in] offset How many components to move back
     * @return This iterator.
     */
    constexpr ComponentIterator& operator-=(const difference_type offset) noexcept
    {
        _index -= offset;
        return *this;
    }

    /**
     * @brief An iterator moved by an offset.
     * @param[in] iterator The iterator
     * @param[in] offset How many components to move
     * @return The moved iterator.
     */
    [[nodiscard]] friend constexpr ComponentIterator operator+(
        ComponentIterator iterator,
        const difference_type offset) noexcept
    {
        return iterator += offset;
    }

    /**
     * @brief An iterator moved by an offset.
     * @param[in] offset How many components to move
     * @param[in] iterator The iterator
     * @return The moved iterator.
     */
    [[nodiscard]] friend constexpr ComponentIterator operator+(const difference_type offset,
                                                               ComponentIterator iterator) noexcept
    {
        return iterator += offset;
    }

    /**
     * @brief An iterator moved back by an offset.
     * @param[in] iterator The iterator
     * @param[in] offset How many components to move back
     * @return The moved iterator.
     */
    [[nodiscard]] friend constexpr ComponentIterator operator-(
        ComponentIterator iterator,
        const difference_type offset) noexcept
    {
        return iterator -= offset;
    }

    /**
     * @brief The distance between two iterators over the same vector.
     * @param[in] lhs The later iterator
     * @param[in] rhs The earlier iterator
     * @return How many components @p rhs is behind @p lhs.
     */
    [[nodiscard]] friend constexpr difference_type operator-(const ComponentIterator& lhs,
                                                             const ComponentIterator& rhs) noexcept
    {
        return lhs._index - rhs._index;
    }

    /**
     * @brief Whether two iterators over the same vector point at the same
     *        component.
     * @param[in] lhs The first iterator
     * @param[in] rhs The second iterator
     * @return Whether their positions are equal.
     */
    [[nodiscard]] friend constexpr bool operator==(const ComponentIterator& lhs,
                                                   const ComponentIterator& rhs) noexcept
    {
        return lhs._index == rhs._index;
    }

    /**
     * @brief Orders two iterators over the same vector by position.
     * @param[in] lhs The first iterator
     * @param[in] rhs The second iterator
     * @return The order of their positions.
     */
    [[nodiscard]] friend constexpr std::strong_ordering operator<=>(
        const ComponentIterator& lhs,
        const ComponentIterator& rhs) noexcept
    {
        return lhs._index <=> rhs._index;
    }

private:
    /** @brief The other constness, for the conversion to a read-only iterator. */
    template <typename, std::size_t...>
    friend class ComponentIterator;

    /**
     * @brief The component of the vector at a position of the iteration.
     * @param[in] position The position, 0 for the first component visited
     * @return The index into the vector: @p position itself, or the view's
     *         index at it.
     */
    [[nodiscard]] static constexpr std::size_t component(const difference_type position) noexcept
    {
        if constexpr (sizeof...(Indices) == 0)
            return static_cast<std::size_t>(position);
        else
        {
            constexpr std::array<std::size_t, sizeof...(Indices)> INDICES{Indices...};
            return INDICES[static_cast<std::size_t>(position)];
        }
    }

    V* _vector = nullptr;     ///< The vector iterated over.
    difference_type _index{}; ///< The position in the iteration.
};
} // namespace aest::math
