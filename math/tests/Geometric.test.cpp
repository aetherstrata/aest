/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Geometric.test.cpp
 * @brief Unit tests for `aest.math:geometric` and the members of
 *        `aest.math:vector_members`.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinRel;
using math::Vec2;
using math::Vec2f;
using math::Vec3;
using math::Vec3d;
using math::Vec3f;
using math::Vec4f;

namespace
{
/** @brief A read-only vector type of another library, described through VectorTraits. */
struct Float3
{
    float values[3]; ///< The components.
};

/**
 * @brief Whether math::length() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasLength = requires(const G& x) { math::length(x); };

/**
 * @brief Whether math::cross() accepts arguments of types @p L and @p R.
 * @tparam L The first argument type
 * @tparam R The second argument type
 */
template <typename L, typename R>
concept HasCross = requires(const L& x, const R& y) { math::cross(x, y); };

/**
 * @brief Whether a value of type @p V has the member `normalize()`.
 * @tparam V The type
 */
template <typename V>
concept HasNormalizeMember = requires(const V& vector) { vector.normalize(); };

/**
 * @brief Whether a value of type @p V has the member `length2()`.
 * @tparam V The type
 */
template <typename V>
concept HasLength2Member = requires(const V& vector) { vector.length2(); };
} // namespace

/** @brief Describes Float3 to aest.math. */
template <>
struct aest::math::VectorTraits<Float3>
{
    using ValueType                   = float; ///< The element type.
    static constexpr std::size_t SIZE = 3;     ///< The number of components.

    /**
     * @brief Reads a component.
     * @param[in] vector The vector
     * @param[in] index The index of the component
     * @return The component.
     */
    static constexpr float read(const Float3& vector, const std::size_t index)
    {
        return vector.values[index];
    }
};

TEST_CASE("geometric functions take the types GLSL allows", "[math][geometric]")
{
    STATIC_REQUIRE(HasLength<float>);
    STATIC_REQUIRE(HasLength<Vec3d>);
    STATIC_REQUIRE(HasLength<Float3>);
    STATIC_REQUIRE(!HasLength<Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasLength<Vec2<bool>>);

    STATIC_REQUIRE(HasCross<Vec3f, Float3>);
    STATIC_REQUIRE(HasCross<Vec3<std::int32_t>, Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasCross<Vec2f, Vec2f>);
    STATIC_REQUIRE(!HasCross<Vec3f, Vec3d>);

    STATIC_REQUIRE(std::is_same_v<decltype(math::dot(Vec3f{}, Float3{})), float>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::normalize(Float3{})), Vec3f>);
    STATIC_REQUIRE(std::is_same_v<decltype(math::cross(Float3{}, Float3{})), Vec3f>);
}

TEST_CASE("dot, cross and the squared lengths are constexpr", "[math][geometric]")
{
    STATIC_REQUIRE(math::dot(Vec3f{1, 2, 3}, Vec3f{4, -5, 6}) == 12);
    STATIC_REQUIRE(math::dot(2.F, 3.F) == 6);
    STATIC_REQUIRE(math::dot(Vec3<std::int32_t>{1, 2, 3}, Vec3<std::int32_t>{1, 1, 1}) == 6);
    STATIC_REQUIRE(math::dot(Float3{{1, 0, 0}}, Vec3f{5, 6, 7}) == 5);

    STATIC_REQUIRE(math::cross(Vec3f{1, 0, 0}, Vec3f{0, 1, 0}) == Vec3f{0, 0, 1});
    STATIC_REQUIRE(math::cross(Vec3f{0, 1, 0}, Vec3f{1, 0, 0}) == Vec3f{0, 0, -1});
    STATIC_REQUIRE(math::cross(Vec3<std::int32_t>{1, 2, 3}, Vec3<std::int32_t>{4, 5, 6})
                   == Vec3<std::int32_t>{-3, 6, -3});

    STATIC_REQUIRE(math::length2(Vec2f{3, 4}) == 25);
    STATIC_REQUIRE(math::length2(-3.0) == 9);
    STATIC_REQUIRE(math::distance2(Vec2f{1, 1}, Vec2f{4, 5}) == 25);
    STATIC_REQUIRE(math::distance2(Vec2<std::int32_t>{1, 1}, Vec2<std::int32_t>{4, 5}) == 25);
}

TEST_CASE("length, distance and normalize", "[math][geometric]")
{
    CHECK(math::length(Vec2f{3, 4}) == 5);
    CHECK(math::length(-2.5F) == 2.5F);
    CHECK(math::length(Vec3d{2, 3, 6}) == 7);
    CHECK(math::distance(Vec2f{1, 1}, Vec2f{4, 5}) == 5);
    CHECK(math::distance(-1.F, 2.F) == 3);

    CHECK(math::normalize(Vec2f{3, 4}) == Vec2f{0.6F, 0.8F});
    CHECK(math::normalize(-4.F) == -1);
    CHECK_THAT(math::length(math::normalize(Vec3f{1, 2, 3})), WithinRel(1.F, 1e-6F));

    // Like GLM, the zero vector has no direction
    CHECK(math::isnan(math::normalize(Vec3f{}).x));
}

TEST_CASE("face_forward, reflect and refract follow GLSL", "[math][geometric]")
{
    constexpr Vec3f up{0, 1, 0};
    constexpr Vec3f down{0, -1, 0};
    STATIC_REQUIRE(math::face_forward(up, down, up) == up);
    STATIC_REQUIRE(math::face_forward(up, up, up) == down);

    STATIC_REQUIRE(math::reflect(Vec2f{1, -1}, Vec2f{0, 1}) == Vec2f{1, 1});
    STATIC_REQUIRE(math::reflect(Vec3f{1, -2, 3}, up) == Vec3f{1, 2, 3});

    // Without a change of medium, the ray goes straight on
    const Vec2f incident = math::normalize(Vec2f{1, -1});
    const Vec2f straight = math::refract(incident, Vec2f{0, 1}, 1.F);
    CHECK_THAT(straight.x, WithinRel(incident.x, 1e-6F));
    CHECK_THAT(straight.y, WithinRel(incident.y, 1e-6F));

    // Into a denser medium, it bends toward the normal: sin θt = η sin θi
    const Vec2f bent = math::refract(incident, Vec2f{0, 1}, 1.F / 1.5F);
    CHECK_THAT(bent.x, WithinRel(incident.x / 1.5F, 1e-6F));
    CHECK_THAT(math::length(bent), WithinRel(1.F, 1e-6F));

    // Past the critical angle, total internal reflection gives zero
    CHECK(math::refract(incident, Vec2f{0, 1}, 1.5F) == Vec2f{});
}

TEST_CASE("views and foreign types work in the geometric functions", "[math][geometric]")
{
    Vec4f point{3, 9, 4, 1};
    CHECK(math::length(math::swizzle<0, 2>(point)) == 5);
    CHECK(math::dot(point.swizzle<0, 1, 2>(), Float3{{1, 0, 0}}) == 3);
    CHECK(math::normalize(Float3{{0, 0, 2}}) == Vec3f{0, 0, 1});

    // Found by argument-dependent lookup
    CHECK(length(point.swizzle<0, 2>()) == 5);
    STATIC_REQUIRE(cross(Vec3f{1, 0, 0}, Float3{{0, 1, 0}}) == Vec3f{0, 0, 1});
}

TEST_CASE("vector members chain the free functions", "[math][vector_members]")
{
    STATIC_REQUIRE(Vec2f{3, 4}.length2() == 25);
    STATIC_REQUIRE(Vec3<std::int32_t>{1, 2, 2}.length2() == 9);
    CHECK(Vec2f{3, 4}.length() == 5);
    CHECK(Vec2f{3, 4}.normalize() == Vec2f{0.6F, 0.8F});
    CHECK(Vec2f{0, 7}.normalize().map([](const float component)
    {
        return component * 2;
    }) == Vec2f{0, 2});

    STATIC_REQUIRE(HasNormalizeMember<Vec3f>);
    STATIC_REQUIRE(!HasNormalizeMember<Vec3<std::int32_t>>);
    STATIC_REQUIRE(HasLength2Member<Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasLength2Member<Vec3<bool>>);

    // Views have no members: the free functions take them
    Vec3f vector{3, 4, 0};
    STATIC_REQUIRE(!HasNormalizeMember<decltype(vector.swizzle<0, 1>())>);
    CHECK(math::normalize(vector.swizzle<0, 1>()) == Vec2f{0.6F, 0.8F});
}
