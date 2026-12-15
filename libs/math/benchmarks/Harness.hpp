/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Harness.hpp
 * @brief Shared inputs and measuring loop of the `aest.math` benchmarks.
 *
 * Every benchmark is a function template over a backend, `Aest` or `Glm`,
 * registered once per backend so the two show side by side. Both backends
 * read the same random inputs, cycling through a pool so the compiler cannot
 * fold the operation into a constant.
 */
#pragma once

#include <benchmark/benchmark.h>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/glm.hpp>

import std;
import aest.math;

namespace bench
{
namespace math = aest::math;

/// The number of inputs in each pool, a power of 2 so cycling is a mask.
inline constexpr std::size_t SAMPLE_COUNT = 1024;

/**
 * @brief The `aest.math` backend.
 */
struct Aest
{
    using Vec3 = math::Vec3<float>; ///< 3D vector
    using Vec4 = math::Vec4<float>; ///< 4D vector
    using Mat3 = math::Mat3<float>; ///< 3x3 matrix
    using Mat4 = math::Mat4<float>; ///< 4x4 matrix

    /**
     * @brief Reverses the components, swizzle `zyx`.
     * @param[in] vector The vector
     * @return The reversed copy.
     */
    static Vec3 reverse(const Vec3& vector) { return vector.zyx(); }

    /**
     * @brief A right-handed view matrix, looking up the y axis.
     * @param[in] eye The position of the camera
     * @param[in] center The point looked at
     * @return The view matrix.
     */
    static Mat4 look_at(const Vec3& eye, const Vec3& center)
    {
        return math::look_at(eye, center, Vec3{0, 1, 0});
    }

    /**
     * @brief A right-handed perspective projection, depth 0 to 1.
     * @param[in] nearPlane The distance to the near plane
     * @return The projection matrix.
     */
    static Mat4 perspective(const float nearPlane)
    {
        return math::perspective<math::RightHanded, math::ZeroToOne>(1.F, 1.5F, nearPlane, 100);
    }
};

/**
 * @brief The GLM backend, the reference.
 */
struct Glm
{
    using Vec3 = glm::vec3; ///< 3D vector
    using Vec4 = glm::vec4; ///< 4D vector
    using Mat3 = glm::mat3; ///< 3x3 matrix
    using Mat4 = glm::mat4; ///< 4x4 matrix

    /**
     * @brief Reverses the components, swizzle `zyx`.
     *
     * GLM swizzles need `GLM_FORCE_SWIZZLE`; this is what they expand to.
     * @param[in] vector The vector
     * @return The reversed copy.
     */
    static Vec3 reverse(const Vec3& vector) { return {vector.z, vector.y, vector.x}; }

    /**
     * @brief A right-handed view matrix, looking up the y axis.
     * @param[in] eye The position of the camera
     * @param[in] center The point looked at
     * @return The view matrix.
     */
    static Mat4 look_at(const Vec3& eye, const Vec3& center)
    {
        return glm::lookAtRH(eye, center, Vec3{0, 1, 0});
    }

    /**
     * @brief A right-handed perspective projection, depth 0 to 1.
     * @param[in] nearPlane The distance to the near plane
     * @return The projection matrix.
     */
    static Mat4 perspective(const float nearPlane)
    {
        return glm::perspectiveRH_ZO(1.F, 1.5F, nearPlane, 100.F);
    }
};

/**
 * @brief Builds a value from random floats passed to its constructor.
 *
 * Vectors and matrices of both backends take their elements in the same
 * order, columns first, so equal seeds give equal values.
 * @tparam T The type to build
 * @tparam Indices `0` to the number of elements
 * @param[in,out] generator The random generator
 * @return The value.
 */
template <typename T, std::size_t... Indices>
T make(std::mt19937& generator, std::index_sequence<Indices...> /*indices*/)
{
    // Positive and away from zero: sqrt() and inverse() stay finite
    std::uniform_real_distribution<float> distribution(0.5F, 2.F);
    std::array<float, sizeof...(Indices)> elements{};
    for (float& element : elements)
        element = distribution(generator);
    return T{elements[Indices]...};
}

/**
 * @brief Builds a pool of random values.
 * @tparam T The type of the values
 * @tparam Count The number of elements in each value
 * @param[in] seed The seed of the random generator
 * @return #SAMPLE_COUNT values.
 */
template <typename T, std::size_t Count>
std::vector<T> pool(const std::mt19937::result_type seed)
{
    std::mt19937 generator(seed);
    std::vector<T> values;
    values.reserve(SAMPLE_COUNT);
    for (std::size_t index = 0; index < SAMPLE_COUNT; ++index)
        values.push_back(make<T>(generator, std::make_index_sequence<Count>{}));
    return values;
}

/**
 * @brief The inputs of a backend, the same values for every backend.
 * @tparam Backend `Aest` or `Glm`
 */
template <typename Backend>
struct Samples
{
    std::vector<typename Backend::Vec3> vec3s = pool<typename Backend::Vec3, 3>(1); ///< Vectors
    std::vector<typename Backend::Vec3> otherVec3s =
        pool<typename Backend::Vec3, 3>(7);                                         ///< Vectors
    std::vector<typename Backend::Vec4> vec4s = pool<typename Backend::Vec4, 4>(2); ///< Vectors
    std::vector<typename Backend::Vec4> otherVec4s =
        pool<typename Backend::Vec4, 4>(3);                                          ///< Vectors
    std::vector<typename Backend::Mat3> mat3s = pool<typename Backend::Mat3, 9>(4);  ///< Matrices
    std::vector<typename Backend::Mat4> mat4s = pool<typename Backend::Mat4, 16>(5); ///< Matrices
    std::vector<typename Backend::Mat4> otherMat4s =
        pool<typename Backend::Mat4, 16>(6); ///< Matrices
};

/**
 * @brief The inputs of a backend, built on first use.
 * @tparam Backend `Aest` or `Glm`
 * @return The inputs.
 */
template <typename Backend>
const Samples<Backend>& samples()
{
    static const Samples<Backend> instance;
    return instance;
}

/**
 * @brief Times an operation, one call per iteration on the next inputs.
 * @tparam Operation The operation, callable with one element of each pool
 * @tparam Inputs The element types of the pools
 * @param[in,out] state The benchmark state
 * @param[in] operation The operation
 * @param[in] inputs The pools, of #SAMPLE_COUNT elements each
 */
template <typename Operation, typename... Inputs>
void measure(benchmark::State& state, Operation&& operation, const std::vector<Inputs>&... inputs)
{
    std::size_t index = 0;
    for ([[maybe_unused]] const auto iteration : state)
    {
        auto result = std::forward<Operation>(operation)(inputs[index]...);
        benchmark::DoNotOptimize(result);
        index = (index + 1) & (SAMPLE_COUNT - 1);
    }
    state.SetItemsProcessed(state.iterations());
}

/**
 * @brief Normalizes every vector of a pool.
 * @tparam V The vector type
 * @tparam F The type of @p normalize
 * @param[in] vectors The pool
 * @param[in] normalize The normalizing function of the backend
 * @return The unit vectors.
 */
template <typename V, typename F>
std::vector<V> unit(const std::vector<V>& vectors, F normalize)
{
    std::vector<V> result;
    for (const V& v : vectors)
        result.push_back(normalize(v - V{1.25F}));
    return result;
}

/**
 * @brief The unit directions, for aest: the samples centered and normalized.
 * @return The pool.
 */
inline const std::vector<math::Vec3<float>>& aest_directions()
{
    static const std::vector<math::Vec3<float>> pool =
        unit(samples<Aest>().vec3s, [](const math::Vec3<float>& v)
    {
        return math::normalize(v);
    });
    return pool;
}

/**
 * @brief The same unit directions, for GLM.
 * @return The pool.
 */
inline const std::vector<glm::vec3>& glm_directions()
{
    static const std::vector<glm::vec3> pool = unit(samples<Glm>().vec3s, [](const glm::vec3& v)
    {
        return glm::normalize(v);
    });
    return pool;
}

/**
 * @brief The other unit directions, for aest.
 * @return The pool.
 */
inline const std::vector<math::Vec3<float>>& aest_other_directions()
{
    static const std::vector<math::Vec3<float>> pool =
        unit(samples<Aest>().otherVec3s, [](const math::Vec3<float>& v)
    {
        return math::normalize(v);
    });
    return pool;
}

/**
 * @brief The same other unit directions, for GLM.
 * @return The pool.
 */
inline const std::vector<glm::vec3>& glm_other_directions()
{
    static const std::vector<glm::vec3> pool =
        unit(samples<Glm>().otherVec3s, [](const glm::vec3& v)
    {
        return glm::normalize(v);
    });
    return pool;
}
} // namespace bench
