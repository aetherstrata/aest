/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Rotation.test.cpp
 * @brief Tests that quaternions, Euler angles, dual quaternions and the
 *        rotation functions match GLM.
 */

// The GTX extensions are experimental in GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Glm.hpp"

#include <glm/ext/matrix_transform.hpp>
#include <glm/gtx/dual_quaternion.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtx/matrix_interpolation.hpp>
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/vector_angle.hpp>

namespace aest::math::tests
{
namespace
{
/**
 * @brief Draws a random unit quaternion for aest and GLM.
 * @param[in,out] generator The random generator
 * @param[out] reference The same quaternion for GLM
 * @return The quaternion for aest.
 */
math::Quat<float> draw_rotation(std::mt19937& generator, glm::quat& reference)
{
    std::uniform_real_distribution<float> distribution(-1, 1);
    const glm::vec4 raw{distribution(generator), distribution(generator), distribution(generator),
                        distribution(generator)};
    const glm::vec4 unit = glm::normalize(raw);
    reference            = glm::quat::wxyz(unit.w, unit.x, unit.y, unit.z);
    return math::Quat<float>{unit.w, unit.x, unit.y, unit.z};
}

/**
 * @brief Checks one GLM order of Euler angles, named by its matrix product
 *        `A * B * C`, against aest's order `<C, B, A>`, which applies `C`
 *        first and so lists it first.
 * @tparam A The first axis of GLM's name
 * @tparam B The second axis of GLM's name
 * @tparam C The third axis of GLM's name
 * @param[in] build GLM's `eulerAngleABC`
 * @param[in] extract GLM's `extractEulerAngleABC`
 */
template <std::size_t A, std::size_t B, std::size_t C>
void check_euler(glm::mat4 (*build)(const float&, const float&, const float&),
                 void (*extract)(const glm::mat4&, float&, float&, float&))
{
    std::mt19937 generator(std::uint32_t{A * 9 + B * 3 + C});
    std::uniform_real_distribution<float> distribution(-3, 3);
    for (std::int32_t trial = 0; trial < 50; ++trial)
    {
        const float t1            = distribution(generator);
        const float t2            = distribution(generator);
        const float t3            = distribution(generator);
        const glm::mat4 reference = build(t1, t2, t3);
        check_near(math::rotate<C, B, A>(t3, t2, t1).matrix(), reference, 1e-5F);
        check_near(math::Quat<float>::from_euler<C, B, A>(t3, t2, t1).matrix(), reference, 1e-5F);

        float e1 = 0;
        float e2 = 0;
        float e3 = 0;
        extract(reference, e1, e2, e3);
        const math::Vec3<float> found =
            math::euler_angles<C, B, A>(math::rotate<C, B, A>(t3, t2, t1).matrix());
        check_near(math::Vec4<float>{found, 0}, glm::vec4{e3, e2, e1, 0}, 1e-3F);
    }
}
} // namespace

TEST_CASE("quaternions match GLM", "[math][glm]")
{
    const math::Quat<float> q{4, 1, 2, 3};
    const glm::quat reference = glm::quat::wxyz(4, 1, 2, 3);
    CHECK(same_bytes(q, reference));

    std::mt19937 generator(1234);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::quat ga;
        glm::quat gb;
        const math::Quat<float> a = draw_rotation(generator, ga);
        const math::Quat<float> b = draw_rotation(generator, gb);
        glm::vec4 v;
        const math::Vec4 vv = draw(generator, -3, 3, v);
        const math::Vec3<float> v3{vv};
        const glm::vec3 g3{v};

        check_near(a * b, ga * gb, 1e-5F);
        check_near(math::Vec4<float>{a * v3, 0}, glm::vec4{ga * g3, 0}, 1e-5F);
        check_near(math::Vec4<float>{math::point(v3) | a, 0}, glm::vec4{ga * g3, 0}, 1e-5F);
        check_near(math::Mat4<float>{a.basis()}, glm::mat4{glm::mat3_cast(ga)}, 1e-5F);
        check_near(a.matrix(), glm::mat4_cast(ga), 1e-5F);
        check_near(math::Quat<float>::from_matrix(a.basis()), glm::quat_cast(glm::mat3_cast(ga)),
                   1e-5F);
        check_near(math::inverse(a), glm::inverse(ga), 1e-5F);
        check_near(math::conjugate(a), glm::conjugate(ga), 0);
        check_near(math::normalize(a * 3.F), glm::normalize(ga * 3.F), 1e-6F);
        CHECK_THAT(math::dot(a, b), WithinRel(glm::dot(ga, gb), 1e-5F) || WithinAbs(0, 1e-6F));
        CHECK_THAT(math::length(a * 2.F), WithinRel(glm::length(ga * 2.F), 1e-6F));
        // GLM's angle runs to 2 pi; aest gives the turn under pi, about the opposite axis
        const math::AxisAngle<float> parts = math::axis_angle(a);
        const bool over                    = glm::angle(ga) > math::PI<float>;
        const float glmAngle    = over ? math::TWO_PI<float> - glm::angle(ga) : glm::angle(ga);
        const glm::vec3 glmAxis = over ? -glm::axis(ga) : glm::axis(ga);
        CHECK_THAT(parts.angle, WithinRel(glmAngle, 1e-4F) || WithinAbs(0, 1e-4F));
        check_near(math::Vec4<float>{parts.axis, 0}, glm::vec4{glmAxis, 0}, 1e-4F);

        const float t = (vv.w() + 3) / 6;
        check_near(math::slerp(a, b, t), glm::slerp(ga, gb, t), 1e-4F);
        check_near(math::slerp(a, b, t, 2), glm::slerp(ga, gb, t, 2), 1e-4F);

        // GLM's angleAxis wants a unit axis; aest normalizes it
        const glm::vec3 unitAxis = glm::normalize(g3);
        check_near(math::Quat<float>::from_axis_angle(vv.w(), v3), glm::angleAxis(v.w, unitAxis),
                   1e-5F);

        const math::Vec3 euler{vv.x() * 0.4F, vv.y() * 0.4F, vv.z() * 0.4F};
        const glm::vec3 glmEuler{v.x * 0.4F, v.y * 0.4F, v.z * 0.4F};
        // GLM's quat(vec3) and eulerAngles turn about x, then y, then z
        using math::letters::X;
        using math::letters::Y;
        using math::letters::Z;
        check_near(math::Quat<float>::from_euler<X, Y, Z>(euler.x(), euler.y(), euler.z()),
                   glm::quat{glmEuler}, 1e-5F);
        check_near(math::Vec4<float>{math::euler_angles<X, Y, Z>(a), 0},
                   glm::vec4{glm::eulerAngles(ga), 0}, 1e-4F);

        const math::Vec3<float> look = math::normalize(v3);
        check_near(math::Quat<float>::look_toward(look, math::Vec3<float>{0, 1, 0}),
                   glm::quatLookAtRH(unitAxis, glm::vec3{0, 1, 0}), 1e-4F);
        check_near(
            math::Quat<float>::look_toward<math::LeftHanded>(look, math::Vec3<float>{0, 1, 0}),
            glm::quatLookAtLH(unitAxis, glm::vec3{0, 1, 0}), 1e-4F);
    }
}

TEST_CASE("Euler angles match GLM in every order", "[math][glm]")
{
    using math::letters::X;
    using math::letters::Y;
    using math::letters::Z;
    check_near(math::rotate<X>(0.7F).matrix(), glm::eulerAngleX(0.7F), 1e-6F);
    check_near(math::rotate<Y>(0.7F).matrix(), glm::eulerAngleY(0.7F), 1e-6F);
    check_near(math::rotate<Z>(0.7F).matrix(), glm::eulerAngleZ(0.7F), 1e-6F);
    check_near(math::rotate<Y, X>(0.7F, -1.2F).matrix(), glm::eulerAngleXY(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<X, Y>(0.7F, -1.2F).matrix(), glm::eulerAngleYX(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<Z, X>(0.7F, -1.2F).matrix(), glm::eulerAngleXZ(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<X, Z>(0.7F, -1.2F).matrix(), glm::eulerAngleZX(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<Z, Y>(0.7F, -1.2F).matrix(), glm::eulerAngleYZ(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<Y, Z>(0.7F, -1.2F).matrix(), glm::eulerAngleZY(-1.2F, 0.7F), 1e-6F);
    check_near(math::rotate<Z, X, Y>(0.3F, 0.7F, -1.2F).matrix(),
               glm::yawPitchRoll(-1.2F, 0.7F, 0.3F), 1e-6F);

    check_euler<X, Y, Z>(glm::eulerAngleXYZ<float>, glm::extractEulerAngleXYZ<float>);
    check_euler<X, Z, Y>(glm::eulerAngleXZY<float>, glm::extractEulerAngleXZY<float>);
    check_euler<Y, X, Z>(glm::eulerAngleYXZ<float>, glm::extractEulerAngleYXZ<float>);
    check_euler<Y, Z, X>(glm::eulerAngleYZX<float>, glm::extractEulerAngleYZX<float>);
    check_euler<Z, X, Y>(glm::eulerAngleZXY<float>, glm::extractEulerAngleZXY<float>);
    check_euler<Z, Y, X>(glm::eulerAngleZYX<float>, glm::extractEulerAngleZYX<float>);
    check_euler<X, Y, X>(glm::eulerAngleXYX<float>, glm::extractEulerAngleXYX<float>);
    check_euler<X, Z, X>(glm::eulerAngleXZX<float>, glm::extractEulerAngleXZX<float>);
    check_euler<Y, X, Y>(glm::eulerAngleYXY<float>, glm::extractEulerAngleYXY<float>);
    check_euler<Y, Z, Y>(glm::eulerAngleYZY<float>, glm::extractEulerAngleYZY<float>);
    check_euler<Z, X, Z>(glm::eulerAngleZXZ<float>, glm::extractEulerAngleZXZ<float>);
    check_euler<Z, Y, Z>(glm::eulerAngleZYZ<float>, glm::extractEulerAngleZYZ<float>);
}

TEST_CASE("rotations between directions, axis-angle and interpolation match GLM", "[math][glm]")
{
    std::mt19937 generator(5678);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::vec4 x;
        glm::vec4 y;
        glm::vec4 r;
        const math::Vec3 vx = math::normalize(math::Vec3<float>{draw(generator, -1, 1, x)});
        const math::Vec3 vy = math::normalize(math::Vec3<float>{draw(generator, -1, 1, y)});
        const math::Vec3<float> vr{draw(generator, -1, 1, r)};
        const glm::vec3 gx = glm::normalize(glm::vec3{x});
        const glm::vec3 gy = glm::normalize(glm::vec3{y});
        const glm::vec3 gr{r};
        const float t                = (r.w + 1) / 2;
        const math::Quat<float> turn = math::Quat<float>::between(vx, vy);
        const glm::quat glmTurn      = glm::rotation(gx, gy);
        CHECK_THAT(std::abs(math::dot(
                       turn, math::Quat<float>{glmTurn.w, glmTurn.x, glmTurn.y, glmTurn.z})),
                   WithinAbs(1, 1e-4F));

        // Rotations by angles under pi, where the axis is unambiguous
        const float angle           = (t + 0.05F) * 2.8F;
        const glm::mat4 glmRotation = glm::rotate(glm::mat4{1}, angle, gx);
        const math::Mat4 rotation   = math::rotate(angle, vx).matrix();
        glm::vec3 glmAxis{0};
        float glmAngle = 0;
        glm::axisAngle(glmRotation, glmAxis, glmAngle);
        const math::AxisAngle<float> found = math::axis_angle(rotation);
        CHECK_THAT(found.angle, WithinAbs(glmAngle, 1e-3F));
        check_near(math::Vec4<float>{found.axis, 0}, glm::vec4{glmAxis, 0}, 1e-3F);

        const glm::mat4 glmFrom =
            glm::translate(glm::mat4{1}, gr) * glm::mat4_cast(glm::rotation(gx, gy));
        const glm::mat4 glmTo =
            glm::translate(glm::mat4{1}, gx) * glm::rotate(glm::mat4{1}, angle, gy);
        const math::Mat4<float> from =
            (math::Quat<float>::between(vx, vy) | math::translate(vr)).matrix();
        const math::Mat4 to = (math::rotate(angle, vy) | math::translate(vx)).matrix();
        check_near(math::interpolate(from, to, t), glm::interpolate(glmFrom, glmTo, t), 1e-3F);
    }
}

TEST_CASE("dual quaternions match GLM", "[math][glm]")
{
    std::mt19937 generator(4321);
    for (std::int32_t trial = 0; trial < 100; ++trial)
    {
        glm::quat ga;
        glm::quat gb;
        const math::Quat<float> qa = draw_rotation(generator, ga);
        const math::Quat<float> qb = draw_rotation(generator, gb);
        glm::vec4 v;
        const math::Vec4 vv = draw(generator, -3, 3, v);
        glm::vec4 u;
        const math::Vec4 uu = draw(generator, -3, 3, u);
        const math::Vec3<float> ta{vv};
        const math::Vec3<float> tb{uu};

        const math::DualQuat<float> a{qa, ta};
        const math::DualQuat<float> b{qb, tb};
        const glm::dualquat da{ga, glm::vec3{v}};
        const glm::dualquat db{gb, glm::vec3{u}};
        const auto check_dual = [](const math::DualQuat<float>& value,
                                   const glm::dualquat& reference, const float tolerance)
        {
            check_near(value.real, reference.real, tolerance);
            check_near(value.dual, reference.dual, tolerance);
        };

        check_dual(a, da, 1e-5F);
        check_dual(a * b, da * db, 1e-5F);
        check_dual(math::inverse(a), glm::inverse(da), 1e-5F);
        check_dual(math::normalize(a * 3.F), glm::normalize(da * 3.F), 1e-5F);
        check_dual(math::DualQuat<float>{a.columns()}, glm::dualquat_cast(glm::mat2x4_cast(da)),
                   1e-5F);
        check_near(a.columns(), glm::mat2x4_cast(da), 1e-5F);
        check_near(math::Vec4<float>{a * tb, 0}, glm::vec4{da * glm::vec3{u}, 0}, 1e-4F);
        check_near(math::Vec4<float>{math::point(tb) | a, 0}, glm::vec4{da * glm::vec3{u}, 0},
                   1e-4F);
        check_near(a.matrix(), glm::mat4{glm::transpose(glm::mat3x4_cast(da))}, 1e-4F);
        // Either sign is the same transform: compare what they do
        const glm::dualquat fromMatrix = glm::dualquat_cast(glm::mat3x4_cast(da));
        check_near(
            math::Vec4<float>{math::point(tb) | math::DualQuat<float>::from_matrix(a.matrix()), 0},
            glm::vec4{fromMatrix * glm::vec3{u}, 0}, 1e-4F);

        // GLM's lerp is the unnormalized blend of nlerp
        const float t = (vv.w() + 3) / 6;
        check_dual(math::nlerp(a, b, t), glm::normalize(glm::lerp(da, db, t)), 1e-4F);
    }
}
} // namespace aest::math::tests
