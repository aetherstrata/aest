/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Swizzle.test.cpp
 * @brief Unit tests for `aest.math:swizzle` and `aest.math:shape`.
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
 * @brief A value with the swizzle member zyx(), which needs 3 components.
 * @tparam V The type
 */
template <typename V>
concept HasMemberZyx = requires(V view) { view.zyx(); };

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
    return Vec4{1.F, 2.F, 3.F, 4.F};
}
} // namespace

TEST_CASE("swizzles of const vectors read copies in any order", "[math][swizzle]")
{
    constexpr Vec4 vector{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(std::is_same_v<decltype(vector.zyx()), Vec3<float>>);
    STATIC_REQUIRE(vector.zyx() == Vec3{3.F, 2.F, 1.F});
    STATIC_REQUIRE(vector.xy() == Vec2{1.F, 2.F});
    STATIC_REQUIRE(vector.wzyx() == Vec4{4.F, 3.F, 2.F, 1.F});
    STATIC_REQUIRE(vector.xxyy() == Vec4{1.F, 1.F, 2.F, 2.F});
    STATIC_REQUIRE(swizzle<1, 3>(vector) == Vec2{2.F, 4.F});
    STATIC_REQUIRE(reversed(vector) == Vec3{3.F, 2.F, 1.F});

    // Smaller vectors swizzle into larger ones, as in GLSL
    constexpr Vec2 small{5.F, 6.F};
    STATIC_REQUIRE(small.yxyx() == Vec4{6.F, 5.F, 6.F, 5.F});
    STATIC_REQUIRE(Vector<float, 1>{7}.xxx() == Vec3{7.F});

    // Swizzles of swizzles
    STATIC_REQUIRE(vector.xy().xyxy() == Vec4{1.F, 2.F, 1.F, 2.F});
}

TEST_CASE("each size has the swizzles of the smaller ones", "[math][swizzle]")
{
    // The members of a size come from each smaller size, on vectors and views
    constexpr Vec4 vector{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(vector.xx() == Vec2{1.F, 1.F});
    STATIC_REQUIRE(vector.yx() == Vec2{2.F, 1.F});
    STATIC_REQUIRE(vector.zyx() == Vec3{3.F, 2.F, 1.F});
    STATIC_REQUIRE(vector.wzyx() == Vec4{4.F, 3.F, 2.F, 1.F});
    STATIC_REQUIRE(Vector<float, 1>{7.F}.xxxx() == Vec4{7.F});

    // A view reads its own components, and has only the members of its size
    Vec4 source{1.F, 2.F, 3.F, 4.F};
    CHECK(source.wzy().yx() == Vec2{3.F, 4.F});
    STATIC_REQUIRE(HasMemberZyx<decltype(source.wzy())>);
    STATIC_REQUIRE(!HasMemberZyx<decltype(source.wz())>);
    STATIC_REQUIRE(!HasMemberZyx<Vec2<float>>);
}

TEST_CASE("swizzle letters name the indices of xyzw", "[math][swizzle]")
{
    using namespace letters;
    STATIC_REQUIRE(X == 0 && Y == 1 && Z == 2 && W == 3);
    STATIC_REQUIRE(std::is_same_v<decltype(X), const std::size_t>);

    constexpr Vec4 vector{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(swizzle<W, Z, Y, X>(vector) == vector.wzyx());
}

TEST_CASE("swizzles pick a copy or a view", "[math][swizzle]")
{
    Vec4 vector{1.F, 2.F, 3.F, 4.F};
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
    CHECK(copy == Vec2{4.F, 1.F});
}

TEST_CASE("swizzles of non-const vectors write through", "[math][swizzle]")
{
    Vec4 vector{1.F, 2.F, 3.F, 4.F};
    vector.xz() = Vec2{9.F, 8.F};
    CHECK(vector == Vec4{9.F, 2.F, 8.F, 4.F});
    swizzle<3, 0>(vector) = {0, 1};
    CHECK(vector == Vec4{1.F, 2.F, 8.F, 0.F});
    vector.zyx() = vector.xyz();
    CHECK(vector == Vec4{8.F, 2.F, 1.F, 0.F});

    // Views of the same vector can be swapped
    Vec2 pair{1.F, 2.F};
    pair.xy() = pair.yx();
    CHECK(pair == Vec2{2.F, 1.F});

    // Compound assignment through a view
    Vec3 point{1.F, 2.F, 3.F};
    point.xy() += Vec2{10.F, 20.F};
    CHECK(point == Vec3{11.F, 22.F, 3.F});
    point.zy() *= 2;
    CHECK(point == Vec3{11.F, 44.F, 6.F});
    point.yz() -= 4;
    CHECK(point == Vec3{11.F, 40.F, 2.F});
    point.xz() /= Vec2{11.F, 2.F};
    CHECK(point == Vec3{1.F, 40.F, 1.F});
    point.yx()[0] = 7;
    CHECK(point == Vec3{1.F, 7.F, 1.F});
}

TEST_CASE("integer compound assignment and increments write through views", "[math][swizzle]")
{
    Vec3 vector{7, 12, 5};
    vector.xz() %= 4;
    CHECK(vector == Vec3<std::int32_t>{3, 12, 1});
    vector.yx() &= Vec2<std::int32_t>{4, 1};
    CHECK(vector == Vec3<std::int32_t>{1, 4, 1});
    vector.xy() |= 8;
    CHECK(vector == Vec3<std::int32_t>{9, 12, 1});
    vector.zy() ^= Vec2<std::int32_t>{3, 4};
    CHECK(vector == Vec3<std::int32_t>{9, 8, 2});
    vector.xz() <<= 1;
    CHECK(vector == Vec3<std::int32_t>{18, 8, 4});
    vector.yz() >>= Vec2<std::int32_t>{2, 1};
    CHECK(vector == Vec3<std::int32_t>{18, 2, 2});

    ++vector.xy();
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
    Vec4 vector{1.F, 2.F, 3.F, 4.F};
    CHECK(vector.xy() * 2 == Vec2{2.F, 4.F});
    CHECK(2 * vector.xy() == Vec2{2.F, 4.F});
    CHECK(vector.xy() + vector.zw() == Vec2{4.F, 6.F});
    CHECK(vector.xy() + Vec2{1.F, 1.F} == Vec2{2.F, 3.F});
    CHECK(-vector.yx() == Vec2{-2.F, -1.F});
    CHECK(vector.xy() == Vec2{1.F, 2.F});
    CHECK(vector.xy() != vector.yx());
    CHECK(Mat2{2.F} * vector.xy() == Vec2{2.F, 4.F});
    CHECK(vector.xy() * Mat2{3.F} == Vec2{3.F, 6.F});
    CHECK(diagonal(vector.xyz()) == diagonal(Vec3{1.F, 2.F, 3.F}));

    Vec3 integers{1, 2, 3};
    CHECK((integers.xy() << integers.yx()) == Vec2<std::int32_t>{4, 4});
    Vec3 flags{true, false, true};
    CHECK((flags.xy() && flags.zx()) == Vec2<bool>{true, false});

    // Views convert to vectors, in constructors too
    const Vec2<float> copy = vector.zw();
    CHECK(copy == Vec2{3.F, 4.F});
    CHECK(Vec4<float>{vector.xyz(), 0} == Vec4{1.F, 2.F, 3.F, 0.F});
    CHECK(Vec3<float>{vector.wzy()} == Vec3{4.F, 3.F, 2.F});

    Vec2 updated{1.F, 1.F};
    updated += vector.xy();
    CHECK(updated == Vec2{2.F, 3.F});
}

TEST_CASE("swizzles leave vectors tightly packed", "[math][swizzle]")
{
    STATIC_REQUIRE(sizeof(Vec4<float>) == 4 * sizeof(float));
    STATIC_REQUIRE(sizeof(Vec3<std::uint8_t>) == 3);
    STATIC_REQUIRE(std::is_standard_layout_v<Vec4<float>>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<Vec3<float>>);
}

TEST_CASE("only vectors, their views and the transform marks are vector-like", "[math][shape]")
{
    Vec3 vector{1.F, 2.F, 3.F};
    STATIC_REQUIRE(VectorLike<Vec3<float>>);
    STATIC_REQUIRE(VectorLike<const Vec3<float>&>);
    STATIC_REQUIRE(VectorLike<decltype(vector.xy())>);
    STATIC_REQUIRE(!VectorLike<float>);
    STATIC_REQUIRE(!VectorLike<Mat2<float>>);
    STATIC_REQUIRE(!VectorLike<std::array<float, 3>>);
    STATIC_REQUIRE(VectorLike<Point<float, 3>>);

    // A view of a view views the same vector, folding the indices
    const auto view = vector.zyx();
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<0, 1>(view)), Swizzle<Vec3<float>, 2, 1>>);
    CHECK(swizzle<0, 1>(view) == Vec2{3.F, 2.F});
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<0, 0>(view)), Vec2<float>>);
}

TEST_CASE("swizzle views are ranges that write through", "[math][swizzle]")
{
    Vec4 v{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(std::ranges::random_access_range<decltype(v.zx())>);
    STATIC_REQUIRE(std::ranges::sized_range<decltype(v.zx())>);

    // Visited in the order of the view
    std::vector<float> seen;
    for (const float component : v.wyx())
        seen.push_back(component);
    CHECK(seen == std::vector<float>{4, 2, 1});

    for (float& component : v.zx())
        component *= 10;
    CHECK(v == Vec4{10.F, 2.F, 30.F, 4.F});

    std::ranges::fill(v.yw(), 0.F);
    CHECK(v == Vec4{10.F, 0.F, 30.F, 0.F});

    // The iterator needs the vector, not the view, alive
    const auto it = v.zy().begin();
    CHECK(*it == 30);
    CHECK(it[1] == 0);

    // A const vector or a repeated index gives a copy, a vector range too
    const Vec3 c{1.F, 2.F, 3.F};
    CHECK(std::ranges::max(c.zzx()) == 3);
}

TEST_CASE("swizzle members name the components as in GLSL", "[math][swizzle]")
{
    constexpr Vec4 vector{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(vector.zyx() == Vec3{3.F, 2.F, 1.F});
    STATIC_REQUIRE(vector.zyxw() == Vec4{3.F, 2.F, 1.F, 4.F});
    STATIC_REQUIRE(Vec2{5.F, 6.F}.yxyx() == Vec4{6.F, 5.F, 6.F, 5.F});
    Vec4 mutableVector{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(std::is_same_v<decltype(mutableVector.xz()), Swizzle<Vec4<float>, 0, 2>>);
    mutableVector.wx() = Vec2{0.F, 9.F};
    CHECK(mutableVector == Vec4{9.F, 2.F, 3.F, 0.F});
    STATIC_REQUIRE(sizeof(Vec3<float>) == 3 * sizeof(float));

    // A temporary vector gets a copy
    STATIC_REQUIRE(std::is_same_v<decltype(Vec4<float>{}.xz()), Vec2<float>>);
}

TEST_CASE("swizzle members of views map to the viewed vector", "[math][swizzle]")
{
    Vec4 vector{1.F, 2.F, 3.F, 4.F};
    // Positions in the view map to the viewed vector: xyz then zx picks z, x
    STATIC_REQUIRE(std::is_same_v<decltype(vector.xyz().zx()), Swizzle<Vec4<float>, 2, 0>>);
    CHECK(vector.wzy().zx() == Vec2{2.F, 4.F});
    vector.xyz().zx() = Vec2{9.F, 8.F};
    CHECK(vector == Vec4{8.F, 2.F, 9.F, 4.F});
    const auto view = vector.wz();
    view.yx()       = Vec2{0.F, 7.F};
    CHECK(vector == Vec4{8.F, 2.F, 0.F, 7.F});

    // Repeated components read a copy
    STATIC_REQUIRE(std::is_same_v<decltype(vector.xyz().xxy()), Vec3<float>>);
    CHECK(vector.xyz().xxy() == Vec3{8.F, 8.F, 2.F});
    CHECK(vector.zw().yxx() == Vec3{7.F, 0.F, 0.F});

    // A view of 2 components has only the members of 2 components
    STATIC_REQUIRE(HasMemberZyx<decltype(vector.xyz())>);
    STATIC_REQUIRE(!HasMemberZyx<decltype(vector.zw())>);
}
} // namespace aest::math::tests
