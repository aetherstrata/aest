/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Transform.test.cpp
 * @brief Unit tests for `aest.math:transform`: the transform pipeline and
 *        look_at().
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

import std;
import aest.math;

namespace math = aest::math;
using Catch::Matchers::WithinAbs;
using math::direction;
using math::Mat3f;
using math::Mat4f;
using math::normal;
using math::point;
using math::Vec2f;
using math::Vec3f;
using math::Vec4f;

namespace
{
/**
 * @brief Checks that two vector-like values are close, component by component.
 * @tparam A The type of @p value
 * @tparam B The type of @p expected, of the same size
 * @param[in] value The value to check
 * @param[in] expected The expected value
 */
template <math::VectorLike A, math::VectorLike B>
void check_near(const A& value, const B& expected)
{
    for (const auto [component, expectedComponent] : std::views::zip(value, expected))
        CHECK_THAT(component, WithinAbs(expectedComponent, 1e-5));
}

/**
 * @brief Checks that two matrices are close, element by element.
 * @tparam Size The size of the matrices
 * @param[in] value The matrix to check
 * @param[in] expected The expected matrix
 */
template <std::size_t Size>
void check_near(const math::Matrix<float, Size, Size>& value,
                const math::Matrix<float, Size, Size>& expected)
{
    for (const auto [column, expectedColumn] : std::views::zip(value, expected))
        check_near(column, expectedColumn);
}

/**
 * @brief Whether a value of type @p V can be piped into a stage of type @p S.
 * @tparam V The value type
 * @tparam S The stage type
 */
template <typename V, typename S>
concept Pipes = requires(const V& value, const S& stage) { value | stage; };

// `p | t == q` parses as `p | (t == q)`. Clang's -Wparentheses flags it too;
// silenced here to check that the language rejects it.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
/**
 * @brief Whether the precedence slip `p | t == q` compiles.
 * @tparam P The value type
 * @tparam S The stage type
 * @tparam Q The compared type
 */
template <typename P, typename S, typename Q>
concept PrecedenceSlipCompiles = requires(const P& p, const S& s, const Q& q) { p | s == q; };
#pragma GCC diagnostic pop

using Move3   = math::Translation<float, 3>;        ///< A 3D translation stage.
using Move2   = math::Translation<float, 2>;        ///< A 2D translation stage.
using MoveInt = math::Translation<std::int32_t, 3>; ///< A 3D integer translation stage.
} // namespace

TEST_CASE("values say what they stand for", "[math][transform]")
{
    // A plain Vec3 is not a point nor a direction: it does not compile
    STATIC_REQUIRE(!Pipes<Vec3f, Move3>);
    STATIC_REQUIRE(Pipes<math::Point<float, 3>, Move3>);
    STATIC_REQUIRE(Pipes<math::Direction<float, 3>, Move3>);
    STATIC_REQUIRE(Pipes<math::Normal<float, 3>, Move3>);
    STATIC_REQUIRE(Pipes<Vec4f, Move3>); // homogeneous, with its w

    // Mismatched dimensions and element types do not compile either
    STATIC_REQUIRE(!Pipes<math::Point<float, 2>, Move3>);
    STATIC_REQUIRE(!Pipes<math::Point<double, 3>, Move3>);
    STATIC_REQUIRE(!Pipes<Move2, Move3>);

    // The precedence slip is a compile error, the parenthesized form works
    STATIC_REQUIRE(!PrecedenceSlipCompiles<math::Point<float, 3>, Move3, Vec3f>);
    STATIC_REQUIRE((point(Vec3f{1, 2, 3}) | math::translate(Vec3f{1})) == Vec3f{2, 3, 4});

    // The kind is kept through a chain, and reads as a vector
    constexpr auto moved =
        point(Vec3f{1, 2, 3}) | math::translate(Vec3f{1}) | math::scale(Vec3f{2});
    STATIC_REQUIRE(std::is_same_v<decltype(moved), const math::Point<float, 3>>);
    STATIC_REQUIRE(moved == Vec3f{4, 6, 8});
    STATIC_REQUIRE(math::length2(moved) == 116);
    constexpr Vec3f plain = moved;
    STATIC_REQUIRE(plain == Vec3f{4, 6, 8});
}

TEST_CASE("points, directions and normals are vectors", "[math][transform]")
{
    using Point3 = math::Point<float, 3>;
    STATIC_REQUIRE(std::is_base_of_v<Vec3f, Point3>);
    STATIC_REQUIRE(sizeof(Point3) == sizeof(Vec3f));
    STATIC_REQUIRE(std::is_trivially_copyable_v<Point3>);
    STATIC_REQUIRE(std::ranges::random_access_range<math::Direction<float, 2>>);

    // The members, brace initialization and the constructors of a vector
    constexpr auto moved = point(Vec3f{1, 2, 3}) | math::translate(Vec3f{1});
    STATIC_REQUIRE(moved.x() == 2 && moved.z() == 4);
    STATIC_REQUIRE(Vec3f{moved} == Vec3f{2, 3, 4});
    STATIC_REQUIRE(moved.swizzle<0, 2>() == math::Vec2f{2, 4});
    STATIC_REQUIRE(Point3{1, 2, 3} == Vec3f{1, 2, 3});
    STATIC_REQUIRE(Point3{} == Vec3f{});
    STATIC_REQUIRE(Point3{Vec3f{5, 6, 7}}.y() == 6);
    STATIC_REQUIRE([]
    {
        Point3 p = point(Vec3f{1, 2, 3});
        p.y() += 5;
        return p | math::translate(Vec3f{1, 0, 0});
    }() == Vec3f{2, 7, 3});

    // Arithmetic gives a plain vector, which does not pipe
    STATIC_REQUIRE(std::is_same_v<decltype(moved * 2.F), Vec3f>);

    // A plain vector does not convert to a kind
    STATIC_REQUIRE(!std::is_convertible_v<Vec3f, Point3>);

    // A 3D kind is no 2D homogeneous vector, though it is a Vec3
    STATIC_REQUIRE(Pipes<Vec3f, Move2>);
    STATIC_REQUIRE(!Pipes<Point3, Move2>);
    STATIC_REQUIRE(Pipes<Vec3f, math::Mat3f>);
    STATIC_REQUIRE(!Pipes<Point3, math::Mat3f>);
    STATIC_REQUIRE(Pipes<Point3, math::Mat4f>);
}

TEST_CASE("translations move points but not directions or normals", "[math][transform]")
{
    constexpr auto move = math::translate(Vec3f{1, 2, 3});
    STATIC_REQUIRE((point(Vec3f{4, 5, 6}) | move) == Vec3f{5, 7, 9});
    STATIC_REQUIRE((direction(Vec3f{4, 5, 6}) | move) == Vec3f{4, 5, 6});
    STATIC_REQUIRE((normal(Vec3f{0, 1, 0}) | move) == Vec3f{0, 1, 0});

    // Homogeneous coordinates follow their w
    STATIC_REQUIRE((Vec4f{4, 5, 6, 1} | move) == Vec4f{5, 7, 9, 1});
    STATIC_REQUIRE((Vec4f{4, 5, 6, 0} | move) == Vec4f{4, 5, 6, 0});
    STATIC_REQUIRE((Vec4f{4, 5, 6, 2} | move) == Vec4f{6, 9, 12, 2});

    // In 2D, and on integers: `|` is still bitwise OR between integer vectors
    STATIC_REQUIRE((point(Vec2f{1, 1}) | math::translate(Vec2f{2, 3})) == Vec2f{3, 4});
    using Cell = math::Vec2<std::int32_t>;
    STATIC_REQUIRE((Cell{4, 1} | 2) == Cell{6, 3});
    STATIC_REQUIRE((point(Cell{4, 1}) | math::translate(Cell{10, 20})) == Cell{14, 21});
    STATIC_REQUIRE(Pipes<math::Point<std::int32_t, 3>, MoveInt>);
}

TEST_CASE("scales stretch points and directions, and normals the other way", "[math][transform]")
{
    constexpr auto squash = math::scale(Vec3f{2, 0.5F, 1});
    STATIC_REQUIRE((point(Vec3f{1, 2, 3}) | squash) == Vec3f{2, 1, 3});
    STATIC_REQUIRE((direction(Vec3f{1, 2, 3}) | squash) == Vec3f{2, 1, 3});

    // A 45 degree slope squashed in y: its normal tilts up, as the inverse transpose says
    constexpr Vec3f slope{1, 1, 0};
    STATIC_REQUIRE((normal(slope) | squash) == Vec3f{0.5F, 2, 0});
    STATIC_REQUIRE((normal(slope) | squash) != (direction(slope) | squash));
}

TEST_CASE("rotations turn counterclockwise", "[math][transform]")
{
    const float quarter = math::HALF_PI<>;
    check_near(point(Vec3f{1, 0, 0}) | math::rotate(quarter, Vec3f{0, 0, 1}), Vec3f{0, 1, 0});
    check_near(point(Vec3f{0, 1, 0}) | math::rotate(quarter, Vec3f{1, 0, 0}), Vec3f{0, 0, 1});
    check_near(point(Vec3f{0, 0, 1}) | math::rotate(quarter, Vec3f{0, 1, 0}), Vec3f{1, 0, 0});

    // The axis needs no normalizing; normals and directions turn alike
    check_near(normal(Vec3f{1, 0, 0}) | math::rotate(quarter, Vec3f{0, 0, 5}), Vec3f{0, 1, 0});
    check_near(direction(Vec3f{1, 0, 0}) | math::rotate(quarter, Vec3f{0, 0, 5}), Vec3f{0, 1, 0});

    // In 2D, about the origin
    check_near(point(Vec2f{1, 0}) | math::rotate(quarter), Vec2f{0, 1});
}

TEST_CASE("shear keeps its point in place", "[math][transform]")
{
    constexpr Vec3f center{1, 2, 3};
    constexpr auto sheared = math::shear(center, Vec2f{0.5F, 0}, Vec2f{0, 0}, Vec2f{0, 0.25F});
    STATIC_REQUIRE((point(center) | sheared) == center);

    // x moves by 0.5 per unit of y above the point, z by 0.25
    STATIC_REQUIRE((point(Vec3f{1, 4, 3}) | sheared) == Vec3f{2, 4, 3.5F});
    STATIC_REQUIRE((direction(Vec3f{0, 2, 0}) | sheared) == Vec3f{1, 2, 0.5F});
}

TEST_CASE("chains apply left to right", "[math][transform]")
{
    constexpr Vec3f p{1, 2, 3};
    constexpr auto model = math::translate(Vec3f{1, 0, 0}) | math::scale(Vec3f{2});
    STATIC_REQUIRE((point(p) | model) == (p + Vec3f{1, 0, 0}) * 2);
    STATIC_REQUIRE((point(p) | model)
                   == (point(p) | math::translate(Vec3f{1, 0, 0}) | math::scale(Vec3f{2})));

    // The other order gives another result
    constexpr auto other = math::scale(Vec3f{2}) | math::translate(Vec3f{1, 0, 0});
    STATIC_REQUIRE((point(p) | other) == p * 2 + Vec3f{1, 0, 0});

    // Chains of chains, and a rotation in the middle
    const float quarter = math::HALF_PI<>;
    const auto turned =
        model | math::rotate(quarter, Vec3f{0, 0, 1}) | math::translate(Vec3f{0, 0, 7});
    check_near(point(Vec3f{0, 0, 0}) | turned, Vec3f{0, 2, 7});
}

TEST_CASE("chains invert exactly", "[math][transform]")
{
    constexpr auto model = math::translate(Vec3f{1, 2, 3}) | math::scale(Vec3f{2, 4, 0.5F});
    constexpr Vec3f p{5, -1, 2};
    STATIC_REQUIRE((point(p) | model | math::inverse(model)) == p);
    STATIC_REQUIRE((point(p) | math::inverse(model) | model) == p);

    const auto turned = model | math::rotate(1.F, Vec3f{1, 2, 3})
                      | math::shear(Vec3f{1}, Vec2f{0.5F, 0}, Vec2f{}, Vec2f{});
    check_near(point(p) | turned | math::inverse(turned), p);
    check_near(direction(p) | turned | math::inverse(turned), p);
    check_near(normal(p) | turned | math::inverse(turned), p);
}

TEST_CASE("chains fold to one matrix", "[math][transform]")
{
    constexpr Vec3f p{5, -1, 2};
    constexpr auto model = math::translate(Vec3f{1, 2, 3}) | math::scale(Vec3f{2, 4, 0.5F});
    STATIC_REQUIRE(model.matrix() * Vec4f{p, 1} == Vec4f{point(p) | model, 1});
    STATIC_REQUIRE(
        model.matrix()
        == Mat4f::from_rows({2, 0, 0, 2}, {0, 4, 0, 8}, {0, 0, 0.5F, 1.5F}, {0, 0, 0, 1}));
    STATIC_REQUIRE(math::translate(Vec2f{1, 2}).matrix()
                   == Mat3f::from_rows({1, 0, 1}, {0, 1, 2}, {0, 0, 1}));

    // A rotation and a shear in the chain, folded as a linear part and an offset
    const auto turned = model | math::rotate(0.7F, Vec3f{0, 1, 0})
                      | math::shear(Vec3f{1}, Vec2f{0.5F, 0}, Vec2f{0, 0.25F}, Vec2f{});
    check_near(turned.matrix() * Vec4f{p, 1}, Vec4f{point(p) | turned, 1});
    check_near(turned.normal_matrix(), math::inverse_transpose(Mat3f{turned.matrix()}));

    // affine() turns a matrix back into a stage
    check_near(point(p) | math::affine(turned.matrix()), point(p) | turned);
}

TEST_CASE("matrices join chains", "[math][transform]")
{
    constexpr Vec3f p{1, 2, 3};
    const auto model       = math::translate(Vec3f{0, 0, -5}) | math::rotate(0.5F, Vec3f{0, 1, 0});
    const Mat4f view       = math::look_at(Vec3f{0, 2, 3}, Vec3f{0, 0, -5}, Vec3f{0, 1, 0});
    const Mat4f projection = math::perspective(math::radians(60.F), 1.5F, 0.1F, 100);

    // Homogeneous coordinates through model, view and projection: clip space
    const Vec4f clip = Vec4f{p, 1} | model | view | projection;
    check_near(clip, projection * view * model.matrix() * Vec4f{p, 1});

    // A point divides by w at a matrix: normalized device coordinates
    check_near(point(p) | model | view | projection, Vec3f{clip} / clip.w());
    check_near(point(p) | view, Vec3f{view * Vec4f{p, 1}});

    // Two matrices chain into their product, in application order
    check_near(view | projection, projection * view);
    check_near((model | view).matrix(), view * model.matrix());
}

TEST_CASE("look_at moves the camera to the origin", "[math][transform]")
{
    const Vec3f eye{1, 2, 3};
    const Vec3f center{1, 2, -7};
    const Vec3f up{0, 1, 0};

    const Mat4f right = math::look_at(eye, center, up);
    check_near(point(eye) | right, Vec3f{0, 0, 0});
    check_near(point(center) | right, Vec3f{0, 0, -10});
    check_near(point(Vec3f{2, 3, 3}) | right, Vec3f{1, 1, 0});

    // Left-handed, the camera looks down +z; +x stays to its right
    const Mat4f left = math::look_at<math::LeftHanded>(eye, center, up);
    check_near(point(center) | left, Vec3f{0, 0, 10});
    check_near(point(Vec3f{0, 2, 3}) | left, Vec3f{1, 0, 0});
}

TEST_CASE("2D shears, flattening and mirrors", "[math][transform]")
{
    // A 2D shear keeps its point in place, as the 3D one does
    constexpr auto slant = math::shear(Vec2f{1, 2}, 0.5F, -1.F);
    STATIC_REQUIRE((point(Vec2f{1, 2}) | slant) == Vec2f{1, 2});
    STATIC_REQUIRE((point(Vec2f{1, 4}) | slant) == Vec2f{2, 4});
    STATIC_REQUIRE((point(Vec2f{3, 2}) | slant) == Vec2f{3, 0});
    STATIC_REQUIRE((direction(Vec2f{0, 2}) | slant) == Vec2f{1, 2});

    // Flattening drops the part along the normal, of any length
    const auto onto = math::flatten(Vec3f{0, 0, 5});
    check_near(point(Vec3f{1, 2, 3}) | onto, Vec3f{1, 2, 0});
    check_near(point(Vec2f{3, 4}) | math::flatten(Vec2f{1, 1}), Vec2f{-0.5F, 0.5F});

    // A mirror flips the part along the normal and undoes itself
    const auto across = math::mirror(Vec3f{0, 2, 0});
    check_near(point(Vec3f{1, 2, 3}) | across, Vec3f{1, -2, 3});
    check_near(point(Vec3f{1, 2, 3}) | across | across, Vec3f{1, 2, 3});
    check_near(point(Vec2f{1, 0}) | math::mirror(Vec2f{1, -1}), Vec2f{0, 1});
    check_near(normal(Vec3f{0, 1, 0}) | across, Vec3f{0, -1, 0});
}

TEST_CASE("stages take their components", "[math][transform]")
{
    // The element type is float unless a double or a named type says otherwise
    STATIC_REQUIRE(std::same_as<decltype(math::translate(0, 0, 2.F)), Move3>);
    STATIC_REQUIRE(std::same_as<decltype(math::translate(1, 2)), Move2>);
    STATIC_REQUIRE(
        std::same_as<decltype(math::translate(1, 2, 3.0)), math::Translation<double, 3>>);
    STATIC_REQUIRE(std::same_as<decltype(math::translate<std::int32_t>(1, 2, 3)), MoveInt>);
    STATIC_REQUIRE(math::translate(0, 0, 2.F).offset == Vec3f{0, 0, 2});
    STATIC_REQUIRE(std::same_as<decltype(math::translate<float>(0, 0, -5)), Move3>);
    STATIC_REQUIRE(std::same_as<decltype(math::scale<double>(2, 1.F)), math::Scaling<double, 2>>);
    STATIC_REQUIRE(math::scale(2.F, 1, 3).factors == Vec3f{2, 1, 3});
    STATIC_REQUIRE(std::same_as<decltype(math::scale(2.F, 3.F)), math::Scaling<float, 2>>);
    STATIC_REQUIRE((point(Vec3f{1, 1, 1}) | math::translate(0, 0, 2.F)) == Vec3f{1, 1, 3});

    const float quarter = math::radians(90.F);
    check_near(point(Vec3f{1, 0, 0}) | math::rotate(quarter, 0, 0, 5),
               point(Vec3f{1, 0, 0}) | math::rotate(quarter, Vec3f{0, 0, 1}));

    // shear(), flatten() and mirror() too
    STATIC_REQUIRE(math::shear(1, 2, 0.5F, -1).matrix()
                   == math::shear(Vec2f{1, 2}, 0.5F, -1.F).matrix());
    STATIC_REQUIRE(
        std::same_as<decltype(math::shear<double>(1, 2, 3, 4)), math::Affine<double, 2>>);
    STATIC_REQUIRE(std::same_as<decltype(math::flatten(0, 0, 1)), math::Affine<float, 3>>);
    STATIC_REQUIRE(std::same_as<decltype(math::mirror<double>(1, 0)), math::Affine<double, 2>>);
    check_near(point(Vec3f{1, 2, 3}) | math::flatten(0, 0, 5), Vec3f{1, 2, 0});
    check_near(point(Vec3f{1, 2, 3}) | math::mirror(0, 2, 0), Vec3f{1, -2, 3});
    check_near(point(Vec2f{1, 0}) | math::mirror(1, -1), Vec2f{0, 1});
}
