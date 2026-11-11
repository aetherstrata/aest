/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Swizzle.test.cpp
 * @brief Unit tests for `aest.math:swizzle` and `aest.math:vector_traits`.
 */

#include <catch2/catch_test_macros.hpp>
#include <cstddef>
#include <cstdint>
#include <type_traits>

import aest.math;

using aest::math::Mat2;
using aest::math::Vec2;
using aest::math::Vec2f;
using aest::math::Vec3;
using aest::math::Vec3f;
using aest::math::Vec4f;

namespace
{
#ifdef AEST_MATH_SWIZZLE_LETTERS
using aest::math::W;
using aest::math::X;
using aest::math::Y;
using aest::math::Z;
#else
constexpr std::size_t X = 0; ///< Index of x, as the opt-in aest::math::X.
constexpr std::size_t Y = 1; ///< Index of y, as the opt-in aest::math::Y.
constexpr std::size_t Z = 2; ///< Index of z, as the opt-in aest::math::Z.
constexpr std::size_t W = 3; ///< Index of w, as the opt-in aest::math::W.
#endif

/** @brief A read-only vector type of another library, described through VectorTraits. */
struct Float3
{
    std::array<float,3> values; ///< The components.
};

/** @brief A writable vector type of another library, described through VectorTraits. */
struct Int2
{
    std::int32_t first;  ///< The first component.
    std::int32_t second; ///< The second component.
};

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
constexpr Vec4f make_vector()
{
    return Vec4f{1, 2, 3, 4};
}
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

/** @brief Describes Int2 to aest.math, writable. */
template <>
struct aest::math::VectorTraits<Int2>
{
    using ValueType                   = std::int32_t; ///< The element type.
    static constexpr std::size_t SIZE = 2;            ///< The number of components.

    /**
     * @brief Reads a component.
     * @param[in] vector The vector
     * @param[in] index The index of the component
     * @return The component.
     */
    static constexpr std::int32_t read(const Int2& vector, const std::size_t index)
    {
        return index == 0 ? vector.first : vector.second;
    }

    /**
     * @brief Accesses a component.
     * @param[in] vector The vector
     * @param[in] index The index of the component
     * @return The component.
     */
    static constexpr std::int32_t& write(Int2& vector, const std::size_t index)
    {
        return index == 0 ? vector.first : vector.second;
    }
};

TEST_CASE("swizzles of const vectors read copies in any order", "[math][swizzle]")
{
    constexpr Vec4f vector{1, 2, 3, 4};
    STATIC_REQUIRE(std::is_same_v<decltype(vector.swizzle<Z, Y, X>()), Vec3f>);
    STATIC_REQUIRE(vector.swizzle<Z, Y, X>() == Vec3f{3, 2, 1});
    STATIC_REQUIRE(vector.swizzle<0, 1>() == Vec2f{1, 2});
    STATIC_REQUIRE(vector.swizzle<W, Z, Y, X>() == Vec4f{4, 3, 2, 1});
    STATIC_REQUIRE(vector.swizzle<X, X, Y, Y>() == Vec4f{1, 1, 2, 2});
    STATIC_REQUIRE(swizzle<Y, W>(vector) == Vec2f{2, 4});
    STATIC_REQUIRE(reversed(vector) == Vec3f{3, 2, 1});

    // Smaller vectors swizzle into larger ones, as in GLSL
    constexpr Vec2f small{5, 6};
    STATIC_REQUIRE(small.swizzle<Y, X, Y, X>() == Vec4f{6, 5, 6, 5});
    STATIC_REQUIRE(aest::math::Vec1f{7}.swizzle<X, X, X>() == Vec3f{7});

    // Swizzles of swizzles
    STATIC_REQUIRE(vector.swizzle<X, Y>().swizzle<X, Y, X, Y>() == Vec4f{1, 2, 1, 2});
}

#ifdef AEST_MATH_SWIZZLE_LETTERS
TEST_CASE("swizzle letters name the indices of xyzw, rgba and stpq", "[math][swizzle]")
{
    using namespace aest::math;
    STATIC_REQUIRE(X == 0 && Y == 1 && Z == 2 && W == 3);
    STATIC_REQUIRE(R == 0 && G == 1 && B == 2 && A == 3);
    STATIC_REQUIRE(S == 0 && T == 1 && P == 2 && Q == 3);

    constexpr Vec4f color{1, 2, 3, 4};
    STATIC_REQUIRE(swizzle<B, G, R, A>(color) == Vec4f{3, 2, 1, 4});
    STATIC_REQUIRE(color.swizzle<Q, S>() == Vec2f{4, 1});
}
#endif

TEST_CASE("swizzles pick a copy or a view", "[math][swizzle]")
{
    using aest::math::Swizzle;
    Vec4f vector{1, 2, 3, 4};
    const Vec4f& constant = vector;

    // A non-const lvalue with distinct indices gets a view
    STATIC_REQUIRE(std::is_same_v<decltype(vector.swizzle<X, Z>()), Swizzle<Vec4f, 0, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, Z>(vector)), Swizzle<Vec4f, 0, 2>>);

    // Repeated indices, const vectors and temporaries get a copy
    STATIC_REQUIRE(std::is_same_v<decltype(vector.swizzle<X, X>()), Vec2f>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, X>(vector)), Vec2f>);
    STATIC_REQUIRE(std::is_same_v<decltype(constant.swizzle<X, Z>()), Vec2f>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, Z>(constant)), Vec2f>);
    STATIC_REQUIRE(std::is_same_v<decltype(make_vector().swizzle<X, Y>()), Vec2f>);
    STATIC_REQUIRE(std::is_same_v<decltype(swizzle<X, Y>(make_vector())), Vec2f>);

    // A copy from a temporary outlives it
    const auto copy = make_vector().swizzle<W, X>();
    CHECK(copy == Vec2f{4, 1});
}

TEST_CASE("swizzles of non-const vectors write through", "[math][swizzle]")
{
    Vec4f vector{1, 2, 3, 4};
    vector.swizzle<X, Z>() = Vec2f{9, 8};
    CHECK(vector == Vec4f{9, 2, 8, 4});
    swizzle<W, X>(vector) = {0, 1};
    CHECK(vector == Vec4f{1, 2, 8, 0});
    vector.swizzle<Z, Y, X>() = vector.swizzle<X, Y, Z>();
    CHECK(vector == Vec4f{8, 2, 1, 0});

    // Views of the same vector can be swapped
    Vec2f pair{1, 2};
    pair.swizzle<X, Y>() = pair.swizzle<Y, X>();
    CHECK(pair == Vec2f{2, 1});

    // Compound assignment through a view
    Vec3f point{1, 2, 3};
    point.swizzle<X, Y>() += Vec2f{10, 20};
    CHECK(point == Vec3f{11, 22, 3});
    point.swizzle<Z, Y>() *= 2;
    CHECK(point == Vec3f{11, 44, 6});
    point.swizzle<Y, Z>() -= 4;
    CHECK(point == Vec3f{11, 40, 2});
    point.swizzle<X, Z>() /= Vec2f{11, 2};
    CHECK(point == Vec3f{1, 40, 1});
    point.swizzle<Y, X>()[0] = 7;
    CHECK(point == Vec3f{1, 7, 1});
}

TEST_CASE("integer compound assignment and increments write through views", "[math][swizzle]")
{
    Vec3<std::int32_t> vector{7, 12, 5};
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
    using FloatView = aest::math::Swizzle<Vec3f, 0, 1>;
    STATIC_REQUIRE(!HasRemainder<FloatView>);
    STATIC_REQUIRE(!HasShift<FloatView>);
    STATIC_REQUIRE(HasIncrement<FloatView>);
    STATIC_REQUIRE(HasRemainder<aest::math::Swizzle<Vec3<std::int32_t>, 0, 1>>);
}

TEST_CASE("views work in every operation", "[math][swizzle]")
{
    Vec4f vector{1, 2, 3, 4};
    CHECK(vector.swizzle<X, Y>() * 2 == Vec2f{2, 4});
    CHECK(2 * vector.swizzle<X, Y>() == Vec2f{2, 4});
    CHECK(vector.swizzle<X, Y>() + vector.swizzle<Z, W>() == Vec2f{4, 6});
    CHECK(vector.swizzle<X, Y>() + Vec2f{1, 1} == Vec2f{2, 3});
    CHECK(-vector.swizzle<Y, X>() == Vec2f{-2, -1});
    CHECK(vector.swizzle<X, Y>() == Vec2f{1, 2});
    CHECK(vector.swizzle<X, Y>() != vector.swizzle<Y, X>());
    CHECK(Mat2<>{2} * vector.swizzle<X, Y>() == Vec2f{2, 4});
    CHECK(vector.swizzle<X, Y>() * Mat2<>{3} == Vec2f{3, 6});
    CHECK(aest::math::diagonal(vector.swizzle<X, Y, Z>()) == aest::math::diagonal(Vec3f{1, 2, 3}));

    Vec3<std::int32_t> integers{1, 2, 3};
    CHECK((swizzle<X, Y>(integers) << swizzle<Y, X>(integers)) == Vec2<std::int32_t>{4, 4});
    Vec3<bool> flags{true, false, true};
    CHECK((swizzle<X, Y>(flags) && swizzle<Z, X>(flags)) == Vec2<bool>{true, false});

    // Views convert to vectors, in constructors too
    const Vec2f copy = vector.swizzle<Z, W>();
    CHECK(copy == Vec2f{3, 4});
    CHECK(Vec4f{vector.swizzle<X, Y, Z>(), 0} == Vec4f{1, 2, 3, 0});
    CHECK(Vec3f{vector.swizzle<W, Z, Y>()} == Vec3f{4, 3, 2});

    Vec2f updated{1, 1};
    updated += vector.swizzle<X, Y>();
    CHECK(updated == Vec2f{2, 3});
}

TEST_CASE("swizzles leave vectors tightly packed", "[math][swizzle]")
{
    STATIC_REQUIRE(sizeof(Vec4f) == 4 * sizeof(float));
    STATIC_REQUIRE(sizeof(Vec3<std::uint8_t>) == 3);
    STATIC_REQUIRE(std::is_standard_layout_v<Vec4f>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<Vec3f>);
}

TEST_CASE("types described by VectorTraits take part in operations", "[math][vector_traits]")
{
    using aest::math::VectorLike;
    using aest::math::WritableVectorLike;
    STATIC_REQUIRE(VectorLike<Float3>);
    STATIC_REQUIRE(VectorLike<Vec3f>);
    STATIC_REQUIRE(!VectorLike<float>);
    STATIC_REQUIRE(!VectorLike<Mat2<>>);
    STATIC_REQUIRE(WritableVectorLike<Vec3f>);
    STATIC_REQUIRE(WritableVectorLike<Int2>);
    STATIC_REQUIRE(!WritableVectorLike<Float3>);
    STATIC_REQUIRE(!WritableVectorLike<const Vec3f>);

    constexpr Float3 foreign{{1, 2, 3}};
    STATIC_REQUIRE(Vec3f{1, 1, 1} + foreign == Vec3f{2, 3, 4});
    STATIC_REQUIRE(foreign == Vec3f{1, 2, 3});
    STATIC_REQUIRE(aest::math::Mat3f{2} * foreign == Vec3f{2, 4, 6});
    STATIC_REQUIRE(aest::math::swizzle<Z, X>(foreign) == Vec2f{3, 1});

    Vec3f vector{};
    vector += foreign;
    CHECK(vector == Vec3f{1, 2, 3});

    // A writable foreign type is written through a view
    Int2 pair{1, 2};
    aest::math::swizzle<Y, X>(pair) = Vec2<std::int32_t>{5, 6};
    CHECK(pair.first == 6);
    CHECK(pair.second == 5);
}
