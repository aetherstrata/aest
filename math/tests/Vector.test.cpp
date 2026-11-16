/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Vector.test.cpp
 * @brief Unit tests for `aest.math:vector`.
 */

#include <catch2/catch_test_macros.hpp>

import std;
import aest.math;

using aest::math::Vec1;
using aest::math::Vec2;
using aest::math::Vec3;
using aest::math::Vec4;
using aest::math::Vector;

TEST_CASE("vector aliases name Vector of float by default", "[math][vector]")
{
    STATIC_REQUIRE(std::is_same_v<Vec1<>, Vector<float, 1>>);
    STATIC_REQUIRE(std::is_same_v<Vec2<>, Vector<float, 2>>);
    STATIC_REQUIRE(std::is_same_v<Vec3<>, Vector<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<Vec4<>, Vector<float, 4>>);
    STATIC_REQUIRE(std::is_same_v<Vec3<double>, Vector<double, 3>>);
    STATIC_REQUIRE(std::is_same_v<Vec3<std::int32_t>, Vector<std::int32_t, 3>>);

    STATIC_REQUIRE(std::is_same_v<aest::math::Vec1f, Vector<float, 1>>);
    STATIC_REQUIRE(std::is_same_v<aest::math::Vec2f, Vector<float, 2>>);
    STATIC_REQUIRE(std::is_same_v<aest::math::Vec3f, Vector<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<aest::math::Vec4f, Vector<float, 4>>);
    STATIC_REQUIRE(std::is_same_v<aest::math::Vec1d, Vector<double, 1>>);
    STATIC_REQUIRE(std::is_same_v<aest::math::Vec2d, Vector<double, 2>>);
    STATIC_REQUIRE(std::is_same_v<aest::math::Vec3d, Vector<double, 3>>);
    STATIC_REQUIRE(std::is_same_v<aest::math::Vec4d, Vector<double, 4>>);

    // Integer literals still make a float vector with the default argument
    STATIC_REQUIRE(std::is_same_v<std::ranges::range_value_t<decltype(Vec3<>{1, 2, 3})>, float>);
}

TEST_CASE("vectors are tightly packed and trivially copyable", "[math][vector]")
{
    STATIC_REQUIRE(sizeof(Vec1<>) == sizeof(float));
    STATIC_REQUIRE(sizeof(Vec2<>) == 2 * sizeof(float));
    STATIC_REQUIRE(sizeof(Vec3<>) == 3 * sizeof(float));
    STATIC_REQUIRE(sizeof(Vec4<>) == 4 * sizeof(float));
    STATIC_REQUIRE(sizeof(Vec3<double>) == 3 * sizeof(double));
    STATIC_REQUIRE(sizeof(Vec4<std::uint8_t>) == 4);
    STATIC_REQUIRE(std::is_trivially_copyable_v<Vec3<>>);
    STATIC_REQUIRE(std::is_standard_layout_v<Vec4<>>);
}

TEST_CASE("vector constructors follow GLSL", "[math][vector]")
{
    STATIC_REQUIRE(Vec3<>{} == Vec3<>{0, 0, 0});
    STATIC_REQUIRE(Vec3<>{2} == Vec3<>{2, 2, 2});
    STATIC_REQUIRE(Vec4<>{5} == Vec4<>{5, 5, 5, 5});
    STATIC_REQUIRE(Vec1<>{7}.x() == 7);

    constexpr Vec2<> xy{1, 2};
    STATIC_REQUIRE(Vec3<>{xy, 3} == Vec3<>{1, 2, 3});
    STATIC_REQUIRE(Vec3<>{0, xy} == Vec3<>{0, 1, 2});
    STATIC_REQUIRE(Vec4<>{Vec3<>{1, 2, 3}, 1} == Vec4<>{1, 2, 3, 1});
    STATIC_REQUIRE(Vec4<>{0, Vec3<>{1, 2, 3}} == Vec4<>{0, 1, 2, 3});
    STATIC_REQUIRE(Vec4<>{xy, xy} == Vec4<>{1, 2, 1, 2});
    STATIC_REQUIRE(Vec4<>{xy, 3, 4} == Vec4<>{1, 2, 3, 4});
    STATIC_REQUIRE(Vec4<>{0, xy, 3} == Vec4<>{0, 1, 2, 3});
    STATIC_REQUIRE(Vec4<>{0, 1, xy} == Vec4<>{0, 1, 1, 2});
}

TEST_CASE("vector conversions change the type or truncate", "[math][vector]")
{
    constexpr Vec4<double> wide{1.5, 2.5, 3.5, 4.5};
    STATIC_REQUIRE(Vec4<std::int32_t>{wide} == Vec4<std::int32_t>{1, 2, 3, 4});
    STATIC_REQUIRE(Vec3<>{wide} == Vec3<>{1.5F, 2.5F, 3.5F});
    STATIC_REQUIRE(Vec2<>{wide} == Vec2<>{1.5F, 2.5F});
    STATIC_REQUIRE(Vec1<>{wide}.x() == 1.5F);
    STATIC_REQUIRE(Vec2<std::int64_t>{Vec3<std::int32_t>{7, 8, 9}} == Vec2<std::int64_t>{7, 8});

    // Conversions are explicit
    STATIC_REQUIRE(!std::is_convertible_v<Vec3<double>, Vec3<float>>);
    STATIC_REQUIRE(!std::is_convertible_v<Vec4<>, Vec3<>>);
    STATIC_REQUIRE(!std::is_convertible_v<float, Vec3<>>);
}

TEST_CASE("vector components are members and indices", "[math][vector]")
{
    constexpr Vec4<std::int32_t> vector{1, 2, 3, 4};
    STATIC_REQUIRE(vector.x() == 1);
    STATIC_REQUIRE(vector.y() == 2);
    STATIC_REQUIRE(vector.z() == 3);
    STATIC_REQUIRE(vector.w() == 4);
    STATIC_REQUIRE(vector[0] == 1);
    STATIC_REQUIRE(vector[3] == 4);

    Vec3<> mutableVector{};
    mutableVector[1]  = 5;
    mutableVector.z() = 6;
    CHECK(mutableVector == Vec3<>{0, 5, 6});

    Vec1<> single{};
    single[0] = 2;
    CHECK(single.x() == 2);
}

TEST_CASE("vector arithmetic is component-wise", "[math][vector]")
{
    constexpr Vec3<> a{1, 2, 3};
    constexpr Vec3<> b{4, 6, 8};
    STATIC_REQUIRE(a + b == Vec3<>{5, 8, 11});
    STATIC_REQUIRE(b - a == Vec3<>{3, 4, 5});
    STATIC_REQUIRE(a * b == Vec3<>{4, 12, 24});
    STATIC_REQUIRE(b / a == Vec3<>{4, 3, 8.0F / 3});
    STATIC_REQUIRE(-a == Vec3<>{-1, -2, -3});
    STATIC_REQUIRE(+a == a);

    // Scalars on either side, converted to the element type
    STATIC_REQUIRE(a + 1 == Vec3<>{2, 3, 4});
    STATIC_REQUIRE(a - 1 == Vec3<>{0, 1, 2});
    STATIC_REQUIRE(a * 2 == Vec3<>{2, 4, 6});
    STATIC_REQUIRE(b / 2 == Vec3<>{2, 3, 4});
    STATIC_REQUIRE(1 + a == Vec3<>{2, 3, 4});
    STATIC_REQUIRE(10 - a == Vec3<>{9, 8, 7});
    STATIC_REQUIRE(2 * a == Vec3<>{2, 4, 6});
    STATIC_REQUIRE(24 / b == Vec3<>{6, 4, 3});
    STATIC_REQUIRE(Vec2<double>{1, 2} * 0.5F == Vec2<double>{0.5, 1});
}

TEST_CASE("vector compound assignment and increments", "[math][vector]")
{
    Vec2<std::int32_t> vector{1, 2};
    vector += Vec2<std::int32_t>{1, 1};
    CHECK(vector == Vec2<std::int32_t>{2, 3});
    vector -= 1;
    CHECK(vector == Vec2<std::int32_t>{1, 2});
    vector *= Vec2<std::int32_t>{3, 4};
    CHECK(vector == Vec2<std::int32_t>{3, 8});
    vector /= 2;
    CHECK(vector == Vec2<std::int32_t>{1, 4});
    vector *= 3;
    CHECK(vector == Vec2<std::int32_t>{3, 12});
    vector += 1;
    CHECK(vector == Vec2<std::int32_t>{4, 13});
    vector /= Vec2<std::int32_t>{2, 13};
    CHECK(vector == Vec2<std::int32_t>{2, 1});
    vector -= Vec2<std::int32_t>{2, 1};
    CHECK(vector == Vec2<std::int32_t>{0, 0});

    CHECK(++vector == Vec2<std::int32_t>{1, 1});
    CHECK(vector++ == Vec2<std::int32_t>{1, 1});
    CHECK(vector == Vec2<std::int32_t>{2, 2});
    CHECK(--vector == Vec2<std::int32_t>{1, 1});
    CHECK(vector-- == Vec2<std::int32_t>{1, 1});
    CHECK(vector == Vec2<std::int32_t>{0, 0});
}

TEST_CASE("integer vectors have remainder and bitwise operators", "[math][vector]")
{
    using UVec4 = Vec4<std::uint32_t>;
    constexpr UVec4 a{0b1100, 0b1010, 7, 1};
    constexpr UVec4 b{0b1010, 0b0110, 4, 3};
    STATIC_REQUIRE(a % b == UVec4{2, 4, 3, 1});
    STATIC_REQUIRE((a & b) == UVec4{0b1000, 0b0010, 4, 1});
    STATIC_REQUIRE((a | b) == UVec4{0b1110, 0b1110, 7, 3});
    STATIC_REQUIRE((a ^ b) == UVec4{0b0110, 0b1100, 3, 2});
    STATIC_REQUIRE((a << UVec4{1, 2, 0, 3}) == UVec4{0b11000, 0b101000, 7, 8});
    STATIC_REQUIRE((a >> UVec4{2, 1, 1, 1}) == UVec4{0b11, 0b101, 3, 0});
    STATIC_REQUIRE(~UVec4{0} == UVec4{0xFFFF'FFFFU});

    STATIC_REQUIRE(a % 4 == UVec4{0, 2, 3, 1});
    STATIC_REQUIRE((a & 0b1000) == UVec4{0b1000, 0b1000, 0, 0});
    STATIC_REQUIRE((a | 1) == UVec4{0b1101, 0b1011, 7, 1});
    STATIC_REQUIRE((a ^ 1) == UVec4{0b1101, 0b1011, 6, 0});
    STATIC_REQUIRE((a << 1) == UVec4{0b11000, 0b10100, 14, 2});
    STATIC_REQUIRE((a >> 1) == UVec4{0b110, 0b101, 3, 0});
    STATIC_REQUIRE(13 % UVec4{2, 3, 4, 5} == UVec4{1, 1, 1, 3});
    STATIC_REQUIRE((1 << UVec4{0, 1, 2, 3}) == UVec4{1, 2, 4, 8});
    STATIC_REQUIRE((16 >> UVec4{0, 1, 2, 3}) == UVec4{16, 8, 4, 2});
    STATIC_REQUIRE((0b1111 & UVec4{1, 2, 0b10000, 3}) == UVec4{1, 2, 0, 3});
    STATIC_REQUIRE((0b1000 | UVec4{1, 2, 4, 8}) == UVec4{9, 10, 12, 8});
    STATIC_REQUIRE((0b1111 ^ UVec4{1, 2, 4, 8}) == UVec4{14, 13, 11, 7});

    Vec2<std::int32_t> vector{13, 6};
    vector %= Vec2<std::int32_t>{5, 4};
    CHECK(vector == Vec2<std::int32_t>{3, 2});
    vector <<= 2;
    CHECK(vector == Vec2<std::int32_t>{12, 8});
    vector >>= Vec2<std::int32_t>{1, 3};
    CHECK(vector == Vec2<std::int32_t>{6, 1});
    vector |= 8;
    CHECK(vector == Vec2<std::int32_t>{14, 9});
    vector &= Vec2<std::int32_t>{6, 1};
    CHECK(vector == Vec2<std::int32_t>{6, 1});
    vector ^= 3;
    CHECK(vector == Vec2<std::int32_t>{5, 2});
    vector %= 3;
    CHECK(vector == Vec2<std::int32_t>{2, 2});
    vector <<= Vec2<std::int32_t>{1, 2};
    CHECK(vector == Vec2<std::int32_t>{4, 8});
    vector >>= 2;
    CHECK(vector == Vec2<std::int32_t>{1, 2});
    vector |= Vec2<std::int32_t>{2, 1};
    CHECK(vector == Vec2<std::int32_t>{3, 3});
    vector &= 1;
    CHECK(vector == Vec2<std::int32_t>{1, 1});
    vector ^= Vec2<std::int32_t>{1, 0};
    CHECK(vector == Vec2<std::int32_t>{0, 1});
}

TEST_CASE("boolean vectors have logical operators", "[math][vector]")
{
    constexpr Vec4<bool> a{true, true, false, false};
    constexpr Vec4<bool> b{true, false, true, false};
    STATIC_REQUIRE((a && b) == Vec4<bool>{true, false, false, false});
    STATIC_REQUIRE((a || b) == Vec4<bool>{true, true, true, false});
    STATIC_REQUIRE(Vec3<bool>{} == Vec3<bool>{false});
}

TEST_CASE("map applies a function to each component", "[math][vector]")
{
    constexpr auto twice = [](const float component)
    {
        return component * 2;
    };
    STATIC_REQUIRE(aest::math::map(Vec3<>{1, 2, 3}, twice) == Vec3<>{2, 4, 6});
    STATIC_REQUIRE(Vec3<>{1, 2, 3}.map(twice) == Vec3<>{2, 4, 6});

    // The element type of the result is what the function returns
    constexpr auto positive = [](const float component)
    {
        return component > 0;
    };
    STATIC_REQUIRE(Vec2<>{-1, 1}.map(positive) == Vec2<bool>{false, true});
    STATIC_REQUIRE(std::is_same_v<decltype(Vec2<>{}.map(positive)), Vec2<bool>>);

    // A mutable function object keeps its state across the components
    std::int32_t calls = 0;
    const auto counted = Vec4<std::int32_t>{}.map([&calls](std::int32_t)
    {
        return ++calls;
    });
    CHECK(counted == Vec4<std::int32_t>{1, 2, 3, 4});

    // Views take the free function
    Vec4<> vector{1, 2, 3, 4};
    CHECK(map(vector.swizzle<3, 0>(), twice) == Vec2<>{8, 2});
}

TEST_CASE("vectors of other fixed-width integers", "[math][vector]")
{
    constexpr Vec4<std::uint8_t> color{200, 100, 50, 255};
    STATIC_REQUIRE(color / 2 == Vec4<std::uint8_t>{100, 50, 25, 127});
    STATIC_REQUIRE(Vec3<std::int16_t>{-3, 4, 5} * 2 == Vec3<std::int16_t>{-6, 8, 10});
    STATIC_REQUIRE((Vec2<std::int64_t>{1, 2} << 40) == Vec2<std::int64_t>{1LL << 40, 2LL << 40});
    STATIC_REQUIRE((Vec2<std::uint64_t>{~0ULL, 1} & 0xFF) == Vec2<std::uint64_t>{0xFF, 1});
}

TEST_CASE("vectors copy their components from spans", "[math][vector]")
{
    constexpr float raw[3] = {1, 2, 3};
    constexpr std::array<double, 4> values{1, 2, 3, 4};
    STATIC_REQUIRE(Vec3<>{raw} == Vec3<>{1, 2, 3});
    STATIC_REQUIRE(Vec4<double>{values} == Vec4<double>{1, 2, 3, 4});
    STATIC_REQUIRE(Vec1<>{std::span<const float, 1>{raw, 1}}.x() == 1);
    STATIC_REQUIRE(Vec2<>{std::span{raw}.first<2>()} == Vec2<>{1, 2});

    // A buffer of floats, through a span of the vector's size
    const std::vector<float> buffer{5, 6, 7, 8, 9};
    CHECK(Vec4<>{std::span<const float, 4>{buffer.data() + 1, 4}} == Vec4<>{6, 7, 8, 9});

    // The size is checked at compile time; a run-time size must be made fixed
    STATIC_REQUIRE(std::is_constructible_v<Vec3<>, std::array<float, 3>>);
    STATIC_REQUIRE(!std::is_constructible_v<Vec3<>, std::array<float, 4>>);
    STATIC_REQUIRE(!std::is_constructible_v<Vec3<>, std::span<const float>>);
    STATIC_REQUIRE(!std::is_constructible_v<Vec3<>, std::array<double, 3>>);
    STATIC_REQUIRE(!std::is_convertible_v<std::array<float, 3>, Vec3<>>);
}

namespace
{
/**
 * @brief Sums the components of a vector with ranged-for, at compile time.
 * @param[in] vector The vector
 * @return The sum.
 */
constexpr std::int32_t sum(const Vec4<std::int32_t>& vector)
{
    std::int32_t total = 0;
    for (const std::int32_t component : vector)
        total += component;
    return total;
}

/**
 * @brief Doubles the components of a vector through ranged-for.
 * @param[in] vector The vector
 * @return The doubled vector.
 */
constexpr Vec3<std::int32_t> doubled(Vec3<std::int32_t> vector)
{
    for (std::int32_t& component : vector)
        component *= 2;
    return vector;
}
} // namespace

TEST_CASE("vectors are contiguous ranges of their components", "[math][vector]")
{
    STATIC_REQUIRE(std::same_as<std::ranges::iterator_t<Vec3<float>>, float*>);
    STATIC_REQUIRE(std::same_as<std::ranges::iterator_t<const Vec3<float>>, const float*>);
    STATIC_REQUIRE(std::ranges::sized_range<Vec4<float>>);
    STATIC_REQUIRE(std::ranges::random_access_range<const Vec1<float>>);
    STATIC_REQUIRE(std::ranges::contiguous_range<Vec3<float>>);
    STATIC_REQUIRE(std::same_as<std::ranges::range_reference_t<Vec3<float>>, float&>);
    STATIC_REQUIRE(std::same_as<std::ranges::range_reference_t<const Vec3<float>>, const float&>);
    STATIC_REQUIRE([]
    {
        const Vec3<float> v{1, 2, 3};
        return std::span<const float, 3>{v.data(), 3}[2];
    }() == 3);

    // The element type comes with the storage, to vectors and kinds alike
    STATIC_REQUIRE(std::same_as<Vec3<float>::ValueType, float>);
    STATIC_REQUIRE(std::same_as<aest::math::Point<double, 2>::ValueType, double>);
    STATIC_REQUIRE(std::same_as<aest::math::Quatf::ValueType, float>);

    // Members are noexcept, map() as far as its function is
    STATIC_REQUIRE(noexcept(Vec3<float>{}.length2()));
    STATIC_REQUIRE(noexcept(Vec3<float>{}.map([](float value) noexcept
    {
        return value;
    })));
    STATIC_REQUIRE_FALSE(noexcept(Vec3<float>{}.map([](float value)
    {
        return value;
    })));

    // The storage adds nothing to the vector
    STATIC_REQUIRE(sizeof(Vec3<float>) == 3 * sizeof(float));

    STATIC_REQUIRE(sum(Vec4<std::int32_t>{1, 2, 3, 4}) == 10);
    STATIC_REQUIRE(doubled(Vec3<std::int32_t>{1, -2, 3}) == Vec3<std::int32_t>{2, -4, 6});
    STATIC_REQUIRE(Vec4<float>::size() == 4);
    STATIC_REQUIRE(std::ranges::size(Vec2<float>{}) == 2);

    Vec4<float> v{4, 1, 3, 2};
    std::ranges::sort(v);
    CHECK(v == Vec4<float>{1, 2, 3, 4});
    std::sort(v.begin(), v.end(), std::greater{});
    CHECK(v == Vec4<float>{4, 3, 2, 1});
    CHECK(std::ranges::max(Vec3<float>{2, 7, 5}) == 7);
    CHECK(std::accumulate(v.begin(), v.end(), 0.F) == 10);

    const auto it = v.begin();
    CHECK(it[2] == 2);
    CHECK(*(it + 3) == 1);
    CHECK(v.end() - it == 4);
    CHECK(it < v.end());

    const Vec3<bool> flags{true, false, true};
    CHECK(std::ranges::count(flags, true) == 2);
}
