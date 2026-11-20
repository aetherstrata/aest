/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file SwizzleMembers.cppm
 * @brief Partition `aest.math:swizzle_members`, generated: every swizzle of
 *        2 to 4 components as a member, such as `v.zyx()`.
 *
 * Hidden from Doxygen: the members are listed in the swizzle docs instead.
 */
export module aest.math:swizzle_members;

import std;

//! @cond Doxygen_Suppress
namespace aest::math::detail
{
// Each member forwards to the swizzle<...>() member of the class that
// inherits it, aest::math::Vector or aest::math::Swizzle, which picks a
// view or a copy by the value category of the object
template <std::size_t Size>
struct SwizzleMembers
{};

template <>
struct SwizzleMembers<2>
{
    template <typename Self>
    [[nodiscard]] constexpr auto xx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 1>();
    }
};

template <>
struct SwizzleMembers<3>
{
    template <typename Self>
    [[nodiscard]] constexpr auto xx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto br(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 2>();
    }
};

template <>
struct SwizzleMembers<4>
{
    template <typename Self>
    [[nodiscard]] constexpr auto xx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto www(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xxww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xywx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xywy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xywz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xyww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xzww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto xwww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yxww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yywx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yywy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yywz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yyww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto yzww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ywww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zxww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zywx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zywy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zywz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zyww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zzww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto zwww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wxww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wywx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wywy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wywz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wyww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wzww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwxx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwxy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwxz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwxw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwyx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwyy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwyz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwyw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwzx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwzy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwzz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwzw(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwwx(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwwy(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwwz(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto wwww(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto br(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto raa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto baa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ara(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rrab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rraa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rgaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rbaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rarr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rarg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rarb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rara(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ragr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ragg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ragb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto raga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rabr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rabg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto rabb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto raba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto raar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto raag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto raab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto raaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<0, 3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto grab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto graa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto ggaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gbaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto garr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto garg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto garb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gara(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gagr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gagg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gagb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gaga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gabr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gabg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gabb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gaba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gaar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gaag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gaab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto gaaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<1, 3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto brab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto braa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bgaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bbaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto barr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto barg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto barb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bara(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bagr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bagg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto bagb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto baga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto babr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto babg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto babb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto baba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto baar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto baag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto baab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto baaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<2, 3, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto argr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto argg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto argb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto arab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto araa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 0, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aggr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aggg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aggb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto agaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 1, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abrr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abrg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abrb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abra(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abgr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abgg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abgb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abbr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abbg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abbb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto abaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 2, 3, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aarr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aarg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aarb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aara(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 0, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aagr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aagg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aagb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aaga(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 1, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aabr(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aabg(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aabb(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aaba(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 2, 3>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aaar(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3, 0>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aaag(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3, 1>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aaab(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3, 2>();
    }
    template <typename Self>
    [[nodiscard]] constexpr auto aaaa(this Self&& self) noexcept
    {
        return std::forward<Self>(self).template swizzle<3, 3, 3, 3>();
    }
};
} // namespace aest::math::detail
//! @endcond
