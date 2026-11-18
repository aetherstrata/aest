/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Relational.test.cpp
 * @brief Unit tests for `aest.math:relational`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace math = aest::math;
using math::Vec2;
using math::Vec3;
using math::Vec4;

namespace
{
constexpr float NAN_F    = std::numeric_limits<float>::quiet_NaN();  ///< A NaN.
constexpr float DENORM_F = std::numeric_limits<float>::denorm_min(); ///< Smallest positive float.

/**
 * @brief Whether math::less_than() accepts arguments of types @p L and @p R.
 * @tparam L The first argument type
 * @tparam R The second argument type
 */
template <typename L, typename R>
concept HasLessThan = requires(const L& x, const R& y) { math::less_than(x, y); };

/**
 * @brief Whether math::equal() accepts arguments of types @p L and @p R.
 * @tparam L The first argument type
 * @tparam R The second argument type
 */
template <typename L, typename R>
concept HasEqual = requires(const L& x, const R& y) { math::equal(x, y); };

/**
 * @brief Whether math::any() accepts a value of type @p V.
 * @tparam V The argument type
 */
template <typename V>
concept HasAny = requires(const V& vector) { math::any(vector); };
} // namespace

TEST_CASE("comparisons are component-wise and give bool vectors", "[math][relational]")
{
    constexpr Vec4<float> x{1, 2, 3, 4};
    constexpr Vec4<float> y{4, 2, 2, 5};
    STATIC_REQUIRE(math::less_than(x, y) == Vec4<bool>{true, false, false, true});
    STATIC_REQUIRE(math::less_than_equal(x, y) == Vec4<bool>{true, true, false, true});
    STATIC_REQUIRE(math::greater_than(x, y) == Vec4<bool>{false, false, true, false});
    STATIC_REQUIRE(math::greater_than_equal(x, y) == Vec4<bool>{false, true, true, false});
    STATIC_REQUIRE(math::equal(x, y) == Vec4<bool>{false, true, false, false});
    STATIC_REQUIRE(math::not_equal(x, y) == Vec4<bool>{true, false, true, true});

    STATIC_REQUIRE(math::less_than(Vec2<std::int32_t>{-1, 1}, Vec2<std::int32_t>{0, 0})
                   == Vec2<bool>{true, false});
    STATIC_REQUIRE(math::equal(Vec2<bool>{true, false}, Vec2<bool>{true, true})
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
    STATIC_REQUIRE(math::any(Vec3<bool>{false, true, false}));
    STATIC_REQUIRE(!math::any(Vec3<bool>{}));
    STATIC_REQUIRE(math::all(Vec3<bool>{true, true, true}));
    STATIC_REQUIRE(!math::all(Vec3<bool>{true, false, true}));
    STATIC_REQUIRE(math::logical_not(Vec2<bool>{true, false}) == Vec2<bool>{false, true});
    STATIC_REQUIRE(all(less_than(Vec2<float>{1, 2}, Vec2<float>{3, 4})));

    STATIC_REQUIRE(HasAny<Vec2<bool>>);
    STATIC_REQUIRE(!HasAny<Vec2<float>>);
}

TEST_CASE("equal and not_equal take a tolerance, inclusive", "[math][relational]")
{
    STATIC_REQUIRE(math::equal(1.F, 1.5F, 0.5F));
    STATIC_REQUIRE(!math::not_equal(1.F, 1.5F, 0.5F));
    STATIC_REQUIRE(math::not_equal(1.F, 1.6F, 0.5F));
    STATIC_REQUIRE(math::equal(Vec2<float>{1, 2}, Vec2<float>{1.5F, 3}, 0.5F)
                   == Vec2<bool>{true, false});
    STATIC_REQUIRE(math::equal(Vec2<float>{1, 2}, Vec2<float>{1.5F, 3}, Vec2<float>{0.25F, 1})
                   == Vec2<bool>{false, true});

    // A double tolerance applies to a float vector, as any scalar would
    STATIC_REQUIRE(all(math::equal(Vec2<float>{1, 2}, Vec2<float>{1, 2.25F}, 0.5)));

    // Clang refuses to compute a NaN at compile time
    CHECK(!math::equal(NAN_F, NAN_F, 1.F));
}

TEST_CASE("equal and not_equal take a number of ULPs", "[math][relational]")
{
    constexpr float one = 1.F;
    STATIC_REQUIRE(math::equal(one, math::next_float(one, 3), 3));
    STATIC_REQUIRE(!math::equal(one, math::next_float(one, 4), 3));
    STATIC_REQUIRE(math::not_equal(one, math::next_float(one, 4), 3));
    STATIC_REQUIRE(math::equal(-0.F, 0.F, 0));
    STATIC_REQUIRE(math::equal(-DENORM_F, DENORM_F, 2));
    STATIC_REQUIRE(!math::equal(NAN_F, NAN_F, 100));
    STATIC_REQUIRE(math::not_equal(NAN_F, NAN_F, 100));
    STATIC_REQUIRE(!math::equal(one, one, -1));

    STATIC_REQUIRE(math::equal(Vec2<float>{1, 1}, Vec2<float>{1, math::next_float(one, 2)}, 1)
                   == Vec2<bool>{true, false});
    STATIC_REQUIRE(math::equal(Vec2<float>{1, 1}, Vec2<float>{1, math::next_float(one, 2)},
                               Vec2<std::int32_t>{0, 2})
                   == Vec2<bool>{true, true});
}

TEST_CASE("views work in the relational functions", "[math][relational]")
{
    Vec4<float> vector{1, 5, 2, 6};
    CHECK(math::less_than(vector.swizzle<0, 2>(), vector.swizzle<1, 3>())
          == Vec2<bool>{true, true});
    CHECK(any(equal(math::swizzle<0, 1>(vector), Vec2<float>{0, 5})));
    CHECK(all(math::equal(vector.swizzle<0, 1>(), Vec2<float>{1.25F, 5}, 0.5F)));
}
