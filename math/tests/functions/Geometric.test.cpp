/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Geometric.test.cpp
 * @brief Unit tests for `aest.math:geometric` and the vector members that
 *        it calls.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
using Catch::Matchers::WithinRel;

namespace
{
/**
 * @brief Whether length() accepts a value of type @p G.
 * @tparam G The argument type
 */
template <typename G>
concept HasLength = requires(const G& x) { length(x); };

/**
 * @brief Whether cross() accepts arguments of types @p L and @p R.
 * @tparam L The first argument type
 * @tparam R The second argument type
 */
template <typename L, typename R>
concept HasCross = requires(const L& x, const R& y) { cross(x, y); };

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

TEST_CASE("geometric functions take the types GLSL allows", "[math][geometric]")
{
    STATIC_REQUIRE(!HasLength<float>);
    STATIC_REQUIRE(HasLength<Vec3<double>>);
    STATIC_REQUIRE(!HasLength<Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasLength<Vec2<bool>>);

    STATIC_REQUIRE(HasCross<Vec3<float>, Swizzle<Vec4<float>, 0, 1, 2>>);
    STATIC_REQUIRE(HasCross<Vec3<std::int32_t>, Vec3<std::int32_t>>);
    STATIC_REQUIRE(HasCross<Vec2<float>, Vec2<float>>);
    STATIC_REQUIRE(!HasCross<Vec4<float>, Vec4<float>>);
    STATIC_REQUIRE(!HasCross<Vec3<float>, Vec3<double>>);

    STATIC_REQUIRE(std::is_same_v<decltype(dot(Vec3<float>{}, Vec3<float>{})), float>);
    STATIC_REQUIRE(std::is_same_v<decltype(normalize(Vec3<float>{})), Vec3<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(cross(Vec3<float>{}, Vec3<float>{})), Vec3<float>>);
}

TEST_CASE("dot, cross and the squared lengths are constexpr", "[math][geometric]")
{
    STATIC_REQUIRE(dot(Vec3<float>{1, 2, 3}, Vec3<float>{4, -5, 6}) == 12);
    STATIC_REQUIRE(dot(Vec3<std::int32_t>{1, 2, 3}, Vec3<std::int32_t>{1, 1, 1}) == 6);

    STATIC_REQUIRE(cross(Vec3<float>{1, 0, 0}, Vec3<float>{0, 1, 0}) == Vec3<float>{0, 0, 1});
    STATIC_REQUIRE(cross(Vec3<float>{0, 1, 0}, Vec3<float>{1, 0, 0}) == Vec3<float>{0, 0, -1});
    STATIC_REQUIRE(cross(Vec3<std::int32_t>{1, 2, 3}, Vec3<std::int32_t>{4, 5, 6})
                   == Vec3<std::int32_t>{-3, 6, -3});

    STATIC_REQUIRE(length2(Vec2<float>{3, 4}) == 25);
    STATIC_REQUIRE(distance2(Vec2<float>{1, 1}, Vec2<float>{4, 5}) == 25);
    STATIC_REQUIRE(distance2(Vec2<std::int32_t>{1, 1}, Vec2<std::int32_t>{4, 5}) == 25);
}

TEST_CASE("length, distance and normalize", "[math][geometric]")
{
    CHECK(length(Vec2<float>{3, 4}) == 5);
    CHECK(length(Vec3<double>{2, 3, 6}) == 7);
    CHECK(distance(Vec2<float>{1, 1}, Vec2<float>{4, 5}) == 5);

    CHECK(normalize(Vec2<float>{3, 4}) == Vec2<float>{0.6F, 0.8F});
    CHECK_THAT(length(normalize(Vec3<float>{1, 2, 3})), WithinRel(1.F, 1e-6F));

    // Like GLM, the zero vector has no direction
    CHECK(isnan(normalize(Vec3<float>{})) == Vec3<bool>{true, true, true});
}

TEST_CASE("face_forward, reflect and refract follow GLSL", "[math][geometric]")
{
    constexpr Vec3<float> up{0, 1, 0};
    constexpr Vec3<float> down{0, -1, 0};
    STATIC_REQUIRE(face_forward(up, down, up) == up);
    STATIC_REQUIRE(face_forward(up, up, up) == down);

    STATIC_REQUIRE(reflect(Vec2<float>{1, -1}, Vec2<float>{0, 1}) == Vec2<float>{1, 1});
    STATIC_REQUIRE(reflect(Vec3<float>{1, -2, 3}, up) == Vec3<float>{1, 2, 3});

    // Without a change of medium, the ray goes straight on
    const Vec2 incident = normalize(Vec2<float>{1, -1});
    const Vec2 straight = refract(incident, Vec2<float>{0, 1}, 1.F);
    CHECK_THAT(straight.x(), WithinRel(incident.x(), 1e-6F));
    CHECK_THAT(straight.y(), WithinRel(incident.y(), 1e-6F));

    // Into a denser medium, it bends toward the normal: sin θt = η sin θi
    const Vec2 bent = refract(incident, Vec2<float>{0, 1}, 1.F / 1.5F);
    CHECK_THAT(bent.x(), WithinRel(incident.x() / 1.5F, 1e-6F));
    CHECK_THAT(length(bent), WithinRel(1.F, 1e-6F));

    // Past the critical angle, total internal reflection gives zero
    CHECK(refract(incident, Vec2<float>{0, 1}, 1.5F) == Vec2<float>{});
}

TEST_CASE("views work in the geometric functions", "[math][geometric]")
{
    Vec4<float> point{3, 9, 4, 1};
    CHECK(length(point.xz()) == 5);
    CHECK(dot(point.xyz(), Vec3<float>{1, 0, 0}) == 3);
    CHECK(normalize(point.xz()) == Vec2<float>{0.6F, 0.8F});

    // Found by argument-dependent lookup
    CHECK(length(point.xz()) == 5);
    CHECK(cross(Vec3<float>{1, 0, 0}, point.xyz()) == Vec3<float>{0, -4, 9});
}

TEST_CASE("vector members chain as the free functions", "[math][vector]")
{
    STATIC_REQUIRE(Vec2<float>{3, 4}.length2() == 25);
    STATIC_REQUIRE(Vec3<std::int32_t>{1, 2, 2}.length2() == 9);
    CHECK(Vec2<float>{3, 4}.length() == 5);
    CHECK(Vec2<float>{3, 4}.normalize() == Vec2<float>{0.6F, 0.8F});
    CHECK(Vec2<float>{0, 7}.normalize().map([](const float component)
    {
        return component * 2;
    }) == Vec2<float>{0, 2});

    STATIC_REQUIRE(HasNormalizeMember<Vec3<float>>);
    STATIC_REQUIRE(!HasNormalizeMember<Vec3<std::int32_t>>);
    STATIC_REQUIRE(HasLength2Member<Vec3<std::int32_t>>);
    STATIC_REQUIRE(!HasLength2Member<Vec3<bool>>);

    // Views have no members: the free functions take them
    Vec3<float> vector{3, 4, 0};
    STATIC_REQUIRE(!HasNormalizeMember<decltype(vector.xy())>);
    CHECK(normalize(vector.xy()) == Vec2<float>{0.6F, 0.8F});
}

TEST_CASE("the 2D cross product is a signed area", "[math][geometric]")
{
    STATIC_REQUIRE(cross(Vec2<float>{1, 0}, Vec2<float>{0, 1}) == 1);
    STATIC_REQUIRE(cross(Vec2<float>{0, 1}, Vec2<float>{1, 0}) == -1);
    STATIC_REQUIRE(cross(Vec2<float>{2, 4}, Vec2<float>{1, 2}) == 0);
    STATIC_REQUIRE(cross(Vec2<float>{3, 1}, Vec2<float>{1, 2})
                   == cross(Vec3<float>{3, 1, 0}, Vec3<float>{1, 2, 0}).z());
}
} // namespace aest::math::tests
