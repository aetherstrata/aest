/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Relational.test.cpp
 * @brief Unit tests for `aest.math:relational`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
namespace
{
constexpr float NAN_F    = std::numeric_limits<float>::quiet_NaN();  ///< A NaN.
constexpr float DENORM_F = std::numeric_limits<float>::denorm_min(); ///< Smallest positive float.

/**
 * @brief Whether less_than() accepts arguments of types @p L and @p R.
 * @tparam L The first argument type
 * @tparam R The second argument type
 */
template <typename L, typename R>
concept HasLessThan = requires(const L& x, const R& y) { less_than(x, y); };

/**
 * @brief Whether equal() accepts arguments of types @p L and @p R.
 * @tparam L The first argument type
 * @tparam R The second argument type
 */
template <typename L, typename R>
concept HasEqual = requires(const L& x, const R& y) { equal(x, y); };

/**
 * @brief Whether any() accepts a value of type @p V.
 * @tparam V The argument type
 */
template <typename V>
concept HasAny = requires(const V& vector) { any(vector); };
} // namespace

TEST_CASE("comparisons are component-wise and give bool vectors", "[math][relational]")
{
    constexpr Vec4<float> x{1, 2, 3, 4};
    constexpr Vec4<float> y{4, 2, 2, 5};
    STATIC_REQUIRE(less_than(x, y) == Vec4<bool>{true, false, false, true});
    STATIC_REQUIRE(less_than_equal(x, y) == Vec4<bool>{true, true, false, true});
    STATIC_REQUIRE(greater_than(x, y) == Vec4<bool>{false, false, true, false});
    STATIC_REQUIRE(greater_than_equal(x, y) == Vec4<bool>{false, true, true, false});
    STATIC_REQUIRE(equal(x, y) == Vec4<bool>{false, true, false, false});
    STATIC_REQUIRE(not_equal(x, y) == Vec4<bool>{true, false, true, true});

    STATIC_REQUIRE(less_than(Vec2<std::int32_t>{-1, 1}, Vec2<std::int32_t>{0, 0})
                   == Vec2<bool>{true, false});
    STATIC_REQUIRE(equal(Vec2<bool>{true, false}, Vec2<bool>{true, true})
                   == Vec2<bool>{true, false});

    STATIC_REQUIRE(HasLessThan<Vec3<float>, Vec3<float>>);
    STATIC_REQUIRE(!HasLessThan<Vec2<bool>, Vec2<bool>>);
    STATIC_REQUIRE(!HasLessThan<Vec3<float>, Vec2<float>>);
    STATIC_REQUIRE(!HasLessThan<float, float>);
    STATIC_REQUIRE(HasEqual<Vec2<bool>, Vec2<bool>>);
    STATIC_REQUIRE(!HasEqual<Vec3<float>, Vec3<std::int32_t>>);
}

TEST_CASE("any, all and logical_not reduce and negate bool vectors", "[math][relational]")
{
    STATIC_REQUIRE(any(Vec3<bool>{false, true, false}));
    STATIC_REQUIRE(!any(Vec3<bool>{}));
    STATIC_REQUIRE(all(Vec3<bool>{true, true, true}));
    STATIC_REQUIRE(!all(Vec3<bool>{true, false, true}));
    STATIC_REQUIRE(logical_not(Vec2<bool>{true, false}) == Vec2<bool>{false, true});
    STATIC_REQUIRE(all(less_than(Vec2<float>{1, 2}, Vec2<float>{3, 4})));

    STATIC_REQUIRE(HasAny<Vec2<bool>>);
    STATIC_REQUIRE(!HasAny<Vec2<float>>);
}

TEST_CASE("equal and not_equal take a tolerance, inclusive", "[math][relational]")
{
    STATIC_REQUIRE(equal(1.F, 1.5F, 0.5F));
    STATIC_REQUIRE(!not_equal(1.F, 1.5F, 0.5F));
    STATIC_REQUIRE(not_equal(1.F, 1.6F, 0.5F));
    STATIC_REQUIRE(equal(Vec2<float>{1, 2}, Vec2<float>{1.5F, 3}, 0.5F) == Vec2<bool>{true, false});
    STATIC_REQUIRE(equal(Vec2<float>{1, 2}, Vec2<float>{1.5F, 3}, Vec2<float>{0.25F, 1})
                   == Vec2<bool>{false, true});

    // A double tolerance applies to a float vector, as any scalar would
    STATIC_REQUIRE(all(equal(Vec2<float>{1, 2}, Vec2<float>{1, 2.25F}, 0.5)));

    // Clang refuses to compute a NaN at compile time
    CHECK(!equal(NAN_F, NAN_F, 1.F));
}

TEST_CASE("equal and not_equal take a number of ULPs", "[math][relational]")
{
    constexpr float one = 1.F;
    STATIC_REQUIRE(equal(one, next_float(one, 3), 3));
    STATIC_REQUIRE(!equal(one, next_float(one, 4), 3));
    STATIC_REQUIRE(not_equal(one, next_float(one, 4), 3));
    STATIC_REQUIRE(equal(-0.F, 0.F, 0));
    STATIC_REQUIRE(equal(-DENORM_F, DENORM_F, 2));
    STATIC_REQUIRE(!equal(NAN_F, NAN_F, 100));
    STATIC_REQUIRE(not_equal(NAN_F, NAN_F, 100));
    STATIC_REQUIRE(!equal(one, one, -1));

    STATIC_REQUIRE(equal(Vec2<float>{1, 1}, Vec2<float>{1, next_float(one, 2)}, 1)
                   == Vec2<bool>{true, false});
    STATIC_REQUIRE(
        equal(Vec2<float>{1, 1}, Vec2<float>{1, next_float(one, 2)}, Vec2<std::int32_t>{0, 2})
        == Vec2<bool>{true, true});
}

TEST_CASE("views work in the relational functions", "[math][relational]")
{
    Vec4<float> vector{1, 5, 2, 6};
    CHECK(less_than(vector.xz(), vector.yw()) == Vec2<bool>{true, true});
    CHECK(any(equal(vector.xy(), Vec2<float>{0, 5})));
    CHECK(all(equal(vector.xy(), Vec2<float>{1.25F, 5}, 0.5F)));
}

TEST_CASE("equal and not_equal compare matrices column by column", "[math][relational]")
{
    using Bools = Vec3<bool>;

    constexpr auto a = Matrix<float, 2, 3>::from_rows({1, 2, 3}, {4, 5, 6});
    constexpr auto b = Matrix<float, 2, 3>::from_rows({1, 2.5F, 3}, {4, 5, 7});
    STATIC_REQUIRE(equal(a, b) == Bools{true, false, false});
    STATIC_REQUIRE(not_equal(a, b) == Bools{false, true, true});

    // A tolerance for every column, or one per column
    STATIC_REQUIRE(equal(a, b, 0.5F) == Bools{true, true, false});
    STATIC_REQUIRE(equal(a, b, Vec3<float>{0, 0, 1}) == Bools{true, false, true});
    STATIC_REQUIRE(not_equal(a, b, 0.5F) == Bools{false, false, true});

    // A number of ULPs, likewise
    constexpr auto c = Matrix<float, 2, 3>::from_rows({1, 2, next_float(3.F, 2)}, {4, 5, 6});
    STATIC_REQUIRE(equal(a, c, 1) == Bools{true, true, false});
    STATIC_REQUIRE(equal(a, c, Vec3<std::int32_t>{0, 0, 2}) == Bools{true, true, true});
    STATIC_REQUIRE(not_equal(a, c, 1) == Bools{false, false, true});
}
} // namespace aest::math::tests
