/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Vector.cppm
 * @brief Partition `aest.math:vector`: vectors of 1 to 4 components, GLSL
 *        style, and their component-wise operators.
 */
export module aest.math:vector;

import std;
import :swizzle;
import :vector_members;
import :vector_like;

export namespace aest::math
{
/**
 * @brief An element type with arithmetic: an integer or floating-point type
 *        other than `bool`.
 * @tparam T The type to check
 */
template <typename T>
concept Arithmetic = (std::integral<T> || std::floating_point<T>) && !std::same_as<T, bool>;

/**
 * @brief An integer element type other than `bool`, which has the bitwise
 *        operators and `%`.
 * @tparam T The type to check
 */
template <typename T>
concept Integer = std::integral<T> && !std::same_as<T, bool>;

/**
 * @brief A vector of @p Size components, GLSL style. Defined for sizes 1 to
 *        4, whose components are the members `x`, `y`, `z` and `w`, with
 *        GLSL swizzles through aest::math::SwizzleBase::swizzle() and the
 *        chaining members of aest::math::VectorMembers.
 * @tparam T The element type: arithmetic, or `bool` for the results of
 *           comparisons
 * @tparam Size The number of components, 1 to 4
 */
template <typename T, std::size_t Size>
struct Vector;

/**
 * @brief A vector of 1 component.
 * @tparam T The element type
 */
template <typename T>
struct Vector<T, 1> : VectorMembers<Vector<T, 1>>
{
    T x{}; ///< The first component.

    /** @brief Builds the zero vector. */
    constexpr Vector() = default;

    /**
     * @brief Copies the components from memory, such as an array or a
     *        buffer, `x`.
     * @param[in] values The 1 component, as stored
     */
    explicit constexpr Vector(const std::span<const T, 1> values)
        : x(values[0])
    {}

    /**
     * @brief Builds a vector from its component.
     * @param[in] valueX The x component
     */
    explicit constexpr Vector(const T valueX)
        : x(valueX)
    {}

    /**
     * @brief Converts a vector of another element type or size, keeping its
     *        first component.
     * @tparam U The element type of @p other
     * @tparam OtherSize The size of @p other
     * @param[in] other The vector to convert
     */
    template <typename U, std::size_t OtherSize>
    explicit constexpr Vector(const Vector<U, OtherSize>& other)
        : x(static_cast<T>(other.x))
    {}

    /**
     * @brief Accesses a component by index.
     * @param[in] index The index of the component, 0
     * @return The component.
     */
    constexpr T& operator[]([[maybe_unused]] const std::size_t index) { return x; }

    /**
     * @brief Reads a component by index.
     * @param[in] index The index of the component, 0
     * @return The component.
     */
    constexpr const T& operator[]([[maybe_unused]] const std::size_t index) const { return x; }
};

/**
 * @brief A vector of 2 components.
 * @tparam T The element type
 */
template <typename T>
struct Vector<T, 2> : VectorMembers<Vector<T, 2>>
{
    T x{}; ///< The first component.
    T y{}; ///< The second component.

    /** @brief Builds the zero vector. */
    constexpr Vector() = default;

    /**
     * @brief Copies the components from memory, such as an array or a
     *        buffer, `x` first.
     * @param[in] values The 2 components, as stored
     */
    explicit constexpr Vector(const std::span<const T, 2> values)
        : x(values[0])
        , y(values[1])
    {}

    /**
     * @brief Builds a vector with every component set to @p scalar.
     * @param[in] scalar The value of each component
     */
    explicit constexpr Vector(const T scalar)
        : x(scalar)
        , y(scalar)
    {}

    /**
     * @brief Builds a vector from its components.
     * @param[in] valueX The x component
     * @param[in] valueY The y component
     */
    constexpr Vector(const T valueX, const T valueY)
        : x(valueX)
        , y(valueY)
    {}

    /**
     * @brief Converts a vector of another element type, or truncates a
     *        larger one.
     * @tparam U The element type of @p other
     * @tparam OtherSize The size of @p other, at least 2
     * @param[in] other The vector to convert
     */
    template <typename U, std::size_t OtherSize>
        requires(OtherSize >= 2)
    explicit constexpr Vector(const Vector<U, OtherSize>& other)
        : x(static_cast<T>(other.x))
        , y(static_cast<T>(other.y))
    {}

    /**
     * @brief Accesses a component by index.
     * @param[in] index The index of the component, 0 or 1
     * @return The component.
     */
    constexpr T& operator[](const std::size_t index) { return this->*COMPONENTS[index]; }

    /**
     * @brief Reads a component by index.
     * @param[in] index The index of the component, 0 or 1
     * @return The component.
     */
    constexpr const T& operator[](const std::size_t index) const
    {
        return this->*COMPONENTS[index];
    }

private:
    /** @brief The components in index order, for operator[](). */
    static constexpr T Vector::* COMPONENTS[] = {&Vector::x, &Vector::y};
};

/**
 * @brief A vector of 3 components.
 * @tparam T The element type
 */
template <typename T>
struct Vector<T, 3> : VectorMembers<Vector<T, 3>>
{
    T x{}; ///< The first component.
    T y{}; ///< The second component.
    T z{}; ///< The third component.

    /** @brief Builds the zero vector. */
    constexpr Vector() = default;

    /**
     * @brief Copies the components from memory, such as an array or a
     *        buffer, `x` first.
     * @param[in] values The 3 components, as stored
     */
    explicit constexpr Vector(const std::span<const T, 3> values)
        : x(values[0])
        , y(values[1])
        , z(values[2])
    {}

    /**
     * @brief Builds a vector with every component set to @p scalar.
     * @param[in] scalar The value of each component
     */
    explicit constexpr Vector(const T scalar)
        : x(scalar)
        , y(scalar)
        , z(scalar)
    {}

    /**
     * @brief Builds a vector from its components.
     * @param[in] valueX The x component
     * @param[in] valueY The y component
     * @param[in] valueZ The z component
     */
    constexpr Vector(const T valueX, const T valueY, const T valueZ)
        : x(valueX)
        , y(valueY)
        , z(valueZ)
    {}

    /**
     * @brief Builds a vector from a 2-component vector and a last component.
     * @param[in] xy The x and y components
     * @param[in] valueZ The z component
     */
    constexpr Vector(const Vector<T, 2>& xy, const T valueZ)
        : x(xy.x)
        , y(xy.y)
        , z(valueZ)
    {}

    /**
     * @brief Builds a vector from a first component and a 2-component vector.
     * @param[in] valueX The x component
     * @param[in] yz The y and z components
     */
    constexpr Vector(const T valueX, const Vector<T, 2>& yz)
        : x(valueX)
        , y(yz.x)
        , z(yz.y)
    {}

    /**
     * @brief Converts a vector of another element type, or truncates a
     *        larger one.
     * @tparam U The element type of @p other
     * @tparam OtherSize The size of @p other, at least 3
     * @param[in] other The vector to convert
     */
    template <typename U, std::size_t OtherSize>
        requires(OtherSize >= 3)
    explicit constexpr Vector(const Vector<U, OtherSize>& other)
        : x(static_cast<T>(other.x))
        , y(static_cast<T>(other.y))
        , z(static_cast<T>(other.z))
    {}

    /**
     * @brief Accesses a component by index.
     * @param[in] index The index of the component, 0 to 2
     * @return The component.
     */
    constexpr T& operator[](const std::size_t index) { return this->*COMPONENTS[index]; }

    /**
     * @brief Reads a component by index.
     * @param[in] index The index of the component, 0 to 2
     * @return The component.
     */
    constexpr const T& operator[](const std::size_t index) const
    {
        return this->*COMPONENTS[index];
    }

private:
    /**
     * @brief The components in index order, for operator[]().
     *
     * A table rather than a `switch`: GCC 16.2 at `-O3` vectorizes loops
     * over a `switch` on the index wrongly, such as `m * v`.
     */
    static constexpr T Vector::* COMPONENTS[] = {&Vector::x, &Vector::y, &Vector::z};
};

/**
 * @brief A vector of 4 components.
 * @tparam T The element type
 */
template <typename T>
struct Vector<T, 4> : VectorMembers<Vector<T, 4>>
{
    T x{}; ///< The first component.
    T y{}; ///< The second component.
    T z{}; ///< The third component.
    T w{}; ///< The fourth component.

    /** @brief Builds the zero vector. */
    constexpr Vector() = default;

    /**
     * @brief Copies the components from memory, such as an array or a
     *        buffer, `x` first.
     * @param[in] values The 4 components, as stored
     */
    explicit constexpr Vector(const std::span<const T, 4> values)
        : x(values[0])
        , y(values[1])
        , z(values[2])
        , w(values[3])
    {}

    /**
     * @brief Builds a vector with every component set to @p scalar.
     * @param[in] scalar The value of each component
     */
    explicit constexpr Vector(const T scalar)
        : x(scalar)
        , y(scalar)
        , z(scalar)
        , w(scalar)
    {}

    /**
     * @brief Builds a vector from its components.
     * @param[in] valueX The x component
     * @param[in] valueY The y component
     * @param[in] valueZ The z component
     * @param[in] valueW The w component
     */
    constexpr Vector(const T valueX, const T valueY, const T valueZ, const T valueW)
        : x(valueX)
        , y(valueY)
        , z(valueZ)
        , w(valueW)
    {}

    /**
     * @brief Builds a vector from a 3-component vector and a last component,
     *        such as a point from its position and `w = 1`.
     * @param[in] xyz The x, y and z components
     * @param[in] valueW The w component
     */
    constexpr Vector(const Vector<T, 3>& xyz, const T valueW)
        : x(xyz.x)
        , y(xyz.y)
        , z(xyz.z)
        , w(valueW)
    {}

    /**
     * @brief Builds a vector from a first component and a 3-component vector.
     * @param[in] valueX The x component
     * @param[in] yzw The y, z and w components
     */
    constexpr Vector(const T valueX, const Vector<T, 3>& yzw)
        : x(valueX)
        , y(yzw.x)
        , z(yzw.y)
        , w(yzw.z)
    {}

    /**
     * @brief Builds a vector from two 2-component vectors.
     * @param[in] xy The x and y components
     * @param[in] zw The z and w components
     */
    constexpr Vector(const Vector<T, 2>& xy, const Vector<T, 2>& zw)
        : x(xy.x)
        , y(xy.y)
        , z(zw.x)
        , w(zw.y)
    {}

    /**
     * @brief Builds a vector from a 2-component vector and two last components.
     * @param[in] xy The x and y components
     * @param[in] valueZ The z component
     * @param[in] valueW The w component
     */
    constexpr Vector(const Vector<T, 2>& xy, const T valueZ, const T valueW)
        : x(xy.x)
        , y(xy.y)
        , z(valueZ)
        , w(valueW)
    {}

    /**
     * @brief Builds a vector from a first component, a 2-component vector
     *        and a last component.
     * @param[in] valueX The x component
     * @param[in] yz The y and z components
     * @param[in] valueW The w component
     */
    constexpr Vector(const T valueX, const Vector<T, 2>& yz, const T valueW)
        : x(valueX)
        , y(yz.x)
        , z(yz.y)
        , w(valueW)
    {}

    /**
     * @brief Builds a vector from two first components and a 2-component vector.
     * @param[in] valueX The x component
     * @param[in] valueY The y component
     * @param[in] zw The z and w components
     */
    constexpr Vector(const T valueX, const T valueY, const Vector<T, 2>& zw)
        : x(valueX)
        , y(valueY)
        , z(zw.x)
        , w(zw.y)
    {}

    /**
     * @brief Converts a vector of another element type.
     * @tparam U The element type of @p other
     * @param[in] other The vector to convert
     */
    template <typename U>
    explicit constexpr Vector(const Vector<U, 4>& other)
        : x(static_cast<T>(other.x))
        , y(static_cast<T>(other.y))
        , z(static_cast<T>(other.z))
        , w(static_cast<T>(other.w))
    {}

    /**
     * @brief Accesses a component by index.
     * @param[in] index The index of the component, 0 to 3
     * @return The component.
     */
    constexpr T& operator[](const std::size_t index) { return this->*COMPONENTS[index]; }

    /**
     * @brief Reads a component by index.
     * @param[in] index The index of the component, 0 to 3
     * @return The component.
     */
    constexpr const T& operator[](const std::size_t index) const
    {
        return this->*COMPONENTS[index];
    }

private:
    /**
     * @brief The components in index order, for operator[]().
     *
     * A table rather than a `switch`: GCC 16.2 at `-O3` vectorizes loops
     * over a `switch` on the index wrongly, such as `m * v`.
     */
    static constexpr T Vector::* COMPONENTS[] = {&Vector::x, &Vector::y, &Vector::z, &Vector::w};
};
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief The number of components of an argument, 0 for a scalar.
 * @tparam A The argument type
 * @return SIZE_OF<A> for a vector-like type, otherwise 0.
 */
template <typename A>
consteval std::size_t size_or_zero()
{
    if constexpr (VectorLike<A>)
        return SIZE_OF<A>;
    else
        return 0;
}

/**
 * @brief A component of an argument: the element of a vector-like value,
 *        or a scalar itself, which applies to every component.
 * @tparam A The argument type
 * @param[in] argument The argument
 * @param[in] index The index of the component
 * @return The component.
 */
template <typename A>
constexpr auto component(const A& argument, const std::size_t index)
{
    if constexpr (VectorLike<A>)
        return argument[index];
    else
        return argument;
}

/**
 * @brief Applies a scalar operation component by component, as the
 *        operators and GLSL functions do; a scalar argument applies to every
 *        component, and on scalars alone it is just the operation.
 * @tparam R The element type of the result
 * @tparam Operation A callable taking one component of each argument
 * @tparam A The argument types: scalars and vector-like types of one size
 * @param[in] operation The operation
 * @param[in] arguments The arguments
 * @return `operation(arguments...)` as an @p R when all are scalars,
 *         otherwise the aest::math::Vector of it for each component.
 */
template <typename R, typename Operation, typename... A>
constexpr auto componentwise(const Operation operation, const A&... arguments)
{
    constexpr std::size_t size = std::max({std::size_t{0}, size_or_zero<A>()...});

    if constexpr (size == 0)
    {
        return static_cast<R>(operation(arguments...));
    }
    else
    {
        Vector<R, size> result;
        for (std::size_t index = 0; index < size; ++index)
            result[index] = static_cast<R>(operation(component(arguments, index)...));
        return result;
    }
}

/** @brief Function object for `lhs << rhs`, which `<functional>` lacks. */
struct ShiftLeft
{
    /**
     * @brief Shifts @p lhs left by @p rhs bits.
     * @tparam T The integer type
     * @param[in] lhs The value to shift
     * @param[in] rhs The number of bits
     * @return `lhs << rhs`.
     */
    template <typename T>
    constexpr auto operator()(const T lhs, const T rhs) const
    {
        return lhs << rhs;
    }
};

/** @brief Function object for `lhs >> rhs`, which `<functional>` lacks. */
struct ShiftRight
{
    /**
     * @brief Shifts @p lhs right by @p rhs bits.
     * @tparam T The integer type
     * @param[in] lhs The value to shift
     * @param[in] rhs The number of bits
     * @return `lhs >> rhs`.
     */
    template <typename T>
    constexpr auto operator()(const T lhs, const T rhs) const
    {
        return lhs >> rhs;
    }
};
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief Compares two vector-like values component by component.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return Whether every component of @p lhs equals the one of @p rhs.
 */
template <VectorLike L, VectorLike R>
    requires SameShape<L, R>
constexpr bool operator==(const L& lhs, const R& rhs)
{
    for (std::size_t index = 0; index < SIZE_OF<L>; ++index)
        if (!(lhs[index] == rhs[index]))
            return false;
    return true;
}

/// @name Arithmetic, component-wise operators
/// @{

/**
 * @brief Adds two vector-like values component-wise.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] + rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Arithmetic<ValueTypeOf<L>>)
constexpr VectorOf<L> operator+(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::plus{}, lhs, rhs);
}

/**
 * @brief Adds a scalar to each component.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] + rhs`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator+(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::plus{}, lhs, rhs);
}

/**
 * @brief Adds each component to a scalar.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs + rhs[i]`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator+(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::plus{}, lhs, rhs);
}

/**
 * @brief Subtracts two vector-like values component-wise.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] - rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Arithmetic<ValueTypeOf<L>>)
constexpr VectorOf<L> operator-(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::minus{}, lhs, rhs);
}

/**
 * @brief Subtracts a scalar from each component.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] - rhs`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator-(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::minus{}, lhs, rhs);
}

/**
 * @brief Subtracts each component from a scalar.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs - rhs[i]`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator-(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::minus{}, lhs, rhs);
}

/**
 * @brief Multiplies two vector-like values component-wise.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] * rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Arithmetic<ValueTypeOf<L>>)
constexpr VectorOf<L> operator*(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::multiplies{}, lhs, rhs);
}

/**
 * @brief Multiplies each component by a scalar.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] * rhs`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator*(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::multiplies{}, lhs, rhs);
}

/**
 * @brief Multiplies a scalar by each component.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs * rhs[i]`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator*(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::multiplies{}, lhs, rhs);
}

/**
 * @brief Divides two vector-like values component-wise.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] / rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Arithmetic<ValueTypeOf<L>>)
constexpr VectorOf<L> operator/(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::divides{}, lhs, rhs);
}

/**
 * @brief Divides each component by a scalar.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] / rhs`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator/(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::divides{}, lhs, rhs);
}

/**
 * @brief Divides a scalar by each component.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs / rhs[i]`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator/(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::divides{}, lhs, rhs);
}

/**
 * @brief Copies a vector-like value into a vector.
 * @tparam V The type of @p vector
 * @param[in] vector The value
 * @return The vector of its components.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator+(const V& vector)
{
    return VectorOf<V>{vector};
}

/**
 * @brief Negates each component.
 * @tparam V The type of @p vector
 * @param[in] vector The value
 * @return The vector of `-vector[i]`.
 */
template <VectorLike V>
    requires Arithmetic<ValueTypeOf<V>>
constexpr VectorOf<V> operator-(const V& vector)
{
    return detail::componentwise<ValueTypeOf<V>>(std::negate{}, vector);
}

// Integer: remainder and bitwise

/**
 * @brief Takes the remainder of two integer vector-like values component-wise.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] % rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Integer<ValueTypeOf<L>>)
constexpr VectorOf<L> operator%(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::modulus{}, lhs, rhs);
}

/**
 * @brief Takes the remainder of each component by a scalar.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] % rhs`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator%(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::modulus{}, lhs, rhs);
}

/**
 * @brief Takes the remainder of a scalar by each component.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs % rhs[i]`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator%(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::modulus{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise and of two integer vector-like values component-wise.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] & rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Integer<ValueTypeOf<L>>)
constexpr VectorOf<L> operator&(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::bit_and{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise and of each component with a scalar.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] & rhs`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator&(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::bit_and{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise and of a scalar with each component.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs & rhs[i]`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator&(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::bit_and{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise or of two integer vector-like values component-wise.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] | rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Integer<ValueTypeOf<L>>)
constexpr VectorOf<L> operator|(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::bit_or{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise or of each component with a scalar.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] | rhs`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator|(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::bit_or{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise or of a scalar with each component.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs | rhs[i]`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator|(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::bit_or{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise exclusive or of two integer vector-like values component-wise.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] ^ rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Integer<ValueTypeOf<L>>)
constexpr VectorOf<L> operator^(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::bit_xor{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise exclusive or of each component with a scalar.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] ^ rhs`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator^(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::bit_xor{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise exclusive or of a scalar with each component.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs ^ rhs[i]`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator^(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(std::bit_xor{}, lhs, rhs);
}

/**
 * @brief Shifts left, component-wise, two integer vector-like values.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] << rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Integer<ValueTypeOf<L>>)
constexpr VectorOf<L> operator<<(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(detail::ShiftLeft{}, lhs, rhs);
}

/**
 * @brief Shifts each component left by a number of bits.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] << rhs`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator<<(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(detail::ShiftLeft{}, lhs, rhs);
}

/**
 * @brief Shifts a scalar left by each component.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs << rhs[i]`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator<<(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(detail::ShiftLeft{}, lhs, rhs);
}

/**
 * @brief Shifts right, component-wise, two integer vector-like values.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] >> rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && Integer<ValueTypeOf<L>>)
constexpr VectorOf<L> operator>>(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(detail::ShiftRight{}, lhs, rhs);
}

/**
 * @brief Shifts each component right by a number of bits.
 * @tparam V The type of @p lhs
 * @param[in] lhs The vector-like value
 * @param[in] rhs The scalar, converted to the element type
 * @return The vector of `lhs[i] >> rhs`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator>>(const V& lhs, const ValueTypeOf<V> rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(detail::ShiftRight{}, lhs, rhs);
}

/**
 * @brief Shifts a scalar right by each component.
 * @tparam V The type of @p rhs
 * @param[in] lhs The scalar, converted to the element type
 * @param[in] rhs The vector-like value
 * @return The vector of `lhs >> rhs[i]`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator>>(const ValueTypeOf<V> lhs, const V& rhs)
{
    return detail::componentwise<ValueTypeOf<V>>(detail::ShiftRight{}, lhs, rhs);
}

/**
 * @brief Takes the bitwise complement of each component.
 * @tparam V The type of @p vector, with integer components
 * @param[in] vector The value
 * @return The vector of `~vector[i]`.
 */
template <VectorLike V>
    requires Integer<ValueTypeOf<V>>
constexpr VectorOf<V> operator~(const V& vector)
{
    return detail::componentwise<ValueTypeOf<V>>(std::bit_not{}, vector);
}

/// @}
/// @name Boolean operators
/// @{

/**
 * @brief Takes the logical and of two boolean vector-like values
 *        component-wise; both sides are always evaluated.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] && rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && std::same_as<ValueTypeOf<L>, bool>)
constexpr VectorOf<L> operator&&(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::logical_and{}, lhs, rhs);
}

/**
 * @brief Takes the logical or of two boolean vector-like values
 *        component-wise; both sides are always evaluated.
 * @tparam L The type of @p lhs
 * @tparam R The type of @p rhs, of the same shape
 * @param[in] lhs The left-hand value
 * @param[in] rhs The right-hand value
 * @return The vector of `lhs[i] || rhs[i]`.
 */
template <VectorLike L, VectorLike R>
    requires(SameShape<L, R> && std::same_as<ValueTypeOf<L>, bool>)
constexpr VectorOf<L> operator||(const L& lhs, const R& rhs)
{
    return detail::componentwise<ValueTypeOf<L>>(std::logical_or{}, lhs, rhs);
}

/// @}
/// @name Compound assignment operators
/// @{

/**
 * @brief Adds @p rhs to @p lhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Arithmetic<T>)
constexpr Vector<T, Size>& operator+=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs + rhs;
}

/**
 * @brief Adds @p rhs to @p lhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator+=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs + rhs;
}

/**
 * @brief Subtracts @p rhs from @p lhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Arithmetic<T>)
constexpr Vector<T, Size>& operator-=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs - rhs;
}

/**
 * @brief Subtracts @p rhs from @p lhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator-=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs - rhs;
}

/**
 * @brief Multiplies @p lhs by @p rhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Arithmetic<T>)
constexpr Vector<T, Size>& operator*=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs * rhs;
}

/**
 * @brief Multiplies @p lhs by @p rhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator*=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs * rhs;
}

/**
 * @brief Divides @p lhs by @p rhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Arithmetic<T>)
constexpr Vector<T, Size>& operator/=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs / rhs;
}

/**
 * @brief Divides @p lhs by @p rhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator/=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs / rhs;
}

/**
 * @brief Replaces @p lhs by its remainder by @p rhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Integer<T>)
constexpr Vector<T, Size>& operator%=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs % rhs;
}

/**
 * @brief Replaces @p lhs by its remainder by @p rhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator%=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs % rhs;
}

/**
 * @brief Replaces @p lhs by its bitwise and with @p rhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Integer<T>)
constexpr Vector<T, Size>& operator&=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs & rhs;
}

/**
 * @brief Replaces @p lhs by its bitwise and with @p rhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator&=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs & rhs;
}

/**
 * @brief Replaces @p lhs by its bitwise or with @p rhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Integer<T>)
constexpr Vector<T, Size>& operator|=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs | rhs;
}

/**
 * @brief Replaces @p lhs by its bitwise or with @p rhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator|=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs | rhs;
}

/**
 * @brief Replaces @p lhs by its exclusive or with @p rhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Integer<T>)
constexpr Vector<T, Size>& operator^=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs ^ rhs;
}

/**
 * @brief Replaces @p lhs by its exclusive or with @p rhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator^=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs ^ rhs;
}

/**
 * @brief Shifts @p lhs left by @p rhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Integer<T>)
constexpr Vector<T, Size>& operator<<=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs << rhs;
}

/**
 * @brief Shifts @p lhs left by @p rhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator<<=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs << rhs;
}

/**
 * @brief Shifts @p lhs right by @p rhs, component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam R The type of @p rhs, of the same shape
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other operand
 * @return @p lhs.
 */
template <typename T, std::size_t Size, VectorLike R>
    requires(SameShape<Vector<T, Size>, R> && Integer<T>)
constexpr Vector<T, Size>& operator>>=(Vector<T, Size>& lhs, const R& rhs)
{
    return lhs = lhs >> rhs;
}

/**
 * @brief Shifts @p lhs right by @p rhs on each component; @p rhs is a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The scalar
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator>>=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs >> rhs;
}

/// @}
/// @name Increment and decrement operators
/// @{

/**
 * @brief Adds 1 to each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] vector The vector to update
 * @return @p vector, after the increment.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator++(Vector<T, Size>& vector)
{
    return vector += T{1};
}

/**
 * @brief Subtracts 1 from each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] vector The vector to update
 * @return @p vector, after the decrement.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator--(Vector<T, Size>& vector)
{
    return vector -= T{1};
}

/**
 * @brief Adds 1 to each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] vector The vector to update
 * @return A copy of @p vector from before the increment.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator++(Vector<T, Size>& vector, int)
{
    const Vector<T, Size> previous = vector;
    ++vector;
    return previous;
}

/**
 * @brief Subtracts 1 from each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] vector The vector to update
 * @return A copy of @p vector from before the decrement.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator--(Vector<T, Size>& vector, int)
{
    const Vector<T, Size> previous = vector;
    --vector;
    return previous;
}

/// @}

/**
 * @brief Applies a function to each component of a vector-like value.
 *
 * The element type of the result is what @p function returns, so a
 * predicate gives a `bool` vector: `map(v, [](float c) { return c > 0; })`.
 *
 * @tparam V The vector-like type
 * @tparam F The function type
 * @param[in] vector The value
 * @param[in] function The function, called with each component in order
 * @return The vector of `function(vector[i])`.
 */
template <VectorLike V, typename F>
    requires std::invocable<F&, const ValueTypeOf<V>&>
constexpr Vector<std::remove_cvref_t<std::invoke_result_t<F&, const ValueTypeOf<V>&>>, SIZE_OF<V>>
map(const V& vector, F function)
{
    Vector<std::remove_cvref_t<std::invoke_result_t<F&, const ValueTypeOf<V>&>>, SIZE_OF<V>> result;
    for (std::size_t index = 0; index < SIZE_OF<V>; ++index)
        result[index] = std::invoke(function, vector[index]);
    return result;
}

/// @name Vector aliases
/// @{

/**
 * @brief A vector of 1 component, GLM `vec1`.
 * @tparam T The element type, `float` by default
 */
template <typename T = float>
using Vec1 = Vector<T, 1>;

/**
 * @brief A vector of 2 components, GLM `vec2`.
 * @tparam T The element type, `float` by default
 */
template <typename T = float>
using Vec2 = Vector<T, 2>;

/**
 * @brief A vector of 3 components, GLM `vec3`.
 * @tparam T The element type, `float` by default
 */
template <typename T = float>
using Vec3 = Vector<T, 3>;

/**
 * @brief A vector of 4 components, GLM `vec4`.
 * @tparam T The element type, `float` by default
 */
template <typename T = float>
using Vec4 = Vector<T, 4>;

/** @brief A `float` vector of 1 component. */
using Vec1f = Vec1<float>;
/** @brief A `float` vector of 2 components. */
using Vec2f = Vec2<float>;
/** @brief A `float` vector of 3 components. */
using Vec3f = Vec3<float>;
/** @brief A `float` vector of 4 components. */
using Vec4f = Vec4<float>;

/** @brief A `double` vector of 1 component. */
using Vec1d = Vec1<double>;
/** @brief A `double` vector of 2 components. */
using Vec2d = Vec2<double>;
/** @brief A `double` vector of 3 components. */
using Vec3d = Vec3<double>;
/** @brief A `double` vector of 4 components. */
using Vec4d = Vec4<double>;
/// @}
} // namespace aest::math
