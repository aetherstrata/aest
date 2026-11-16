/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Hash.cppm
 * @brief Partition `aest.math:hash`: `std::hash` for vectors, matrices and
 *        quaternions, GLM's `gtx/hash`, so that they key `std::unordered_map`
 *        and `std::unordered_set`.
 *
 * Each element is hashed with `std::hash` of its type, so the hash agrees
 * with `==`: `0.0` and `-0.0` hash alike. The element hashes are combined in
 * order and mixed, so that permuted components hash apart. Like
 * `std::hash`, the values depend on the standard library.
 */
export module aest.math:hash;

import std;
import :matrix;
import :quaternion;
import :vector;

namespace aest::math::detail
{
/**
 * @brief Mixes the bits of a hash so that each input bit affects them all
 * @note Based on Boost's `hash_mix`.
 * @param[in] value The hash to mix
 * @return The mixed hash.
 */
constexpr std::size_t mix_hash(std::size_t value)
{
    if constexpr (sizeof(std::size_t) >= 8)
    {
        constexpr std::size_t multiplier{0xE984'6AF9'B1A6'15DULL};
        value ^= value >> 32U;
        value *= multiplier;
        value ^= value >> 32U;
        value *= multiplier;
        value ^= value >> 28U;
    }
    else
    {
        value ^= value >> 16U;
        value *= static_cast<std::size_t>(0x21F0'AAADU);
        value ^= value >> 15U;
        value *= static_cast<std::size_t>(0x735A'2D97U);
        value ^= value >> 15U;
    }
    return value;
}

/**
 * @brief Folds the hash of one more element into a running hash
 * @note Based on Boost's `hash_combine`.
 * @param[in] seed The hash of the elements so far
 * @param[in] value The hash of the next element
 * @return The hash of the elements with the next one.
 */
constexpr std::size_t combine_hash(const std::size_t seed, const std::size_t value)
{
    constexpr std::size_t golden{0x9E37'79B9'7F4A'7C15ULL};
    return mix_hash(seed + golden + value);
}

/**
 * @brief Hashes elements in order.
 * @tparam T The element type
 * @param[in] elements The elements
 * @return The combined hash of their `std::hash` values.
 */
template <typename T>
inline std::size_t hash_elements(const std::span<const T> elements)
{
    std::size_t seed = 0;
    for (const T& element : elements)
        seed = combine_hash(seed, std::hash<T>{}(element));
    return seed;
}
} // namespace aest::math::detail

/**
 * @brief Hashes a vector, component by component, `x` first.
 * @tparam T The element type, which `std::hash` takes
 * @tparam Size The number of components
 */
template <typename T, std::size_t Size>
struct std::hash<aest::math::Vector<T, Size>>
{
    /**
     * @brief Hashes a vector.
     * @param[in] vector The vector
     * @return The hash, equal for equal vectors.
     */
    [[nodiscard]] inline std::size_t operator()(
        const aest::math::Vector<T, Size>& vector) const noexcept
    {
        const auto elements = std::bit_cast<std::array<T, Size>>(vector);
        return aest::math::detail::hash_elements(std::span<const T>{elements});
    }
};

/**
 * @brief Hashes a matrix, element by element, column after column.
 * @tparam T The element type, which `std::hash` takes
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 */
template <typename T, std::size_t Rows, std::size_t Columns>
struct std::hash<aest::math::Matrix<T, Rows, Columns>>
{
    /**
     * @brief Hashes a matrix.
     * @param[in] matrix The matrix
     * @return The hash, equal for equal matrices.
     */
    [[nodiscard]] inline std::size_t operator()(
        const aest::math::Matrix<T, Rows, Columns>& matrix) const noexcept
    {
        const auto elements = std::bit_cast<std::array<T, Rows * Columns>>(matrix);
        return aest::math::detail::hash_elements(std::span<const T>{elements});
    }
};

/**
 * @brief Hashes a quaternion, component by component, `x` first as it is
 *        stored.
 * @tparam T The element type
 */
template <typename T>
struct std::hash<aest::math::Quaternion<T>>
{
    /**
     * @brief Hashes a quaternion.
     * @param[in] q The quaternion
     * @return The hash, equal for equal quaternions; `q` and `-q`, the same
     *         rotation, hash apart as they compare unequal.
     */
    [[nodiscard]] inline std::size_t operator()(const aest::math::Quaternion<T>& q) const noexcept
    {
        const auto elements = std::bit_cast<std::array<T, 4>>(q);
        return aest::math::detail::hash_elements(std::span<const T>{elements});
    }
};
