/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Vector.cppm
 * @brief Partition `aest.math:vector`: vectors of 1 to 4 components, GLSL
 *        style, and their component-wise operators.
 */
export module aest.math:vector;

import std;
export import :componentwise;
export import :storage;
import :swizzle;
import :swizzle_members;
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
 * @brief A vector of @p Size components, GLSL style, 1 to 4 of them, read
 *        and written through `x()` to `w()` as the size allows, or `v[i]`.
 *
 * It is a contiguous range of its components. The constructors follow
 * GLSL: one scalar for every component, all of them, or smaller vectors and
 * scalars that add up to the size.
 *
 * @tparam T The element type: arithmetic, or `bool` for the results of
 *           comparisons
 * @tparam Size The number of components, 1 to 4
 */
template <typename T, std::size_t Size>
struct Vector : Storage<T, Size>, detail::SwizzleMembers<Size>
{
    /** @brief Builds the zero vector. */
    constexpr Vector() noexcept = default;

    /**
     * @brief Copies the components from memory, such as an array or a
     *        buffer, `x` first.
     * @param[in] values The components, as stored
     */
    explicit constexpr Vector(const std::span<const T, Size> values) noexcept
        : Vector(values, std::make_index_sequence<Size>{})
    {}

    /**
     * @brief Builds a vector with every component set to @p scalar.
     * @param[in] scalar The value of each component
     */
    explicit constexpr Vector(const T scalar) noexcept
        : Vector(scalar, std::make_index_sequence<Size>{})
    {}

    /**
     * @brief Builds a 2-component vector from its components.
     * @param[in] valueX The x component
     * @param[in] valueY The y component
     */
    constexpr Vector(const T valueX, const T valueY) noexcept
        requires(Size == 2)
        : Storage<T, Size>(valueX, valueY)
    {}

    /**
     * @brief Builds a 3-component vector from its components.
     * @param[in] valueX The x component
     * @param[in] valueY The y component
     * @param[in] valueZ The z component
     */
    constexpr Vector(const T valueX, const T valueY, const T valueZ) noexcept
        requires(Size == 3)
        : Storage<T, Size>(valueX, valueY, valueZ)
    {}

    /**
     * @brief Builds a 3-component vector from `xy` and `z`.
     * @param[in] xy The x and y components
     * @param[in] valueZ The z component
     */
    constexpr Vector(const Vector<T, 2>& xy, const T valueZ) noexcept
        requires(Size == 3)
        : Storage<T, Size>(xy[0], xy[1], valueZ)
    {}

    /**
     * @brief Builds a 3-component vector from `x` and `yz`.
     * @param[in] valueX The x component
     * @param[in] yz The y and z components
     */
    constexpr Vector(const T valueX, const Vector<T, 2>& yz) noexcept
        requires(Size == 3)
        : Storage<T, Size>(valueX, yz[0], yz[1])
    {}

    /**
     * @brief Builds a 4-component vector from its components.
     * @param[in] valueX The x component
     * @param[in] valueY The y component
     * @param[in] valueZ The z component
     * @param[in] valueW The w component
     */
    constexpr Vector(const T valueX, const T valueY, const T valueZ, const T valueW) noexcept
        requires(Size == 4)
        : Storage<T, Size>(valueX, valueY, valueZ, valueW)
    {}

    /**
     * @brief Builds a 4-component vector from `xyz` and `w`.
     * @param[in] xyz The x, y and z components
     * @param[in] valueW The w component
     */
    constexpr Vector(const Vector<T, 3>& xyz, const T valueW) noexcept
        requires(Size == 4)
        : Storage<T, Size>(xyz[0], xyz[1], xyz[2], valueW)
    {}

    /**
     * @brief Builds a 4-component vector from `x` and `yzw`.
     * @param[in] valueX The x component
     * @param[in] yzw The y, z and w components
     */
    constexpr Vector(const T valueX, const Vector<T, 3>& yzw) noexcept
        requires(Size == 4)
        : Storage<T, Size>(valueX, yzw[0], yzw[1], yzw[2])
    {}

    /**
     * @brief Builds a 4-component vector from `xy` and `zw`.
     * @param[in] xy The x and y components
     * @param[in] zw The z and w components
     */
    constexpr Vector(const Vector<T, 2>& xy, const Vector<T, 2>& zw) noexcept
        requires(Size == 4)
        : Storage<T, Size>(xy[0], xy[1], zw[0], zw[1])
    {}

    /**
     * @brief Builds a 4-component vector from `xy`, `z` and `w`.
     * @param[in] xy The x and y components
     * @param[in] valueZ The z component
     * @param[in] valueW The w component
     */
    constexpr Vector(const Vector<T, 2>& xy, const T valueZ, const T valueW) noexcept
        requires(Size == 4)
        : Storage<T, Size>(xy[0], xy[1], valueZ, valueW)
    {}

    /**
     * @brief Builds a 4-component vector from `x`, `yz` and `w`.
     * @param[in] valueX The x component
     * @param[in] yz The y and z components
     * @param[in] valueW The w component
     */
    constexpr Vector(const T valueX, const Vector<T, 2>& yz, const T valueW) noexcept
        requires(Size == 4)
        : Storage<T, Size>(valueX, yz[0], yz[1], valueW)
    {}

    /**
     * @brief Builds a 4-component vector from `x`, `y` and `zw`.
     * @param[in] valueX The x component
     * @param[in] valueY The y component
     * @param[in] zw The z and w components
     */
    constexpr Vector(const T valueX, const T valueY, const Vector<T, 2>& zw) noexcept
        requires(Size == 4)
        : Storage<T, Size>(valueX, valueY, zw[0], zw[1])
    {}

    /**
     * @brief Converts a vector of another element type, or truncates a
     *        larger one, keeping its first components.
     * @tparam U The element type of @p other
     * @tparam OtherSize The size of @p other, at least @p Size
     * @param[in] other The vector to convert
     */
    template <typename U, std::size_t OtherSize>
        requires(OtherSize >= Size)
    explicit constexpr Vector(const Vector<U, OtherSize>& other) noexcept
        : Vector(other, std::make_index_sequence<Size>{})
    {}

    /// @name Members that chain, each the free function of the same name
    /// @{

    /**
     * @brief Squared length, as aest::math::length2().
     * @return The dot product of the vector with itself.
     */
    [[nodiscard]] constexpr T length2() const noexcept
        requires(!std::same_as<T, bool>)
    {
        return detail::pairwise_dot(*this, *this);
    }

    /**
     * @brief Length, as aest::math::length().
     * @return The Euclidean length of the vector.
     */
    [[nodiscard]] inline T length() const noexcept
        requires std::floating_point<T>
    {
        return std::sqrt(length2());
    }

    /**
     * @brief Unit vector, as aest::math::normalize().
     * @return The vector divided by its length.
     */
    [[nodiscard]] inline Vector normalize() const noexcept
        requires std::floating_point<T>
    {
        const T inverse = T{1} / length();
        return detail::componentwise<T>([inverse](const T value)
        {
            return value * inverse;
        }, *this);
    }

    /**
     * @brief Applies a function to each component, as aest::math::map().
     * @tparam F The function type
     * @param[in] function The function, called with each component in order
     * @return The vector of what @p function returns, of that element type.
     */
    template <typename F>
        requires std::invocable<F&, const T&>
    [[nodiscard]] constexpr auto map(F function) const
        noexcept(std::is_nothrow_invocable_v<F&, const T&>)
    {
        Vector<std::remove_cvref_t<std::invoke_result_t<F&, const T&>>, Size> result;
        std::ranges::transform(*this, result.begin(), std::ref(function));
        return result;
    }

    /**
     * @brief Reads components of a const vector or a temporary, as
     *        aest::math::swizzle().
     * @tparam Indices The components to read: 2 to 4, each less than the size
     * @return A vector of the components, in the order of @p Indices.
     */
    template <std::size_t... Indices>
    [[nodiscard]] constexpr auto swizzle() const& noexcept
    {
        return math::swizzle<Indices...>(*this);
    }

    /**
     * @brief Views components of a non-const vector, or reads them when
     *        @p Indices repeat, as aest::math::swizzle().
     * @tparam Indices The components: 2 to 4, each less than the size
     * @return A writable aest::math::Swizzle when @p Indices are all
     *         different, otherwise a vector of the components.
     */
    template <std::size_t... Indices>
    [[nodiscard]] constexpr auto swizzle() & noexcept
    {
        return math::swizzle<Indices...>(*this);
    }

    /**
     * @brief Reads components of a const vector or a temporary, named by
     *        aest::math::letters: `v.swizzle(Z, Y, X)`, which needs no
     *        `.template` in generic code.
     * @tparam Indices The components to read: 2 to 4, each less than the size
     * @return A vector of the components, in the order of @p Indices.
     */
    template <std::size_t... Indices>
        requires(detail::valid_swizzle<Size, Indices...>())
    [[nodiscard]] constexpr auto swizzle(ComponentIndex<Indices>...) const& noexcept
    {
        return math::swizzle<Indices...>(*this);
    }

    /**
     * @brief Views components of a non-const vector, named by
     *        aest::math::letters, or reads them when @p Indices repeat:
     *        `v.swizzle(Z, X) = Vec2<float>{1, 2}`.
     * @tparam Indices The components: 2 to 4, each less than the size
     * @return A writable aest::math::Swizzle when @p Indices are all
     *         different, otherwise a vector of the components.
     */
    template <std::size_t... Indices>
        requires(detail::valid_swizzle<Size, Indices...>())
    [[nodiscard]] constexpr auto swizzle(ComponentIndex<Indices>...) & noexcept
    {
        return math::swizzle<Indices...>(*this);
    }
    /// @}

private:
    /**
     * @brief Copies @p Size elements of a range: the span and conversion
     *        constructors.
     * @tparam R The range type, indexable
     * @tparam Index `0` to `Size - 1`
     * @param[in] values The range
     */
    template <typename R, std::size_t... Index>
    constexpr Vector(const R& values, std::index_sequence<Index...> /*indices*/) noexcept
        : Storage<T, Size>(static_cast<T>(values[Index])...)
    {}

    /**
     * @brief Repeats a scalar: the broadcast constructor.
     * @tparam Index `0` to `Size - 1`
     * @param[in] scalar The value of each component
     */
    template <std::size_t... Index>
    constexpr Vector(const T scalar, std::index_sequence<Index...> /*indices*/) noexcept
        : Storage<T, Size>(((void)Index, scalar)...)
    {}
};

} // namespace aest::math

namespace aest::math::detail
{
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
    [[nodiscard]] constexpr auto operator()(const T lhs, const T rhs) const noexcept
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
    [[nodiscard]] constexpr auto operator()(const T lhs, const T rhs) const noexcept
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
    return std::ranges::equal(lhs, rhs);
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
    const VectorOf<V>& value = vector;
    return value.map(std::move(function));
}

/// @name Vector aliases
/// @{

/**
 * @brief A vector of 2 components, GLM `vec2`.
 * @tparam T The element type
 */
template <typename T>
using Vec2 = Vector<T, 2>;

/**
 * @brief A vector of 3 components, GLM `vec3`.
 * @tparam T The element type
 */
template <typename T>
using Vec3 = Vector<T, 3>;

/**
 * @brief A vector of 4 components, GLM `vec4`.
 * @tparam T The element type
 */
template <typename T>
using Vec4 = Vector<T, 4>;

/// @}
} // namespace aest::math

/**
 * @brief The number of components of aest::math::Vector, for structured
 *        bindings.
 * @tparam T The element type
 * @tparam Size The number of components
 */
template <typename T, std::size_t Size>
struct std::tuple_size<aest::math::Vector<T, Size>> : std::integral_constant<std::size_t, Size>
{};

/**
 * @brief The type of a component of aest::math::Vector, for structured
 *        bindings.
 * @tparam I The index of the component
 * @tparam T The element type
 * @tparam Size The number of components
 */
template <std::size_t I, typename T, std::size_t Size>
struct std::tuple_element<I, aest::math::Vector<T, Size>>
{
    /** @brief The element type. */
    using type = T;
};
