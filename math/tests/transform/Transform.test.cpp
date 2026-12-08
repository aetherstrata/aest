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

namespace aest::math::tests
{
using Catch::Matchers::WithinAbs;

namespace
{
/**
 * @brief Checks that two vector-like values are close, component by component.
 * @tparam A The type of @p value
 * @tparam B The type of @p expected, of the same size
 * @param[in] value The value to check
 * @param[in] expected The expected value
 */
template <VectorLike A, VectorLike B>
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
void check_near(const Matrix<float, Size, Size>& value, const Matrix<float, Size, Size>& expected)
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

/**
 * @brief Whether a point deduces its type from components of these types.
 * @tparam C The types of the components
 */
template <typename... C>
concept DeducesPoint = requires(C... components) { Point{components...}; };

using Move3   = Translation<float, 3>;        ///< A 3D translation stage.
using Move2   = Translation<float, 2>;        ///< A 2D translation stage.
using MoveInt = Translation<std::int32_t, 3>; ///< A 3D integer translation stage.
} // namespace

TEST_CASE("kinds deduce their type as vectors do", "[math][transform]")
{
    STATIC_REQUIRE(std::is_same_v<decltype(Point{0.F, 0.F, -5.F}), Point<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Direction{1.0, 2.0}), Direction<double, 2>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Normal{0.F, 1.F, 0.F, 0.F}), Normal<float, 4>>);
    STATIC_REQUIRE(Point{1.F, 2.F, 3.F} == Vec3{1.F, 2.F, 3.F});

    // From a vector, a swizzle or another kind
    constexpr Vec4 wide{1.F, 2.F, 3.F, 1.F};
    STATIC_REQUIRE(std::is_same_v<decltype(Point{wide.xyz()}), Point<float, 3>>);
    STATIC_REQUIRE(Point{wide.xyz()} == Vec3{1.F, 2.F, 3.F});
    STATIC_REQUIRE(std::is_same_v<decltype(Direction{Vec2{1.F, 0.F}}), Direction<float, 2>>);
    constexpr Point corner{1.F, 2.F, 3.F};
    STATIC_REQUIRE(std::is_same_v<decltype(Point{corner}), Point<float, 3>>);
    STATIC_REQUIRE(std::is_same_v<decltype(Normal{corner}), Normal<float, 3>>);

    // Components of mixed types do not deduce, as for vectors
    STATIC_REQUIRE(DeducesPoint<float, float, float>);
    STATIC_REQUIRE(!DeducesPoint<float, int, double>);
}

TEST_CASE("values say what they stand for", "[math][transform]")
{
    // A plain Vec3 is not a point nor a direction: it does not compile
    STATIC_REQUIRE(!Pipes<Vec3<float>, Move3>);
    STATIC_REQUIRE(Pipes<Point<float, 3>, Move3>);
    STATIC_REQUIRE(Pipes<Direction<float, 3>, Move3>);
    STATIC_REQUIRE(Pipes<Normal<float, 3>, Move3>);
    STATIC_REQUIRE(Pipes<Vec4<float>, Move3>); // homogeneous, with its w

    // Mismatched dimensions and element types do not compile either
    STATIC_REQUIRE(!Pipes<Point<float, 2>, Move3>);
    STATIC_REQUIRE(!Pipes<Point<double, 3>, Move3>);
    STATIC_REQUIRE(!Pipes<Move2, Move3>);

    // A kind exists in any dimension, but a 4D one is not homogeneous
    // coordinates, through a stage or a matrix
    STATIC_REQUIRE(!Pipes<Point<float, 4>, Move3>);
    STATIC_REQUIRE(!Pipes<Direction<float, 4>, Mat4<float>>);
    STATIC_REQUIRE((Point<float, 4>{1, 2, 3, 4} - Point<float, 4>{})
                   == Direction<float, 4>{1, 2, 3, 4});

    // The precedence slip is a compile error, the parenthesized form works
    STATIC_REQUIRE(!PrecedenceSlipCompiles<Point<float, 3>, Move3, Vec3<float>>);
    STATIC_REQUIRE((Point{1.F, 2.F, 3.F} | translate(Vec3{1.F})) == Vec3{2.F, 3.F, 4.F});

    // The kind is kept through a chain, and reads as a vector
    constexpr auto moved = Point{1.F, 2.F, 3.F} | translate(Vec3{1.F}) | scale(Vec3{2.F});
    STATIC_REQUIRE(std::is_same_v<decltype(moved), const Point<float, 3>>);
    STATIC_REQUIRE(moved == Vec3{4.F, 6.F, 8.F});
    STATIC_REQUIRE(length2(moved) == 116);
    constexpr Vec3 plain = moved;
    STATIC_REQUIRE(plain == Vec3{4.F, 6.F, 8.F});

    // Swizzle views of a non-const vector become kinds and stages too
    Vec4 w{1.F, 2.F, 3.F, 4.F};
    STATIC_REQUIRE(std::same_as<decltype(point(w.xyz())), Point<float, 3>>);
    STATIC_REQUIRE(std::same_as<decltype(translate(w.xyz())), Move3>);
    CHECK(point(w.xyz()) == Vec3{1.F, 2.F, 3.F});
    CHECK(direction(w.zy()) == Vec2{3.F, 2.F});
    CHECK(normal(w.wzy()) == Vec3{4.F, 3.F, 2.F});
    CHECK((point(w.xy()) | translate(w.zw()) | scale(w.yx())) == Vec2{8.F, 6.F});

    // And one kind relabels another
    STATIC_REQUIRE(std::same_as<decltype(point(Direction{1.F, 2.F})), Point<float, 2>>);
}

TEST_CASE("points, directions and normals are vectors", "[math][transform]")
{
    using Point3 = Point<float, 3>;
    STATIC_REQUIRE(std::is_base_of_v<Vec3<float>, Point3>);
    STATIC_REQUIRE(sizeof(Point3) == sizeof(Vec3<float>));
    STATIC_REQUIRE(std::is_trivially_copyable_v<Point3>);
    STATIC_REQUIRE(std::ranges::random_access_range<Direction<float, 2>>);

    // The members, brace initialization and the constructors of a vector
    constexpr auto moved = Point{1.F, 2.F, 3.F} | translate(Vec3{1.F});
    STATIC_REQUIRE(moved.x() == 2 && moved.z() == 4);
    STATIC_REQUIRE(Vec3<float>{moved} == Vec3{2.F, 3.F, 4.F});
    STATIC_REQUIRE(moved.xz() == Vec2{2.F, 4.F});
    STATIC_REQUIRE(Point3{1, 2, 3} == Vec3{1.F, 2.F, 3.F});
    STATIC_REQUIRE(Point3{} == Vec3<float>{});
    STATIC_REQUIRE(Point3{Vec3{5.F, 6.F, 7.F}}.y() == 6);
    STATIC_REQUIRE([]
    {
        Point p{1.F, 2.F, 3.F};
        p.y() += 5;
        return p | translate(1.F, 0.F, 0.F);
    }() == Vec3{2.F, 7.F, 3.F});

    // Arithmetic with no kind of its own gives a plain vector, which does
    // not pipe
    STATIC_REQUIRE(std::is_same_v<decltype(moved * 2.F), Vec3<float>>);

    // A plain vector does not convert to a kind
    STATIC_REQUIRE(!std::is_convertible_v<Vec3<float>, Point3>);

    // A 3D kind is no 2D homogeneous vector, though it is a Vec3
    STATIC_REQUIRE(Pipes<Vec3<float>, Move2>);
    STATIC_REQUIRE(!Pipes<Point3, Move2>);
    STATIC_REQUIRE(Pipes<Vec3<float>, Mat3<float>>);
    STATIC_REQUIRE(!Pipes<Point3, Mat3<float>>);
    STATIC_REQUIRE(Pipes<Point3, Mat4<float>>);
}

TEST_CASE("arithmetic keeps the kind its result always has", "[math][transform]")
{
    using Point3     = Point<float, 3>;
    using Direction3 = Direction<float, 3>;
    using Normal3    = Normal<float, 3>;
    constexpr Point3 a{1, 2, 3};
    constexpr Point3 b{4, 6, 3};
    constexpr Direction3 d{1, 0, -1};
    constexpr Normal3 n{0, 2, 0};

    // Points and displacements
    STATIC_REQUIRE(std::same_as<decltype(b - a), Direction3>);
    STATIC_REQUIRE((b - a) == Vec3{3.F, 4.F, 0.F});
    STATIC_REQUIRE(std::same_as<decltype(a + d), Point3>);
    STATIC_REQUIRE(std::same_as<decltype(d + a), Point3>);
    STATIC_REQUIRE(std::same_as<decltype(a - d), Point3>);
    STATIC_REQUIRE((a + d) == Vec3{2.F, 2.F, 2.F});
    STATIC_REQUIRE((d + a) == (a + d));
    STATIC_REQUIRE((a - d) == Vec3{0.F, 2.F, 4.F});
    STATIC_REQUIRE((a + (b - a)) == b);

    // Displacements and normals among themselves and with scalars
    STATIC_REQUIRE(std::same_as<decltype(d + d), Direction3>);
    STATIC_REQUIRE(std::same_as<decltype(d - d), Direction3>);
    STATIC_REQUIRE(std::same_as<decltype(-d), Direction3>);
    STATIC_REQUIRE(std::same_as<decltype(d * 2.F), Direction3>);
    STATIC_REQUIRE(std::same_as<decltype(2.F * d), Direction3>);
    STATIC_REQUIRE(std::same_as<decltype(d / 2.F), Direction3>);
    STATIC_REQUIRE(std::same_as<decltype(-n), Normal3>);
    STATIC_REQUIRE(std::same_as<decltype(n * 2), Normal3>);
    STATIC_REQUIRE(std::same_as<decltype(2 * n), Normal3>);
    STATIC_REQUIRE(std::same_as<decltype(n / 2.F), Normal3>);
    STATIC_REQUIRE((d * 2.F) == Vec3{2.F, 0.F, -2.F});
    STATIC_REQUIRE((2.F * d) == (d * 2.F));
    STATIC_REQUIRE((d / 2.F) == Vec3{0.5F, 0.F, -0.5F});
    STATIC_REQUIRE((n / 2.F) == Vec3{0.F, 1.F, 0.F});
    STATIC_REQUIRE((-n) == Vec3{0.F, -2.F, 0.F});
    STATIC_REQUIRE((d + d - d) == d);

    // In place, returning the kind
    STATIC_REQUIRE([]
    {
        Point3 p{1, 2, 3};
        Direction3 step{1, 1, 1};
        static_assert(std::same_as<decltype(p += step), Point3&>);
        static_assert(std::same_as<decltype(step *= 2.F), Direction3&>);
        p += step;
        step *= 2.F;
        p -= step;
        step /= 2.F;
        step += Direction3{0, 0, 1};
        step -= Direction3{1, 0, 0};
        return p == Vec3{0.F, 1.F, 2.F} && step == Vec3{0.F, 1.F, 2.F};
    }());

    // Normalizing and the cross product
    STATIC_REQUIRE(std::same_as<decltype(normalize(d)), Direction3>);
    STATIC_REQUIRE(std::same_as<decltype(normalize(n)), Normal3>);
    CHECK(normalize(n) == Vec3{0.F, 1.F, 0.F});
    STATIC_REQUIRE(std::same_as<decltype(cross(d, d)), Normal3>);
    STATIC_REQUIRE(cross(Direction3{1, 0, 0}, Direction3{0, 1, 0}) == Vec3{0.F, 0.F, 1.F});

    // Anything else is a plain vector, as on vectors
    STATIC_REQUIRE(std::same_as<decltype(a + b), Vec3<float>>);
    STATIC_REQUIRE(std::same_as<decltype(a * 2.F), Vec3<float>>);
    STATIC_REQUIRE(std::same_as<decltype(d - a), Vec3<float>>);
    STATIC_REQUIRE(std::same_as<decltype(a - Vec3{1.F}), Vec3<float>>);
    STATIC_REQUIRE(std::same_as<decltype(d * d), Vec3<float>>);
    STATIC_REQUIRE(std::same_as<decltype(n + n), Vec3<float>>);
    STATIC_REQUIRE(std::same_as<decltype(d + n), Vec3<float>>);
    STATIC_REQUIRE(std::same_as<decltype(cross(d, Vec3{1.F})), Vec3<float>>);
    STATIC_REQUIRE(std::same_as<decltype(normalize(a)), Vec3<float>>);

    // In 2D and on integers too
    using Cell = Point<std::int32_t, 2>;
    STATIC_REQUIRE(std::same_as<decltype(Cell{5, 7} - Cell{1, 2}), Direction<std::int32_t, 2>>);
    STATIC_REQUIRE((Cell{5, 7} - Cell{1, 2}) == Vec2{4, 5});
}

TEST_CASE("kinds from arithmetic pipe by their kind", "[math][transform]")
{
    // The difference of two points moves as a direction
    constexpr Point<float, 3> a{1, 2, 3};
    constexpr Point<float, 3> b{4, 6, 3};
    constexpr auto move = translate(10.F, 0.F, 0.F);
    STATIC_REQUIRE(((b - a) | move) == (b - a));
    STATIC_REQUIRE(((b | move) - (a | move)) == (b - a));
    STATIC_REQUIRE(((a + (b - a)) | move) == Vec3{14.F, 6.F, 3.F});

    // The cross product of two directions stays perpendicular to both
    // through a non-uniform scale and a shear, as a normal does
    const auto stretch = scale(3.F, 1.F, 0.5F) | rotate(0.7F, Vec3{1.F, 2.F, 3.F})
                       | shear(Vec3{0.F}, Vec2{0.F, 0.4F}, Vec2{0.F}, Vec2{0.F});
    const Direction<float, 3> u{1, 2, 0};
    const Direction<float, 3> v{0, -1, 2};
    const Normal<float, 3> across = cross(u, v) | stretch;
    CHECK_THAT(dot(across, u | stretch), WithinAbs(0, 1e-5));
    CHECK_THAT(dot(across, v | stretch), WithinAbs(0, 1e-5));
}

TEST_CASE("translations move points but not directions or normals", "[math][transform]")
{
    constexpr auto move = translate(1.F, 2.F, 3.F);
    STATIC_REQUIRE((Point{4.F, 5.F, 6.F} | move) == Vec3{5.F, 7.F, 9.F});
    STATIC_REQUIRE((Direction{4.F, 5.F, 6.F} | move) == Vec3{4.F, 5.F, 6.F});
    STATIC_REQUIRE((Normal{0.F, 1.F, 0.F} | move) == Vec3{0.F, 1.F, 0.F});

    // Homogeneous coordinates follow their w
    STATIC_REQUIRE((Vec4{4.F, 5.F, 6.F, 1.F} | move) == Vec4{5.F, 7.F, 9.F, 1.F});
    STATIC_REQUIRE((Vec4{4.F, 5.F, 6.F, 0.F} | move) == Vec4{4.F, 5.F, 6.F, 0.F});
    STATIC_REQUIRE((Vec4{4.F, 5.F, 6.F, 2.F} | move) == Vec4{6.F, 9.F, 12.F, 2.F});

    // In 2D, and on integers: `|` is still bitwise OR between integer vectors
    STATIC_REQUIRE((Point{1.F, 1.F} | translate(2.F, 3.F)) == Vec2{3.F, 4.F});
    STATIC_REQUIRE((Vec2{4, 1} | 2) == Vec2{6, 3});
    STATIC_REQUIRE((Point{4, 1} | translate(Vec2{10, 20})) == Vec2{14, 21});
    STATIC_REQUIRE(Pipes<Point<std::int32_t, 3>, MoveInt>);
}

TEST_CASE("scales stretch points and directions, and normals the other way", "[math][transform]")
{
    constexpr auto squash = scale(2.F, 0.5F, 1.F);
    STATIC_REQUIRE((Point{1.F, 2.F, 3.F} | squash) == Vec3{2.F, 1.F, 3.F});
    STATIC_REQUIRE((Direction{1.F, 2.F, 3.F} | squash) == Vec3{2.F, 1.F, 3.F});

    // A 45 degree slope squashed in y: its normal tilts up, as the inverse transpose says
    constexpr Normal slope{1.F, 1.F, 0.F};
    STATIC_REQUIRE((slope | squash) == Vec3{0.5F, 2.F, 0.F});
    STATIC_REQUIRE((slope | squash) != (direction(slope) | squash));
}

TEST_CASE("rotations turn counterclockwise", "[math][transform]")
{
    const float quarter = HALF_PI<>;
    check_near(Point{1.F, 0.F, 0.F} | rotate(quarter, 0.F, 0.F, 1.F), Vec3{0.F, 1.F, 0.F});
    check_near(Point{0.F, 1.F, 0.F} | rotate(quarter, 1.F, 0.F, 0.F), Vec3{0.F, 0.F, 1.F});
    check_near(Point{0.F, 0.F, 1.F} | rotate(quarter, 0.F, 1.F, 0.F), Vec3{1.F, 0.F, 0.F});

    // The axis needs no normalizing; normals and directions turn alike
    check_near(Normal{1.F, 0.F, 0.F} | rotate(quarter, 0.F, 0.F, 5.F), Vec3{0.F, 1.F, 0.F});
    check_near(Direction{1.F, 0.F, 0.F} | rotate(quarter, 0.F, 0.F, 5.F), Vec3{0.F, 1.F, 0.F});

    // In 2D, about the origin
    check_near(Point{1.F, 0.F} | rotate(quarter), Vec2{0.F, 1.F});
}

TEST_CASE("a rotation turns one direction onto another, the shortest way", "[math][transform]")
{
    const std::array<std::pair<Vec3<float>, Vec3<float>>, 8> pairs{{
        {{0.F, 1.F, 0.F}, {1.F, 0.F, 0.F}},
        {{1.F, 2.F, 3.F}, {-4.F, 0.5F, 2.F}},
        {{0.F, 0.F, 2.F}, {0.F, 3.F, 3.F}},
        {{1.F, 1.F, 1.F}, {-1.F, -1.F, 0.9F}},
        {{0.F, 1.F, 0.F}, {1e-3F, -1.F, 0.F}},
        {{0.F, 1.F, 0.F}, {1e-6F, -1.F, 0.F}},
        {{3.F, -1.F, 2.F}, {3.F, -1.F, 2.001F}},
        {{0.F, 0.F, 1.F}, {0.F, 0.F, 7.F}},
    }};
    for (const auto& [from, to] : pairs)
    {
        const Rotation<float, 3> turn = rotate(from, to);

        // From onto to, keeping its length, by a rotation
        check_near(direction(from) | turn, normalize(to) * length(from));
        check_near(turn.basis * transpose(turn.basis), Mat3<float>::identity());
        CHECK_THAT(determinant(turn.basis), WithinAbs(1, 1e-5));

        // The same turn as the quaternion between them, away from opposite
        // directions, where its w cancels and it loses digits
        if (dot(normalize(from), normalize(to)) > -0.9F)
            check_near(turn.basis, Quat<float>::between(from, to).basis());
    }

    // The axis of the turn stays: it is the shortest way
    const Vec3 axis = cross(Vec3{1.F, 2.F, 3.F}, Vec3{-4.F, 0.5F, 2.F});
    check_near(axis | rotate(Vec3{1.F, 2.F, 3.F}, Vec3{-4.F, 0.5F, 2.F}).basis, axis);

    // The same direction gives the identity
    CHECK(rotate(Vec3{0.F, 2.F, 0.F}, Vec3{0.F, 1.F, 0.F}).basis == Mat3<float>::identity());

    // Opposite directions take a half turn about an axis perpendicular to them
    for (const Vec3 from : {Vec3{1.F, 0.F, 0.F}, Vec3{0.F, -2.F, 0.F}, Vec3{1.F, 2.F, 3.F}})
    {
        const Rotation<float, 3> half = rotate(from, -from);
        check_near(direction(from) | half, -from);
        check_near(half.basis * transpose(half.basis), Mat3<float>::identity());
        CHECK_THAT(determinant(half.basis), WithinAbs(1, 1e-5));
    }

    // Kinds, swizzles and doubles, and it pipes and chains as any stage
    const Vec4 wide{0.F, 0.F, 1.F, 9.F};
    check_near(Point{0.F, 0.F, 2.F} | rotate(Direction{0.F, 0.F, 1.F}, wide.zxy()),
               Vec3{2.F, 0.F, 0.F});
    check_near(Normal{0.F, 1.F, 0.F} | rotate(Vec3{0.F, 1.F, 0.F}, Vec3{1.F, 0.F, 0.F})
                   | translate(5.F, 0.F, 0.F),
               Vec3{1.F, 0.F, 0.F});
    STATIC_REQUIRE(
        std::is_same_v<decltype(rotate(Vec3<double>{}, Vec3<double>{})), Rotation<double, 3>>);
}

TEST_CASE("shear keeps its point in place", "[math][transform]")
{
    constexpr Vec3 center{1.F, 2.F, 3.F};
    constexpr auto sheared = shear(center, Vec2{0.5F, 0.F}, Vec2{0.F, 0.F}, Vec2{0.F, 0.25F});
    STATIC_REQUIRE((point(center) | sheared) == center);

    // x moves by 0.5 per unit of y above the point, z by 0.25
    STATIC_REQUIRE((Point{1.F, 4.F, 3.F} | sheared) == Vec3{2.F, 4.F, 3.5F});
    STATIC_REQUIRE((Direction{0.F, 2.F, 0.F} | sheared) == Vec3{1.F, 2.F, 0.5F});
}

TEST_CASE("chains apply left to right", "[math][transform]")
{
    constexpr Vec3 p{1.F, 2.F, 3.F};
    constexpr auto model = translate(1.F, 0.F, 0.F) | scale(Vec3{2.F});
    STATIC_REQUIRE((point(p) | model) == (p + Vec3{1.F, 0.F, 0.F}) * 2);
    STATIC_REQUIRE((point(p) | model) == (point(p) | translate(1.F, 0.F, 0.F) | scale(Vec3{2.F})));

    // The other order gives another result
    constexpr auto other = scale(Vec3{2.F}) | translate(1.F, 0.F, 0.F);
    STATIC_REQUIRE((point(p) | other) == p * 2 + Vec3{1.F, 0.F, 0.F});

    // Chains of chains, and a rotation in the middle
    const float quarter = HALF_PI<>;
    const auto turned   = model | rotate(quarter, 0.F, 0.F, 1.F) | translate(0.F, 0.F, 7.F);
    check_near(Point{0.F, 0.F, 0.F} | turned, Vec3{0.F, 2.F, 7.F});
}

TEST_CASE("chains invert exactly", "[math][transform]")
{
    constexpr auto model = translate(1.F, 2.F, 3.F) | scale(2.F, 4.F, 0.5F);
    constexpr Vec3 p{5.F, -1.F, 2.F};
    STATIC_REQUIRE((point(p) | model | inverse(model)) == p);
    STATIC_REQUIRE((point(p) | inverse(model) | model) == p);

    const auto turned = model | rotate(1.F, 1.F, 2.F, 3.F)
                      | shear(Vec3{1.F}, Vec2{0.5F, 0.F}, Vec2<float>{}, Vec2<float>{});
    check_near(point(p) | turned | inverse(turned), p);
    check_near(direction(p) | turned | inverse(turned), p);
    check_near(normal(p) | turned | inverse(turned), p);
}

TEST_CASE("chains fold to one matrix", "[math][transform]")
{
    constexpr Vec3 p{5.F, -1.F, 2.F};
    constexpr auto model = translate(1.F, 2.F, 3.F) | scale(2.F, 4.F, 0.5F);
    STATIC_REQUIRE(model.matrix() * Vec4{p, 1.F} == Vec4{point(p) | model, 1.F});
    STATIC_REQUIRE(
        model.matrix()
        == Mat4<float>::from_rows({2, 0, 0, 2}, {0, 4, 0, 8}, {0, 0, 0.5F, 1.5F}, {0, 0, 0, 1}));
    STATIC_REQUIRE(translate(1.F, 2.F).matrix()
                   == Mat3<float>::from_rows({1, 0, 1}, {0, 1, 2}, {0, 0, 1}));

    // A rotation and a shear in the chain, folded as a linear part and an offset
    const auto turned = model | rotate(0.7F, 0.F, 1.F, 0.F)
                      | shear(Vec3{1.F}, Vec2{0.5F, 0.F}, Vec2{0.F, 0.25F}, Vec2<float>{});
    check_near(turned.matrix() * Vec4{p, 1.F}, Vec4{point(p) | turned, 1.F});
    check_near(turned.normal_matrix(), inverse_transpose(Mat3<float>{turned.matrix()}));

    // affine() turns a matrix back into a stage
    check_near(point(p) | affine(turned.matrix()), point(p) | turned);
}

TEST_CASE("matrices join chains", "[math][transform]")
{
    constexpr Vec3 p{1.F, 2.F, 3.F};
    const auto model      = translate(0.F, 0.F, -5.F) | rotate(0.5F, 0.F, 1.F, 0.F);
    const Mat4 view       = look_at(Vec3{0.F, 2.F, 3.F}, Vec3{0.F, 0.F, -5.F}, Vec3{0.F, 1.F, 0.F});
    const Mat4 projection = perspective(radians(60.F), 1.5F, 0.1F, 100);

    // Homogeneous coordinates through model, view and projection: clip space
    const Vec4<float> clip = Vec4{p, 1.F} | model | view | projection;
    check_near(clip, projection * view * model.matrix() * Vec4{p, 1.F});

    // A point divides by w at a matrix: normalized device coordinates
    check_near(point(p) | model | view | projection, Vec3<float>{clip} / clip.w());
    check_near(point(p) | view, Vec3<float>{view * Vec4{p, 1.F}});

    // Two matrices chain into their product, in application order
    check_near(view | projection, projection * view);
    check_near((model | view).matrix(), view * model.matrix());
}

TEST_CASE("look_at moves the camera to the origin", "[math][transform]")
{
    const Vec3 eye{1.F, 2.F, 3.F};
    const Vec3 center{1.F, 2.F, -7.F};
    const Vec3 up{0.F, 1.F, 0.F};

    const Mat4<float> right = look_at(eye, center, up);
    check_near(point(eye) | right, Vec3{0.F, 0.F, 0.F});
    check_near(point(center) | right, Vec3{0.F, 0.F, -10.F});
    check_near(Point{2.F, 3.F, 3.F} | right, Vec3{1.F, 1.F, 0.F});

    // Left-handed, the camera looks down +z; +x stays to its right
    const Mat4<float> left = look_at<LeftHanded>(eye, center, up);
    check_near(point(center) | left, Vec3{0.F, 0.F, 10.F});
    check_near(Point{0.F, 2.F, 3.F} | left, Vec3{1.F, 0.F, 0.F});
}

TEST_CASE("2D shears, flattening and mirrors", "[math][transform]")
{
    // A 2D shear keeps its point in place, as the 3D one does
    constexpr auto slant = shear(1.F, 2.F, 0.5F, -1.F);
    STATIC_REQUIRE((Point{1.F, 2.F} | slant) == Vec2{1.F, 2.F});
    STATIC_REQUIRE((Point{1.F, 4.F} | slant) == Vec2{2.F, 4.F});
    STATIC_REQUIRE((Point{3.F, 2.F} | slant) == Vec2{3.F, 0.F});
    STATIC_REQUIRE((Direction{0.F, 2.F} | slant) == Vec2{1.F, 2.F});

    // Flattening drops the part along the normal, of any length
    const auto onto = flatten(Vec3{0.F, 0.F, 5.F});
    check_near(Point{1.F, 2.F, 3.F} | onto, Vec3{1.F, 2.F, 0.F});
    check_near(Point{3.F, 4.F} | flatten(Vec2{1.F, 1.F}), Vec2{-0.5F, 0.5F});

    // A mirror flips the part along the normal and undoes itself
    const auto across = mirror(0.F, 2.F, 0.F);
    check_near(Point{1.F, 2.F, 3.F} | across, Vec3{1.F, -2.F, 3.F});
    check_near(Point{1.F, 2.F, 3.F} | across | across, Vec3{1.F, 2.F, 3.F});
    check_near(Point{1.F, 0.F} | mirror(1.F, -1.F), Vec2{0.F, 1.F});
    check_near(Normal{0.F, 1.F, 0.F} | across, Vec3{0.F, -1.F, 0.F});

    // Swizzle views give the same stages, 2D and 3D
    Vec4 w{1.F, 2.F, 0.5F, -1.F};
    CHECK(shear(w.xy(), 0.5F, -1.F).matrix() == shear(Vec2{1.F, 2.F}, 0.5F, -1.F).matrix());
    CHECK(shear(w.xyz(), w.zw(), w.wz(), w.zz()).matrix()
          == shear(Vec3{1.F, 2.F, 0.5F}, Vec2{0.5F, -1.F}, Vec2{-1.F, 0.5F}, Vec2{0.5F, 0.5F})
                 .matrix());
}

TEST_CASE("stages take their components", "[math][transform]")
{
    // The element type is float unless a double or a named type says otherwise
    STATIC_REQUIRE(std::same_as<decltype(translate(0, 0, 2.F)), Move3>);
    STATIC_REQUIRE(std::same_as<decltype(translate(1, 2)), Move2>);
    STATIC_REQUIRE(std::same_as<decltype(translate(1, 2, 3.0)), Translation<double, 3>>);
    STATIC_REQUIRE(std::same_as<decltype(translate<std::int32_t>(1, 2, 3)), MoveInt>);
    STATIC_REQUIRE(translate(0, 0, 2.F).offset == Vec3{0.F, 0.F, 2.F});
    STATIC_REQUIRE(std::same_as<decltype(translate<float>(0, 0, -5)), Move3>);
    STATIC_REQUIRE(std::same_as<decltype(scale<double>(2, 1.F)), Scaling<double, 2>>);
    STATIC_REQUIRE(scale(2.F, 1, 3).factors == Vec3{2.F, 1.F, 3.F});
    STATIC_REQUIRE(std::same_as<decltype(scale(2.F, 3.F)), Scaling<float, 2>>);
    STATIC_REQUIRE((Point{1.F, 1.F, 1.F} | translate(0, 0, 2.F)) == Vec3{1.F, 1.F, 3.F});

    const float quarter = radians(90.F);
    check_near(Point{1.F, 0.F, 0.F} | rotate(quarter, 0, 0, 5),
               Point{1.F, 0.F, 0.F} | rotate(quarter, Vec3{0.F, 0.F, 1.F}));

    // shear(), flatten() and mirror() too
    STATIC_REQUIRE(shear(1, 2, 0.5F, -1).matrix() == shear(Vec2{1.F, 2.F}, 0.5F, -1.F).matrix());
    STATIC_REQUIRE(std::same_as<decltype(shear<double>(1, 2, 3, 4)), Affine<double, 2>>);
    STATIC_REQUIRE(std::same_as<decltype(flatten(0, 0, 1)), Affine<float, 3>>);
    STATIC_REQUIRE(std::same_as<decltype(mirror<double>(1, 0)), Affine<double, 2>>);
    check_near(Point{1.F, 2.F, 3.F} | flatten(0, 0, 5), Vec3{1.F, 2.F, 0.F});
    check_near(Point{1.F, 2.F, 3.F} | mirror(0, 2, 0), Vec3{1.F, -2.F, 3.F});
    check_near(Point{1.F, 0.F} | mirror(1, -1), Vec2{0.F, 1.F});
}

TEST_CASE("shapes move through the pipe by the kinds of their parts", "[math][transform]")
{
    // A translation moves positions but not directions or normals
    constexpr auto move      = translate(1.F, 2.F, 3.F);
    constexpr Ray<float> ray = Ray{Vec3{0.F}, Vec3{0.F, 0.F, -1.F}} | move;
    STATIC_REQUIRE(ray.origin == Vec3{1.F, 2.F, 3.F});
    STATIC_REQUIRE(ray.direction == Vec3{0.F, 0.F, -1.F});
    constexpr Segment<float> segment = Segment{Vec3{0.F}, Vec3{1.F}} | move;
    STATIC_REQUIRE(segment.start == Vec3{1.F, 2.F, 3.F});
    STATIC_REQUIRE(segment.end == Vec3{2.F, 3.F, 4.F});
    constexpr Plane<float> floor = Plane{Vec3{0.F, 2.F, 0.F}, 0.F} | move;
    STATIC_REQUIRE(floor.normal == Vec3{0.F, 2.F, 0.F});
    STATIC_REQUIRE(floor.distance == 4); // y = 2, in units of the length 2 of the normal

    // Through a stretch, every point of a shape lands on the moved shape
    const auto stretch = scale(3.F, 1.F, 0.5F) | rotate(0.7F, 1.F, 2.F, 3.F)
                       | shear(Vec3{1.F}, Vec2{0.F, 0.4F}, Vec2{0.F}, Vec2{0.F}) | move;
    const Ray tilted{Vec3{1.F, -2.F, 0.5F}, Vec3{0.3F, 1.F, -2.F}};
    const Line line{tilted.origin, tilted.direction};
    const Ray movedRay   = tilted | stretch;
    const Line movedLine = line | stretch;
    for (const float t : {0.F, 0.5F, 2.F})
    {
        check_near(movedRay.at(t), point(tilted.at(t)) | stretch);
        check_near(movedLine.at(-t), point(line.at(-t)) | stretch);
    }

    const Plane<float> plane = Plane<float>::through(Vec3{1.F, 2.F, -1.F}, Vec3{1.F, -1.F, 2.F});
    const Plane<float> movedPlane = plane | stretch;
    const std::array points{Point{1.F, 2.F, -1.F}, Point{3.F, 2.F, -2.F}, Point{0.F, 1.F, -1.F}};

    for (const Point<float, 3>& onPlane : points)
    {
        REQUIRE(dot(plane.normal, onPlane) == plane.distance);
        CHECK_THAT(dot(movedPlane.normal, onPlane | stretch), WithinAbs(movedPlane.distance, 1e-4));
    }

    // A triangle keeps its winding, and so the side its normal faces
    const Triangle triangle{Vec3{0.F}, Vec3{1.F, 0.F, 0.F}, Vec3{0.F, 1.F, 1.F}};
    const Triangle movedTriangle = triangle | stretch;
    check_near(movedTriangle.b, triangle.b | stretch);
    check_near(movedTriangle.normal(), normalize(triangle.normal() | stretch));

    // A mirror image reverses it
    const Triangle mirrored = triangle | mirror(1.F, 0.F, 0.F);
    check_near(mirrored.normal(), -normalize(triangle.normal() | mirror(1.F, 0.F, 0.F)));

    // An affine matrix moves them as its stage does, in 2D too
    const Mat4<float> matrix = stretch.matrix();
    check_near((tilted | matrix).origin, movedRay.origin);
    check_near((tilted | matrix).direction, movedRay.direction);
    CHECK_THAT((plane | matrix).distance, WithinAbs(movedPlane.distance, 1e-4));
    const auto turn2 = rotate(0.5F) | translate(1.F, 0.F);
    const Segment flat{Vec2{0.F}, Vec2{1.F, 0.F}};
    check_near((flat | turn2.matrix()).end, (flat | turn2).end);

    // Quaternions are stages too
    const Quat<float> quarter = Quat<float>::from_axis_angle(HALF_PI<float>, Vec3{0.F, 0.F, 1.F});
    check_near((ray | quarter).direction, Vec3{0.F, 0.F, -1.F});
    check_near((ray | quarter).origin, Vec3{-2.F, 1.F, 3.F});

    // The stage must fit the shape; a sphere has no pipe
    STATIC_REQUIRE(Pipes<Ray<float>, Move3>);
    STATIC_REQUIRE(!Pipes<Ray<float, 2>, Move3>);
    STATIC_REQUIRE(!Pipes<Ray<double>, Move3>);
    STATIC_REQUIRE(!Pipes<Triangle<float>, Move2>);
    STATIC_REQUIRE(Pipes<Plane<float, 2>, Move2>);
    STATIC_REQUIRE(!Pipes<Sphere<float>, Move3>);
    STATIC_REQUIRE(!Pipes<Sphere<float>, Mat4<float>>);
    STATIC_REQUIRE(!Pipes<Ray<float>, Mat3<float>>);
}
} // namespace aest::math::tests
