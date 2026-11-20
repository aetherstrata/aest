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
using letters::W;
using letters::X;
using letters::Y;
using letters::Z;

/**
 * @brief Swizzles a vector in generic code, where a member template would
 *        need `.template`.
 * @tparam V The vector-like type
 * @param[in] vector The vector
 * @return Its components in reverse order.
 */
template <typename V>
constexpr auto reversed(const V& vector)
{
    return swizzle<Z, Y, X>(vector);
}

/**
 * @brief Swizzles a vector with the member and letter arguments in generic
 *        code, which needs no `.template`.
 * @tparam V The vector type
 * @param[in] vector The vector
 * @return Its components in reverse order.
 */
template <typename V>
constexpr auto reversed_member(const V& vector)
{
    return vector.swizzle(Z, Y, X);
}

/**
 * @brief A vector with the member swizzle() of these letters.
 * @tparam V The vector type
 * @tparam Letters The letters, as aest::math::ComponentIndex values
 */
template <typename V, auto... Letters>
concept HasMemberSwizzle = requires(V vector) { vector.swizzle(Letters...); };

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
    STATIC_REQUIRE(std::is_same_v<decltype(vector.swizzle<Z, Y, X>()), Vec3<float>>);
    STATIC_REQUIRE(vector.swizzle<Z, Y, X>() == Vec3<float>{3, 2, 1});
    STATIC_REQUIRE(vector.swizzle<0, 1>() == Vec2<float>{1, 2});
    STATIC_REQUIRE(vector.swizzle<W, Z, Y, X>() == Vec4<float>{4, 3, 2, 1});
    STATIC_REQUIRE(vector.swizzle<X, X, Y, Y>() == Vec4<float>{1, 1, 2, 2});
    STATIC_REQUIRE(swizzle<Y, W>(vector) == Vec2<float>{2, 4});
    STATIC_REQUIRE(reversed(vector) == Vec3<float>{3, 2, 1});

    // Smaller vectors swizzle into larger ones, as in GLSL
    constexpr Vec2<float> small{5, 6};
    STATIC_REQUIRE(small.swizzle<Y, X, Y, X>() == Vec4<float>{6, 5, 6, 5});
    STATIC_REQUIRE(Vector<float, 1>{7}.swizzle<X, X, X>() == Vec3<float>{7});

    // Swizzles of swizzles
    STATIC_REQUIRE(vector.swizzle<X, Y>().swizzle<X, Y, X, Y>() == Vec4<float>{1, 2, 1, 2});
}

TEST_CASE("swizzle letters name the indices of xyzw, rgba and stpq", "[math][swizzle]")
{
    using namespace letters;
    STATIC_REQUIRE(X == 0 && Y == 1 && Z == 2 && W == 3);
    STATIC_REQUIRE(R == 0 && G == 1 && B == 2 && A == 3);
    STATIC_REQUIRE(S == 0 && T == 1 && P == 2 && Q == 3);

    constexpr Vec4<float> color{1, 2, 3, 4};
    STATIC_REQUIRE(swizzle<B, G, R, A>(color) == Vec4<float>{3, 2, 1, 4});
    STATIC_REQUIRE(color.swizzle<Q, S>() == Vec2<float>{4, 1});
}

TEST_CASE("letter arguments swizzle as template arguments do", "[math][swizzle]")
{
    constexpr Vec4<float> vector{1, 2, 3, 4};
    STATIC_REQUIRE(std::is_same_v<decltype(vector.swizzle(Z, Y, X)), Vec3<float>>);
    STATIC_REQUIRE(vector.swizzle(Z, Y, X) == vector.swizzle<Z, Y, X>());
    STATIC_REQUIRE(vector.swizzle(X, X, Y, Y) == Vec4<float>{1, 1, 2, 2});
    STATIC_REQUIRE(vector.swizzle(ComponentIndex<3>{}, ComponentIndex<0>{}) == Vec2<float>{4, 1});
    STATIC_REQUIRE(reversed_member(vector) == Vec3<float>{3, 2, 1});

    // A non-const vector with distinct letters gets a view, as with templates
    Vec4<float> mutableVector{1, 2, 3, 4};
    STATIC_REQUIRE(
        std::is_same_v<decltype(mutableVector.swizzle(X, Z)), Swizzle<Vec4<float>, 0, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(mutableVector.swizzle(X, X)), Vec2<float>>);
    mutableVector.swizzle(X, Z) = Vec2<float>{9, 8};
    mutableVector.swizzle(W, Y) = {0, 7};
    CHECK(mutableVector == Vec4<float>{9, 7, 8, 0});

    // Out-of-range letters are rejected at overload resolution
    STATIC_REQUIRE(HasMemberSwizzle<Vec2<float>, X, Y>);
    STATIC_REQUIRE(!HasMemberSwizzle<Vec2<float>, X, Z>);
    STATIC_REQUIRE(!HasMemberSwizzle<const Vec2<float>&, X, Z>);
    STATIC_REQUIRE(!HasMemberSwizzle<Vec4<float>, X>);
}

TEST_CASE("swizzles pick a copy or a view", "[math][swizzle]")
{
    Vec4<float> vector{1, 2, 3, 4};
    const Vec4<float>& constant = vector;

    // A non-const lvalue with distinct indices gets a view
    STATIC_REQUIRE(std::is_same_v<decltype(vector.swizzle<X, Z>()), Swizzle<Vec4<float>, 0, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, Z>(vector)), Swizzle<Vec4<float>, 0, 2>>);

    // Repeated indices, const vectors and temporaries get a copy
    STATIC_REQUIRE(std::is_same_v<decltype(vector.swizzle<X, X>()), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, X>(vector)), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(constant.swizzle<X, Z>()), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, Z>(constant)), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(make_vector().swizzle<X, Y>()), Vec2<float>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, Y>(make_vector())), Vec2<float>>);

    // A copy from a temporary outlives it
    const auto copy = make_vector().swizzle<W, X>();
    CHECK(copy == Vec2<float>{4, 1});
}

TEST_CASE("swizzles of non-const vectors write through", "[math][swizzle]")
{
    Vec4<float> vector{1, 2, 3, 4};
    vector.swizzle<X, Z>() = Vec2<float>{9, 8};
    CHECK(vector == Vec4<float>{9, 2, 8, 4});
    swizzle<W, X>(vector) = {0, 1};
    CHECK(vector == Vec4<float>{1, 2, 8, 0});
    vector.swizzle<Z, Y, X>() = vector.swizzle<X, Y, Z>();
    CHECK(vector == Vec4<float>{8, 2, 1, 0});

    // Views of the same vector can be swapped
    Vec2<float> pair{1, 2};
    pair.swizzle<X, Y>() = pair.swizzle<Y, X>();
    CHECK(pair == Vec2<float>{2, 1});

    // Compound assignment through a view
    Vec3<float> point{1, 2, 3};
    point.swizzle<X, Y>() += Vec2<float>{10, 20};
    CHECK(point == Vec3<float>{11, 22, 3});
    point.swizzle<Z, Y>() *= 2;
    CHECK(point == Vec3<float>{11, 44, 6});
    point.swizzle<Y, Z>() -= 4;
    CHECK(point == Vec3<float>{11, 40, 2});
    point.swizzle<X, Z>() /= Vec2<float>{11, 2};
    CHECK(point == Vec3<float>{1, 40, 1});
    point.swizzle<Y, X>()[0] = 7;
    CHECK(point == Vec3<float>{1, 7, 1});
}

TEST_CASE("integer compound assignment and increments write through views", "[math][swizzle]")
{
    Vec3 vector{7, 12, 5};
    swizzle<X, Z>(vector) %= 4;
    CHECK(vector == Vec3<std::int32_t>{3, 12, 1});
    swizzle<Y, X>(vector) &= Vec2<std::int32_t>{4, 1};
    CHECK(vector == Vec3<std::int32_t>{1, 4, 1});
    swizzle<X, Y>(vector) |= 8;
    CHECK(vector == Vec3<std::int32_t>{9, 12, 1});
    swizzle<Z, Y>(vector) ^= Vec2<std::int32_t>{3, 4};
    CHECK(vector == Vec3<std::int32_t>{9, 8, 2});
    swizzle<X, Z>(vector) <<= 1;
    CHECK(vector == Vec3<std::int32_t>{18, 8, 4});
    swizzle<Y, Z>(vector) >>= Vec2<std::int32_t>{2, 1};
    CHECK(vector == Vec3<std::int32_t>{18, 2, 2});

    ++swizzle<X, Y>(vector);
    CHECK(vector == Vec3<std::int32_t>{19, 3, 2});
    --vector.swizzle<Z, Y>();
    CHECK(vector == Vec3<std::int32_t>{19, 2, 1});
    CHECK(vector.swizzle<Y, Z>()++ == Vec2<std::int32_t>{2, 1});
    CHECK(vector == Vec3<std::int32_t>{19, 3, 2});
    CHECK(vector.swizzle<X, Z>()-- == Vec2<std::int32_t>{19, 2});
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
    CHECK(vector.swizzle<X, Y>() * 2 == Vec2<float>{2, 4});
    CHECK(2 * vector.swizzle<X, Y>() == Vec2<float>{2, 4});
    CHECK(vector.swizzle<X, Y>() + vector.swizzle<Z, W>() == Vec2<float>{4, 6});
    CHECK(vector.swizzle<X, Y>() + Vec2<float>{1, 1} == Vec2<float>{2, 3});
    CHECK(-vector.swizzle<Y, X>() == Vec2<float>{-2, -1});
    CHECK(vector.swizzle<X, Y>() == Vec2<float>{1, 2});
    CHECK(vector.swizzle<X, Y>() != vector.swizzle<Y, X>());
    CHECK(Mat2<float>{2} * vector.swizzle<X, Y>() == Vec2<float>{2, 4});
    CHECK(vector.swizzle<X, Y>() * Mat2<float>{3} == Vec2<float>{3, 6});
    CHECK(diagonal(vector.swizzle<X, Y, Z>()) == diagonal(Vec3<float>{1, 2, 3}));

    Vec3 integers{1, 2, 3};
    CHECK((swizzle<X, Y>(integers) << swizzle<Y, X>(integers)) == Vec2<std::int32_t>{4, 4});
    Vec3 flags{true, false, true};
    CHECK((swizzle<X, Y>(flags) && swizzle<Z, X>(flags)) == Vec2<bool>{true, false});

    // Views convert to vectors, in constructors too
    const Vec2<float> copy = vector.swizzle<Z, W>();
    CHECK(copy == Vec2<float>{3, 4});
    CHECK(Vec4<float>{vector.swizzle<X, Y, Z>(), 0} == Vec4<float>{1, 2, 3, 0});
    CHECK(Vec3<float>{vector.swizzle<W, Z, Y>()} == Vec3<float>{4, 3, 2});

    Vec2<float> updated{1, 1};
    updated += vector.swizzle<X, Y>();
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
    STATIC_REQUIRE(VectorLike<decltype(vector.swizzle<X, Y>())>);
    STATIC_REQUIRE(!VectorLike<float>);
    STATIC_REQUIRE(!VectorLike<Mat2<float>>);
    STATIC_REQUIRE(!VectorLike<std::array<float, 3>>);
    STATIC_REQUIRE(VectorLike<Point<float, 3>>);

    // A view of a view reads a copy
    auto view = vector.swizzle<Z, Y, X>();
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, Y>(view)), Vec2<float>>);
    CHECK(swizzle<X, Y>(view) == Vec2<float>{3, 2});
}

TEST_CASE("swizzle views are ranges that write through", "[math][swizzle]")
{
    Vec4<float> v{1, 2, 3, 4};
    STATIC_REQUIRE(std::ranges::random_access_range<decltype(v.swizzle<Z, X>())>);
    STATIC_REQUIRE(std::ranges::sized_range<decltype(v.swizzle<Z, X>())>);

    // Visited in the order of the view
    std::vector<float> seen;
    for (const float component : v.swizzle<W, Y, X>())
        seen.push_back(component);
    CHECK(seen == std::vector<float>{4, 2, 1});

    for (float& component : v.swizzle<Z, X>())
        component *= 10;
    CHECK(v == Vec4<float>{10, 2, 30, 4});

    std::ranges::fill(v.swizzle<Y, W>(), 0.F);
    CHECK(v == Vec4<float>{10, 0, 30, 0});

    // The iterator needs the vector, not the view, alive
    const auto it = v.swizzle<Z, Y>().begin();
    CHECK(*it == 30);
    CHECK(it[1] == 0);

    // A const vector or a repeated index gives a copy, a vector range too
    const Vec3<float> c{1, 2, 3};
    CHECK(std::ranges::max(c.swizzle<Z, Z, X>()) == 3);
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
