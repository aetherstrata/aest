/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Vector.cppm
 * @brief Partition `aest.math:vector`: vectors of 1 to 4 components, GLSL
 *        style, and their component-wise operators.
 */
module;
#include <concepts>
#include <cstddef>
#include <functional>
#include <type_traits>
export module aest.math:vector;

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
 *        4, whose components are the members `x`, `y`, `z` and `w`.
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
struct Vector<T, 1>
{
    T x{}; ///< The first component.

    /** @brief Builds the zero vector. */
    constexpr Vector() = default;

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
struct Vector<T, 2>
{
    T x{}; ///< The first component.
    T y{}; ///< The second component.

    /** @brief Builds the zero vector. */
    constexpr Vector() = default;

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
    constexpr T& operator[](const std::size_t index) { return index == 0 ? x : y; }

    /**
     * @brief Reads a component by index.
     * @param[in] index The index of the component, 0 or 1
     * @return The component.
     */
    constexpr const T& operator[](const std::size_t index) const { return index == 0 ? x : y; }
};

/**
 * @brief A vector of 3 components.
 * @tparam T The element type
 */
template <typename T>
struct Vector<T, 3>
{
    T x{}; ///< The first component.
    T y{}; ///< The second component.
    T z{}; ///< The third component.

    /** @brief Builds the zero vector. */
    constexpr Vector() = default;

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
    constexpr T& operator[](const std::size_t index)
    {
        switch (index)
        {
        case 0:
            return x;
        case 1:
            return y;
        default:
            return z;
        }
    }

    /**
     * @brief Reads a component by index.
     * @param[in] index The index of the component, 0 to 2
     * @return The component.
     */
    constexpr const T& operator[](const std::size_t index) const
    {
        switch (index)
        {
        case 0:
            return x;
        case 1:
            return y;
        default:
            return z;
        }
    }
};

/**
 * @brief A vector of 4 components.
 * @tparam T The element type
 */
template <typename T>
struct Vector<T, 4>
{
    T x{}; ///< The first component.
    T y{}; ///< The second component.
    T z{}; ///< The third component.
    T w{}; ///< The fourth component.

    /** @brief Builds the zero vector. */
    constexpr Vector() = default;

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
    constexpr T& operator[](const std::size_t index)
    {
        switch (index)
        {
        case 0:
            return x;
        case 1:
            return y;
        case 2:
            return z;
        default:
            return w;
        }
    }

    /**
     * @brief Reads a component by index.
     * @param[in] index The index of the component, 0 to 3
     * @return The component.
     */
    constexpr const T& operator[](const std::size_t index) const
    {
        switch (index)
        {
        case 0:
            return x;
        case 1:
            return y;
        case 2:
            return z;
        default:
            return w;
        }
    }
};
} // namespace aest::math

namespace aest::math::detail
{
/**
 * @brief Applies an operation to each pair of components of two vectors.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam Operation A callable taking two components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @param[in] operation The operation
 * @return The vector of `operation(lhs[i], rhs[i])`, converted to @p T.
 */
template <typename T, std::size_t Size, typename Operation>
constexpr Vector<T, Size> zip(const Vector<T, Size>& lhs,
                              const Vector<T, Size>& rhs,
                              const Operation operation)
{
    Vector<T, Size> result;
    for (std::size_t index = 0; index < Size; ++index)
        result[index] = static_cast<T>(operation(lhs[index], rhs[index]));
    return result;
}

/**
 * @brief Applies an operation to each component of a vector.
 * @tparam T The element type
 * @tparam Size The number of components
 * @tparam Operation A callable taking one component
 * @param[in] vector The vector
 * @param[in] operation The operation
 * @return The vector of `operation(vector[i])`, converted to @p T.
 */
template <typename T, std::size_t Size, typename Operation>
constexpr Vector<T, Size> map(const Vector<T, Size>& vector, const Operation operation)
{
    Vector<T, Size> result;
    for (std::size_t index = 0; index < Size; ++index)
        result[index] = static_cast<T>(operation(vector[index]));
    return result;
}

/**
 * @brief Builds a vector with every component set to @p scalar, for each size.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] scalar The value of each component
 * @return The vector `(scalar, ..., scalar)`.
 */
template <typename T, std::size_t Size>
constexpr Vector<T, Size> broadcast(const T scalar)
{
    Vector<T, Size> result;
    for (std::size_t index = 0; index < Size; ++index)
        result[index] = scalar;
    return result;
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
 * @brief Compares two vectors component by component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return Whether every component of @p lhs equals the one of @p rhs.
 */
template <typename T, std::size_t Size>
constexpr bool operator==(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    for (std::size_t index = 0; index < Size; ++index)
        if (!(lhs[index] == rhs[index]))
            return false;
    return true;
}

// Arithmetic: vector with vector, component-wise

/**
 * @brief Adds two vectors component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] + rhs[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator+(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::plus<>{});
}

/**
 * @brief Subtracts two vectors component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] - rhs[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator-(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::minus<>{});
}

/**
 * @brief Multiplies two vectors component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] * rhs[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator*(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::multiplies<>{});
}

/**
 * @brief Divides two vectors component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] / rhs[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator/(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::divides<>{});
}

// Arithmetic: vector with scalar

/**
 * @brief Adds a scalar to each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The vector
 * @param[in] rhs The scalar
 * @return The vector of `lhs[i] + rhs`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator+(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs + detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Subtracts a scalar from each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The vector
 * @param[in] rhs The scalar
 * @return The vector of `lhs[i] - rhs`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator-(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs - detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Multiplies each component by a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The vector
 * @param[in] rhs The scalar
 * @return The vector of `lhs[i] * rhs`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator*(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs * detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Divides each component by a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The vector
 * @param[in] rhs The scalar
 * @return The vector of `lhs[i] / rhs`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator/(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs / detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Adds each component to a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The scalar
 * @param[in] rhs The vector
 * @return The vector of `lhs + rhs[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator+(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) + rhs;
}

/**
 * @brief Subtracts each component from a scalar.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The scalar
 * @param[in] rhs The vector
 * @return The vector of `lhs - rhs[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator-(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) - rhs;
}

/**
 * @brief Multiplies a scalar by each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The scalar
 * @param[in] rhs The vector
 * @return The vector of `lhs * rhs[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator*(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) * rhs;
}

/**
 * @brief Divides a scalar by each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] lhs The scalar
 * @param[in] rhs The vector
 * @return The vector of `lhs / rhs[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator/(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) / rhs;
}

// Unary

/**
 * @brief Returns a copy of a vector.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] vector The vector
 * @return @p vector.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator+(const Vector<T, Size>& vector)
{
    return vector;
}

/**
 * @brief Negates each component.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in] vector The vector
 * @return The vector of `-vector[i]`.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size> operator-(const Vector<T, Size>& vector)
{
    return detail::map(vector, std::negate<>{});
}

// Integer: remainder and bitwise, vector with vector

/**
 * @brief Takes the remainder of two integer vectors component-wise.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] % rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator%(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::modulus<>{});
}

/**
 * @brief Takes the bitwise and of two integer vectors component-wise.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] & rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator&(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::bit_and<>{});
}

/**
 * @brief Takes the bitwise or of two integer vectors component-wise.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] | rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator|(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::bit_or<>{});
}

/**
 * @brief Takes the bitwise exclusive or of two integer vectors component-wise.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] ^ rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator^(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::bit_xor<>{});
}

/**
 * @brief Shifts each component left by the matching component of @p rhs.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The vector to shift
 * @param[in] rhs The number of bits for each component
 * @return The vector of `lhs[i] << rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator<<(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, detail::ShiftLeft{});
}

/**
 * @brief Shifts each component right by the matching component of @p rhs.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The vector to shift
 * @param[in] rhs The number of bits for each component
 * @return The vector of `lhs[i] >> rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator>>(const Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return detail::zip(lhs, rhs, detail::ShiftRight{});
}

// Integer: remainder and bitwise, vector with scalar

/**
 * @brief Takes the remainder of each component by a scalar.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The vector
 * @param[in] rhs The scalar
 * @return The vector of `lhs[i] % rhs`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator%(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs % detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Takes the bitwise and of each component with a scalar.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The vector
 * @param[in] rhs The scalar
 * @return The vector of `lhs[i] & rhs`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator&(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs & detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Takes the bitwise or of each component with a scalar.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The vector
 * @param[in] rhs The scalar
 * @return The vector of `lhs[i] | rhs`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator|(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs | detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Takes the bitwise exclusive or of each component with a scalar.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The vector
 * @param[in] rhs The scalar
 * @return The vector of `lhs[i] ^ rhs`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator^(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs ^ detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Shifts each component left by a number of bits.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The vector to shift
 * @param[in] rhs The number of bits
 * @return The vector of `lhs[i] << rhs`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator<<(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs << detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Shifts each component right by a number of bits.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The vector to shift
 * @param[in] rhs The number of bits
 * @return The vector of `lhs[i] >> rhs`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator>>(const Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs >> detail::broadcast<T, Size>(rhs);
}

/**
 * @brief Takes the remainder of a scalar by each component.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The scalar
 * @param[in] rhs The vector
 * @return The vector of `lhs % rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator%(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) % rhs;
}

/**
 * @brief Takes the bitwise and of a scalar with each component.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The scalar
 * @param[in] rhs The vector
 * @return The vector of `lhs & rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator&(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) & rhs;
}

/**
 * @brief Takes the bitwise or of a scalar with each component.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The scalar
 * @param[in] rhs The vector
 * @return The vector of `lhs | rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator|(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) | rhs;
}

/**
 * @brief Takes the bitwise exclusive or of a scalar with each component.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The scalar
 * @param[in] rhs The vector
 * @return The vector of `lhs ^ rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator^(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) ^ rhs;
}

/**
 * @brief Shifts a scalar left by each component.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The value to shift
 * @param[in] rhs The number of bits for each component
 * @return The vector of `lhs << rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator<<(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) << rhs;
}

/**
 * @brief Shifts a scalar right by each component.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] lhs The value to shift
 * @param[in] rhs The number of bits for each component
 * @return The vector of `lhs >> rhs[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator>>(const std::type_identity_t<T> lhs, const Vector<T, Size>& rhs)
{
    return detail::broadcast<T, Size>(lhs) >> rhs;
}

/**
 * @brief Takes the bitwise complement of each component.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in] vector The vector
 * @return The vector of `~vector[i]`.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size> operator~(const Vector<T, Size>& vector)
{
    return detail::map(vector, std::bit_not<>{});
}

// Boolean

/**
 * @brief Takes the logical and of two boolean vectors component-wise; both
 *        sides are always evaluated.
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] && rhs[i]`.
 */
template <std::size_t Size>
constexpr Vector<bool, Size> operator&&(const Vector<bool, Size>& lhs,
                                        const Vector<bool, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::logical_and<>{});
}

/**
 * @brief Takes the logical or of two boolean vectors component-wise; both
 *        sides are always evaluated.
 * @tparam Size The number of components
 * @param[in] lhs The left-hand vector
 * @param[in] rhs The right-hand vector
 * @return The vector of `lhs[i] || rhs[i]`.
 */
template <std::size_t Size>
constexpr Vector<bool, Size> operator||(const Vector<bool, Size>& lhs,
                                        const Vector<bool, Size>& rhs)
{
    return detail::zip(lhs, rhs, std::logical_or<>{});
}

// Compound assignment

/**
 * @brief Adds @p rhs to @p lhs component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The vector to add
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator+=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs + rhs;
}

/**
 * @brief Subtracts @p rhs from @p lhs component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The vector to subtract
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator-=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs - rhs;
}

/**
 * @brief Multiplies @p lhs by @p rhs component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The vector to multiply by
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator*=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs * rhs;
}

/**
 * @brief Divides @p lhs by @p rhs component-wise.
 * @tparam T The element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The vector to divide by
 * @return @p lhs.
 */
template <Arithmetic T, std::size_t Size>
constexpr Vector<T, Size>& operator/=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs / rhs;
}

/**
 * @brief Adds a scalar to each component of @p lhs.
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
 * @brief Subtracts a scalar from each component of @p lhs.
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
 * @brief Multiplies each component of @p lhs by a scalar.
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
 * @brief Divides each component of @p lhs by a scalar.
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
 * @brief Replaces each component of @p lhs by its remainder by @p rhs.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The vector of divisors
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator%=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs % rhs;
}

/**
 * @brief Replaces each component of @p lhs by its bitwise and with @p rhs.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other vector
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator&=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs & rhs;
}

/**
 * @brief Replaces each component of @p lhs by its bitwise or with @p rhs.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other vector
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator|=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs | rhs;
}

/**
 * @brief Replaces each component of @p lhs by its exclusive or with @p rhs.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The other vector
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator^=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs ^ rhs;
}

/**
 * @brief Shifts each component of @p lhs left by the matching one of @p rhs.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The number of bits for each component
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator<<=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs << rhs;
}

/**
 * @brief Shifts each component of @p lhs right by the matching one of @p rhs.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The number of bits for each component
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator>>=(Vector<T, Size>& lhs, const Vector<T, Size>& rhs)
{
    return lhs = lhs >> rhs;
}

/**
 * @brief Replaces each component of @p lhs by its remainder by a scalar.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The divisor
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator%=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs % rhs;
}

/**
 * @brief Replaces each component of @p lhs by its bitwise and with a scalar.
 * @tparam T The integer element type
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
 * @brief Replaces each component of @p lhs by its bitwise or with a scalar.
 * @tparam T The integer element type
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
 * @brief Replaces each component of @p lhs by its exclusive or with a scalar.
 * @tparam T The integer element type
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
 * @brief Shifts each component of @p lhs left by a number of bits.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The number of bits
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator<<=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs << rhs;
}

/**
 * @brief Shifts each component of @p lhs right by a number of bits.
 * @tparam T The integer element type
 * @tparam Size The number of components
 * @param[in,out] lhs The vector to update
 * @param[in] rhs The number of bits
 * @return @p lhs.
 */
template <Integer T, std::size_t Size>
constexpr Vector<T, Size>& operator>>=(Vector<T, Size>& lhs, const std::type_identity_t<T> rhs)
{
    return lhs = lhs >> rhs;
}

// Increment and decrement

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

// Aliases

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
} // namespace aest::math
