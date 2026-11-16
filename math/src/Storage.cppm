/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Storage.cppm
 * @brief Partition `aest.math:storage`: the components of vectors and
 *        quaternions as an array, with the accessors `x()` to `w()` that
 *        their size has, indexing and contiguous iteration.
 */
export module aest.math:storage;

import std;

namespace aest::math::detail
{
/**
 * @brief The array of components and what every size shares: indexing,
 *        `data()` and contiguous iteration.
 * @tparam T The element type
 * @tparam N The number of components
 */
template <typename T, std::size_t N>
struct ElementArray
{
    using ValueType = T; ///< The element type.

    /** @brief Zero components. */
    constexpr ElementArray()
        : _elements{}
    {}

    /**
     * @brief Sets every component.
     * @tparam U The types of @p values, each @p T
     * @param[in] values The components, in order
     */
    template <std::same_as<T>... U>
        requires(sizeof...(U) == N)
    explicit constexpr ElementArray(const U... values)
        : _elements{values...}
    {}

    /**
     * @brief Accesses a component by index.
     * @param[in] index The index of the component, less than @p N
     * @return The component.
     */
    constexpr T& operator[](const std::size_t index) { return _elements[index]; }

    /**
     * @brief Reads a component by index.
     * @param[in] index The index of the component, less than @p N
     * @return The component.
     */
    constexpr const T& operator[](const std::size_t index) const { return _elements[index]; }

    /** @brief The components in memory. @return A pointer to the first. */
    constexpr T* data() { return _elements; }
    /** @brief The components in memory. @return A pointer to the first. */
    constexpr const T* data() const { return _elements; }
    /** @brief The first component, a contiguous iterator. @return A pointer to it. */
    constexpr T* begin() { return _elements; }
    /** @brief One past the last component. @return A pointer past it. */
    constexpr T* end() { return _elements + N; }
    /** @brief The first component, read-only. @return A pointer to it. */
    constexpr const T* begin() const { return _elements; }
    /** @brief One past the last component, read-only. @return A pointer past it. */
    constexpr const T* end() const { return _elements + N; }
    /** @brief The number of components. @return @p N. */
    static constexpr std::size_t size() { return N; }

    /**
     * @brief A component by a constant index, for structured bindings:
     *        `auto& [x, y, z] = v;`.
     * @tparam I The index of the component, less than @p N
     * @return A reference to it.
     */
    template <std::size_t I>
        requires(I < N)
    constexpr T& get() &
    {
        return _elements[I];
    }

    /**
     * @brief A component of a const value by a constant index.
     * @tparam I The index of the component, less than @p N
     * @return A reference to it.
     */
    template <std::size_t I>
        requires(I < N)
    constexpr const T& get() const&
    {
        return _elements[I];
    }

    /**
     * @brief A component of a temporary by a constant index.
     * @tparam I The index of the component, less than @p N
     * @return The component, moved out.
     */
    template <std::size_t I>
        requires(I < N)
    constexpr T&& get() &&
    {
        return std::move(_elements[I]);
    }

    /**
     * @brief A component of a const temporary by a constant index.
     * @tparam I The index of the component, less than @p N
     * @return The component, as a const rvalue.
     */
    template <std::size_t I>
        requires(I < N)
    constexpr const T&& get() const&&
    {
        return std::move(_elements[I]);
    }

protected:
    T _elements[N]; ///< The components, the first at index 0.
};
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief The storage of aest::math::Vector and aest::math::Quaternion: an
 *        array of components with the accessors its size has, `x()` to
 *        `w()`, indexing and contiguous iteration. Specialized for 1 to 4
 *        components.
 * @tparam T The element type
 * @tparam N The number of components, 1 to 4
 */
template <typename T, std::size_t N>
struct Storage;

/**
 * @brief The storage of 1 component.
 * @tparam T The element type
 */
template <typename T>
struct Storage<T, 1> : detail::ElementArray<T, 1>
{
    using detail::ElementArray<T, 1>::ElementArray;

    /** @brief The first component. @return A reference to it. */
    constexpr T& x() { return this->_elements[0]; }
    /** @brief The first component. @return A reference to it. */
    constexpr const T& x() const { return this->_elements[0]; }
};

/**
 * @brief The storage of 2 components.
 * @tparam T The element type
 */
template <typename T>
struct Storage<T, 2> : detail::ElementArray<T, 2>
{
    using detail::ElementArray<T, 2>::ElementArray;

    /** @brief The first component. @return A reference to it. */
    constexpr T& x() { return this->_elements[0]; }
    /** @brief The first component. @return A reference to it. */
    constexpr const T& x() const { return this->_elements[0]; }

    /** @brief The second component. @return A reference to it. */
    constexpr T& y() { return this->_elements[1]; }
    /** @brief The second component. @return A reference to it. */
    constexpr const T& y() const { return this->_elements[1]; }
};

/**
 * @brief The storage of 3 components.
 * @tparam T The element type
 */
template <typename T>
struct Storage<T, 3> : detail::ElementArray<T, 3>
{
    using detail::ElementArray<T, 3>::ElementArray;

    /** @brief The first component. @return A reference to it. */
    constexpr T& x() { return this->_elements[0]; }
    /** @brief The first component. @return A reference to it. */
    constexpr const T& x() const { return this->_elements[0]; }

    /** @brief The second component. @return A reference to it. */
    constexpr T& y() { return this->_elements[1]; }
    /** @brief The second component. @return A reference to it. */
    constexpr const T& y() const { return this->_elements[1]; }

    /** @brief The third component. @return A reference to it. */
    constexpr T& z() { return this->_elements[2]; }
    /** @brief The third component. @return A reference to it. */
    constexpr const T& z() const { return this->_elements[2]; }
};

/**
 * @brief The storage of 4 components.
 * @tparam T The element type
 */
template <typename T>
struct Storage<T, 4> : detail::ElementArray<T, 4>
{
    using detail::ElementArray<T, 4>::ElementArray;

    /** @brief The first component. @return A reference to it. */
    constexpr T& x() { return this->_elements[0]; }
    /** @brief The first component. @return A reference to it. */
    constexpr const T& x() const { return this->_elements[0]; }

    /** @brief The second component. @return A reference to it. */
    constexpr T& y() { return this->_elements[1]; }
    /** @brief The second component. @return A reference to it. */
    constexpr const T& y() const { return this->_elements[1]; }

    /** @brief The third component. @return A reference to it. */
    constexpr T& z() { return this->_elements[2]; }
    /** @brief The third component. @return A reference to it. */
    constexpr const T& z() const { return this->_elements[2]; }

    /** @brief The fourth component. @return A reference to it. */
    constexpr T& w() { return this->_elements[3]; }
    /** @brief The fourth component. @return A reference to it. */
    constexpr const T& w() const { return this->_elements[3]; }
};
} // namespace aest::math
