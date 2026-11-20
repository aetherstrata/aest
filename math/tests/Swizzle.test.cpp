/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Swizzle.test.cpp
 * @brief Unit tests for `aest.math:swizzle` and `aest.math:vector_like`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

namespace aest::math::tests
{
namespace
{
/**
 * @brief Swizzles a vector-like value in generic code, with the free
 *        function that takes any of them.
 * @tparam V The vector-like type
 * @param[in] vector The vector
 * @return Its components in reverse order.
 */
template <typename V>
constexpr auto reversed(const V& vector)
{
    return swizzle<2, 1, 0>(vector);
}

/**
 * @brief A value with the swizzle member bgr(), which needs 3 components.
 * @tparam V The type
 */
template <typename V>
concept HasMemberBgr = requires(V view) { view.bgr(); };

/**
 * @brief A view with the remainder compound assignment.
 * @tparam V The view type
 */
template <typename V>
concept HasRemainder = requires(V view) { view %= 2; };

/**
 * @brief A view with the left-shift compound assignment.
 * @tparam V The view type
 */
template <typename V>
concept HasShift = requires(V view) { view <<= 1; };

/**
 * @brief A view with the prefix increment.
 * @tparam V The view type
 */
template <typename V>
concept HasIncrement = requires(V view) { ++view; };

/**
 * @brief Builds a vector, as a temporary for swizzling.
 * @return The vector (1, 2, 3, 4).
 */
constexpr Vec4<float> make_vector()
{
    return Vec4<float>{1, 2, 3, 4};
}
} // namespace

TEST_CASE("swizzles of const vectors read copies in any order", "[math][swizzle]")
{
    constexpr Vec4<float> vector{1, 2, 3, 4};
    STATIC_REQUIRE(std::is_same_v<decltype(vector.zyx()), Vec3<float>>);
    STATIC_REQUIRE(vector.zyx() == Vec3<float>{3, 2, 1});
    STATIC_REQUIRE(vector.xy() == Vec2<float>{1, 2});
    STATIC_REQUIRE(vector.wzyx() == Vec4<float>{4, 3, 2, 1});
    STATIC_REQUIRE(vector.xxyy() == Vec4<float>{1, 1, 2, 2});
    STATIC_REQUIRE(swizzle<1, 3>(vector) == Vec2<float>{2, 4});
    STATIC_REQUIRE(reversed(vector) == Vec3<float>{3, 2, 1});

    // Smaller vectors swizzle into larger ones, as in GLSL
    constexpr Vec2<float> small{5, 6};
    STATIC_REQUIRE(small.yxyx() == Vec4<float>{6, 5, 6, 5});
    STATIC_REQUIRE(Vector<float, 1>{7}.xxx() == Vec3<float>{7});

    // Swizzles of swizzles
    STATIC_REQUIRE(vector.xy().xyxy() == Vec4<float>{1, 2, 1, 2});
}

TEST_CASE("swizzle letters name the indices of xyzw", "[math][swizzle]")
{
    using namespace letters;
    STATIC_REQUIRE(X == 0 && Y == 1 && Z == 2 && W == 3);
    STATIC_REQUIRE(std::is_same_v<decltype(X), const std::size_t>);

    constexpr Vec4<float> vector{1, 2, 3, 4};
    STATIC_REQUIRE(swizzle<W, Z, Y, X>(vector) == vector.wzyx());
}

TEST_CASE("swizzles pick a copy or a view", "[math][swizzle]")
{
    Vec4<float> vector{1, 2, 3, 4};
    const Vec4<float>& constant = vector;

    // A non-const lvalue with distinct indices gets a view
    STATIC_REQUIRE(std::is_same_v<decltype(vector.xz()), Swizzle<Vec4<float>, 0, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<0, 2>(vector)), Swizzle<Vec4<float>, 0, 2>>);

    // Repeated indices, const vectors and temporaries get a copy
    STATIC_REQUIRE(std::is_same_v<decltype(vector.xx()), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<0, 0>(vector)), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(constant.xz()), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<0, 2>(constant)), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(make_vector().xy()), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<0, 1>(make_vector())), Vec2<float>>);

    // A copy from a temporary outlives it
    const auto copy = make_vector().wx();
    CHECK(copy == Vec2<float>{4, 1});
}

TEST_CASE("swizzles of non-const vectors write through", "[math][swizzle]")
{
    Vec4<float> vector{1, 2, 3, 4};
    vector.xz() = Vec2<float>{9, 8};
    CHECK(vector == Vec4<float>{9, 2, 8, 4});
    swizzle<3, 0>(vector) = {0, 1};
    CHECK(vector == Vec4<float>{1, 2, 8, 0});
    vector.zyx() = vector.xyz();
    CHECK(vector == Vec4<float>{8, 2, 1, 0});

    // Views of the same vector can be swapped
    Vec2<float> pair{1, 2};
    pair.xy() = pair.yx();
    CHECK(pair == Vec2<float>{2, 1});

    // Compound assignment through a view
    Vec3<float> point{1, 2, 3};
    point.xy() += Vec2<float>{10, 20};
    CHECK(point == Vec3<float>{11, 22, 3});
    point.zy() *= 2;
    CHECK(point == Vec3<float>{11, 44, 6});
    point.yz() -= 4;
    CHECK(point == Vec3<float>{11, 40, 2});
    point.xz() /= Vec2<float>{11, 2};
    CHECK(point == Vec3<float>{1, 40, 1});
    point.yx()[0] = 7;
    CHECK(point == Vec3<float>{1, 7, 1});
}

TEST_CASE("integer compound assignment and increments write through views", "[math][swizzle]")
{
    Vec3 vector{7, 12, 5};
    swizzle<0, 2>(vector) %= 4;
    CHECK(vector == Vec3<std::int32_t>{3, 12, 1});
    swizzle<1, 0>(vector) &= Vec2<std::int32_t>{4, 1};
    CHECK(vector == Vec3<std::int32_t>{1, 4, 1});
    swizzle<0, 1>(vector) |= 8;
    CHECK(vector == Vec3<std::int32_t>{9, 12, 1});
    swizzle<2, 1>(vector) ^= Vec2<std::int32_t>{3, 4};
    CHECK(vector == Vec3<std::int32_t>{9, 8, 2});
    swizzle<0, 2>(vector) <<= 1;
    CHECK(vector == Vec3<std::int32_t>{18, 8, 4});
    swizzle<1, 2>(vector) >>= Vec2<std::int32_t>{2, 1};
    CHECK(vector == Vec3<std::int32_t>{18, 2, 2});

    ++swizzle<0, 1>(vector);
    CHECK(vector == Vec3<std::int32_t>{19, 3, 2});
    --vector.zy();
    CHECK(vector == Vec3<std::int32_t>{19, 2, 1});
    CHECK(vector.yz()++ == Vec2<std::int32_t>{2, 1});
    CHECK(vector == Vec3<std::int32_t>{19, 3, 2});
    CHECK(vector.xz()-- == Vec2<std::int32_t>{19, 2});
    CHECK(vector == Vec3<std::int32_t>{18, 3, 1});

    // The integer operators stay off floating-point views
    using FloatView = Swizzle<Vec3<float>, 0, 1>;
    STATIC_REQUIRE(!HasRemainder<FloatView>);
    STATIC_REQUIRE(!HasShift<FloatView>);
    STATIC_REQUIRE(HasIncrement<FloatView>);
    STATIC_REQUIRE(HasRemainder<Swizzle<Vec3<std::int32_t>, 0, 1>>);
}

TEST_CASE("views work in every operation", "[math][swizzle]")
{
    Vec4<float> vector{1, 2, 3, 4};
    CHECK(vector.xy() * 2 == Vec2<float>{2, 4});
    CHECK(2 * vector.xy() == Vec2<float>{2, 4});
    CHECK(vector.xy() + vector.zw() == Vec2<float>{4, 6});
    CHECK(vector.xy() + Vec2<float>{1, 1} == Vec2<float>{2, 3});
    CHECK(-vector.yx() == Vec2<float>{-2, -1});
    CHECK(vector.xy() == Vec2<float>{1, 2});
    CHECK(vector.xy() != vector.yx());
    CHECK(Mat2<float>{2} * vector.xy() == Vec2<float>{2, 4});
    CHECK(vector.xy() * Mat2<float>{3} == Vec2<float>{3, 6});
    CHECK(diagonal(vector.xyz()) == diagonal(Vec3<float>{1, 2, 3}));

    Vec3 integers{1, 2, 3};
    CHECK((swizzle<0, 1>(integers) << swizzle<1, 0>(integers)) == Vec2<std::int32_t>{4, 4});
    Vec3 flags{true, false, true};
    CHECK((swizzle<0, 1>(flags) && swizzle<2, 0>(flags)) == Vec2<bool>{true, false});

    // Views convert to vectors, in constructors too
    const Vec2<float> copy = vector.zw();
    CHECK(copy == Vec2<float>{3, 4});
    CHECK(Vec4<float>{vector.xyz(), 0} == Vec4<float>{1, 2, 3, 0});
    CHECK(Vec3<float>{vector.wzy()} == Vec3<float>{4, 3, 2});

    Vec2<float> updated{1, 1};
    updated += vector.xy();
    CHECK(updated == Vec2<float>{2, 3});
}

TEST_CASE("swizzles leave vectors tightly packed", "[math][swizzle]")
{
    STATIC_REQUIRE(sizeof(Vec4<float>) == 4 * sizeof(float));
    STATIC_REQUIRE(sizeof(Vec3<std::uint8_t>) == 3);
    STATIC_REQUIRE(std::is_standard_layout_v<Vec4<float>>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<Vec3<float>>);
}

TEST_CASE("only vectors, their views and the transform marks are vector-like",
          "[math][vector_like]")
{
    Vec3<float> vector{1, 2, 3};
    STATIC_REQUIRE(VectorLike<Vec3<float>>);
    STATIC_REQUIRE(VectorLike<const Vec3<float>&>);
    STATIC_REQUIRE(VectorLike<decltype(vector.xy())>);
    STATIC_REQUIRE(!VectorLike<float>);
    STATIC_REQUIRE(!VectorLike<Mat2<float>>);
    STATIC_REQUIRE(!VectorLike<std::array<float, 3>>);
    STATIC_REQUIRE(VectorLike<Point<float, 3>>);

    // A view of a view views the same vector, folding the indices
    auto view = vector.zyx();
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<0, 1>(view)), Swizzle<Vec3<float>, 2, 1>>);
    CHECK(swizzle<0, 1>(view) == Vec2<float>{3, 2});
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<0, 0>(view)), Vec2<float>>);
}

TEST_CASE("swizzle views are ranges that write through", "[math][swizzle]")
{
    Vec4<float> v{1, 2, 3, 4};
    STATIC_REQUIRE(std::ranges::random_access_range<decltype(v.zx())>);
    STATIC_REQUIRE(std::ranges::sized_range<decltype(v.zx())>);

    // Visited in the order of the view
    std::vector<float> seen;
    for (const float component : v.wyx())
        seen.push_back(component);
    CHECK(seen == std::vector<float>{4, 2, 1});

    for (float& component : v.zx())
        component *= 10;
    CHECK(v == Vec4<float>{10, 2, 30, 4});

    std::ranges::fill(v.yw(), 0.F);
    CHECK(v == Vec4<float>{10, 0, 30, 0});

    // The iterator needs the vector, not the view, alive
    const auto it = v.zy().begin();
    CHECK(*it == 30);
    CHECK(it[1] == 0);

    // A const vector or a repeated index gives a copy, a vector range too
    const Vec3<float> c{1, 2, 3};
    CHECK(std::ranges::max(c.zzx()) == 3);
}

TEST_CASE("swizzle members name the components as in GLSL", "[math][swizzle]")
{
    constexpr Vec4<float> vector{1, 2, 3, 4};
    STATIC_REQUIRE(vector.zyx() == Vec3<float>{3, 2, 1});
    STATIC_REQUIRE(vector.bgra() == Vec4<float>{3, 2, 1, 4});
    STATIC_REQUIRE(Vec2<float>{5, 6}.yxyx() == Vec4<float>{6, 5, 6, 5});
    Vec4<float> mutableVector{1, 2, 3, 4};
    STATIC_REQUIRE(std::is_same_v<decltype(mutableVector.xz()), Swizzle<Vec4<float>, 0, 2>>);
    mutableVector.wx() = Vec2<float>{0, 9};
    CHECK(mutableVector == Vec4<float>{9, 2, 3, 0});
    STATIC_REQUIRE(sizeof(Vec3<float>) == 3 * sizeof(float));

    // A temporary vector gets a copy
    STATIC_REQUIRE(std::is_same_v<decltype(Vec4<float>{}.xz()), Vec2<float>>);
}

TEST_CASE("swizzle members of views map to the viewed vector", "[math][swizzle]")
{
    Vec4<float> vector{1, 2, 3, 4};
    // Positions in the view map to the viewed vector: xyz then zx picks z, x
    STATIC_REQUIRE(std::is_same_v<decltype(vector.xyz().zx()), Swizzle<Vec4<float>, 2, 0>>);
    CHECK(vector.wzy().zx() == Vec2<float>{2, 4});
    vector.xyz().zx() = Vec2<float>{9, 8};
    CHECK(vector == Vec4<float>{8, 2, 9, 4});
    const auto view = vector.wz();
    view.yx()       = Vec2<float>{0, 7};
    CHECK(vector == Vec4<float>{8, 2, 0, 7});

    // Repeated components read a copy
    STATIC_REQUIRE(std::is_same_v<decltype(vector.xyz().xxy()), Vec3<float>>);
    CHECK(vector.xyz().xxy() == Vec3<float>{8, 8, 2});
    CHECK(vector.zw().grr() == Vec3<float>{7, 0, 0});

    // A view of 2 components has only the members of 2 components
    STATIC_REQUIRE(HasMemberBgr<decltype(vector.xyz())>);
    STATIC_REQUIRE(!HasMemberBgr<decltype(vector.zw())>);
}
} // namespace aest::math::tests
