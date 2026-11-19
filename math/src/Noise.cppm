/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Noise.cppm
 * @brief Partition `aest.math:noise`: classic Perlin noise, periodic or
 *        not, and simplex noise, in 2 to 4 dimensions, as GLM's `gtc/noise`.
 *
 * The algorithms are those of webgl-noise, Copyright (C) 2011 Ashima Arts
 * and Copyright (C) 2011-2016 Stefan Gustavson, distributed under the MIT
 * License, whose text is in LICENSE.md.
 *
 * They hash with a permutation polynomial instead of a table, and call
 * `<cmath>`, so they run at run time.
 *
 * @see Stefan Gustavson, "Simplex noise demystified", 2005.
 */
export module aest.math:noise;

import std;
import :common;
import :geometric;
import :vector;
import :vector_like;

namespace aest::math::detail
{
/**
 * @brief Reduces modulo 289 by multiplying with its reciprocal, as GLM's
 *        `mod289` does.
 * @tparam T The floating-point type
 * @param[in] x The value
 * @return `x - floor(x / 289) * 289`, with the division as a product.
 */
template <std::floating_point T>
inline T mod289(const T x)
{
    return x - std::floor(x * (T{1} / T{289})) * T{289};
}

/**
 * @brief The permutation polynomial that hashes the lattice, `(34x + 1) x`
 *        modulo 289.
 * @tparam T The floating-point type
 * @param[in] x The value, a whole number in [0, 289)
 * @return The permuted value.
 */
template <std::floating_point T>
inline T permute(const T x)
{
    return mod289((x * T{34} + T{1}) * x);
}

/**
 * @brief Reduces each component modulo 289 by multiplying with its
 *        reciprocal, as GLM's `mod289` does.
 * @tparam T The floating-point type
 * @tparam N The number of components
 * @param[in] x The values
 * @return `x - floor(x / 289) * 289`, per component.
 */
template <std::floating_point T, std::size_t N>
inline Vector<T, N> mod289(const Vector<T, N>& x)
{
    return x - floor(x * (T{1} / T{289})) * T{289};
}

/**
 * @brief The permutation polynomial, per component.
 * @tparam T The floating-point type
 * @tparam N The number of components
 * @param[in] x The values, whole numbers in [0, 289)
 * @return `mod289((34x + 1) x)`, per component.
 */
template <std::floating_point T, std::size_t N>
inline Vector<T, N> permute(const Vector<T, N>& x)
{
    return mod289((x * T{34} + T{1}) * x);
}

/**
 * @brief A first-order approximation of `1 / sqrt(r)` near `r = 0.7`, which
 *        normalizes the gradients.
 * @tparam T The floating-point type
 * @param[in] r The squared length of a gradient
 * @return `1.79284291400159 - 0.85373472095314 r`.
 */
template <std::floating_point T>
constexpr T taylor_inverse_sqrt(const T r)
{
    return static_cast<T>(1.79284291400159) - static_cast<T>(0.85373472095314) * r;
}

/**
 * @brief The quintic fade curve `6t^5 - 15t^4 + 10t^3`, per component.
 * @tparam T The floating-point type
 * @tparam N The number of components
 * @param[in] t The fractional positions, in [0, 1]
 * @return The faded positions.
 */
template <std::floating_point T, std::size_t N>
constexpr Vector<T, N> fade(const Vector<T, N>& t)
{
    return (t * t * t) * (t * (t * T{6} - T{15}) + T{10});
}

/**
 * @brief Linear blend of two scalars, as GLM's scalar `mix`.
 * @tparam T The floating-point type
 * @param[in] x The value at 0
 * @param[in] y The value at 1
 * @param[in] a The position between them
 * @return `x * (1 - a) + y * a`.
 */
template <std::floating_point T>
constexpr T blend(const T x, const T y, const T a)
{
    return x * (T{1} - a) + y * a;
}

/**
 * @brief Normalizes a gradient with taylor_inverse_sqrt() and projects the
 *        offset to its corner on it.
 * @tparam T The floating-point type
 * @tparam N The dimension
 * @param[in] gradient The gradient at the corner
 * @param[in] offset The position relative to the corner
 * @return The corner's contribution, `dot(normalized gradient, offset)`.
 */
template <std::floating_point T, std::size_t N>
constexpr T corner(Vector<T, N> gradient, const Vector<T, N>& offset)
{
    gradient *= taylor_inverse_sqrt(dot(gradient, gradient));
    return dot(gradient, offset);
}

/**
 * @brief Classic Perlin noise in 2D, from the lattice corners: the shared
 *        body of the periodic and the plain forms.
 * @tparam T The floating-point type
 * @param[in] corners The lattice coordinates of the corners `(x0, y0, x1,
 *                    y1)`, already reduced
 * @param[in] offsets The position relative to the corners `(x0, y0, x1, y1)`
 * @return The noise, about [-1, 1].
 */
template <std::floating_point T>
inline T perlin2(const Vec4<T>& corners, const Vec4<T>& offsets)
{
    const Vec4<T> ix{corners.x(), corners.z(), corners.x(), corners.z()};
    const Vec4<T> iy{corners.y(), corners.y(), corners.w(), corners.w()};
    const Vec4<T> fx{offsets.x(), offsets.z(), offsets.x(), offsets.z()};
    const Vec4<T> fy{offsets.y(), offsets.y(), offsets.w(), offsets.w()};

    const Vec4<T> i  = permute(permute(ix) + iy);
    Vec4<T> gx       = fract(i / T{41}) * T{2} - T{1};
    const Vec4<T> gy = abs(gx) - T{1} / T{2};
    gx               = gx - floor(gx + T{1} / T{2});

    // The corners in lane order: 00, 10, 01, 11
    std::array<T, 4> n{};
    for (const auto [value, x, y, offsetX, offsetY] : std::views::zip(n, gx, gy, fx, fy))
        value = corner(Vec2<T>{x, y}, Vec2<T>{offsetX, offsetY});

    const Vec2<T> faded  = fade(Vec2<T>{offsets.x(), offsets.y()});
    const Vec2<T> alongX = lerp(Vec2<T>{n[0], n[2]}, Vec2<T>{n[1], n[3]}, faded.x());
    return static_cast<T>(2.3) * blend(alongX.x(), alongX.y(), faded.y());
}

/**
 * @brief The gradients of a 3D lattice slice from their hashes, as
 *        webgl-noise derives them.
 * @tparam Divide Whether to divide by 7, as GLM's periodic form does, rather
 *                than multiply by its reciprocal
 * @tparam T The floating-point type
 * @param[in] hashes The hashes of the 4 corners of the slice
 * @return The x, y and z components of the 4 gradients.
 */
template <bool Divide, std::floating_point T>
inline std::array<Vec4<T>, 3> gradients3(const Vec4<T>& hashes)
{
    const auto seventh = [](const Vec4<T>& value)
    {
        if constexpr (Divide)
            return value / T{7};
        else
            return value * static_cast<T>(1.0 / 7.0);
    };
    const T half     = T{1} / T{2};
    Vec4<T> gx       = seventh(hashes);
    Vec4<T> gy       = fract(seventh(floor(gx))) - half;
    gx               = fract(gx);
    const Vec4<T> gz = Vec4<T>{half} - abs(gx) - abs(gy);
    const Vec4<T> sz = step(gz, Vec4<T>{});
    gx -= sz * (step(T{0}, gx) - half);
    gy -= sz * (step(T{0}, gy) - half);
    return {gx, gy, gz};
}

/**
 * @brief Classic Perlin noise in 3D, from the lattice corners: the shared
 *        body of the periodic and the plain forms.
 * @tparam Divide Whether the gradients divide by 7, see gradients3()
 * @tparam T The floating-point type
 * @param[in] low The lower lattice corner, already reduced
 * @param[in] high The upper lattice corner, already reduced
 * @param[in] offset The position relative to the lower corner
 * @return The noise, about [-1, 1].
 */
template <bool Divide, std::floating_point T>
inline T perlin3(const Vec3<T>& low, const Vec3<T>& high, const Vec3<T>& offset)
{
    const Vec3<T> offsetHigh = offset - T{1};
    const Vec4<T> ix{low.x(), high.x(), low.x(), high.x()};
    const Vec4<T> iy{low.y(), low.y(), high.y(), high.y()};
    const Vec4<T> ixy = permute(permute(ix) + iy);

    // Two slices, at z0 and z1; the lanes of each are the corners 00, 10, 01, 11
    std::array<T, 8> n{};
    for (std::size_t slice = 0; slice < 2; ++slice)
    {
        const auto [gx, gy, gz] =
            gradients3<Divide>(permute(ixy + Vec4<T>{slice == 0 ? low.z() : high.z()}));
        for (std::size_t lane = 0; lane < 4; ++lane)
        {
            const Vec3<T> at{(lane & 1U) != 0 ? offsetHigh.x() : offset.x(),
                             (lane & 2U) != 0 ? offsetHigh.y() : offset.y(),
                             slice != 0 ? offsetHigh.z() : offset.z()};
            n[slice * 4 + lane] = corner(Vec3<T>{gx[lane], gy[lane], gz[lane]}, at);
        }
    }

    const Vec3<T> faded = fade(offset);
    const Vec4<T> alongZ =
        lerp(Vec4<T>{n[0], n[1], n[2], n[3]}, Vec4<T>{n[4], n[5], n[6], n[7]}, faded.z());
    const Vec2<T> alongY =
        lerp(Vec2<T>{alongZ.x(), alongZ.y()}, Vec2<T>{alongZ.z(), alongZ.w()}, faded.y());
    return static_cast<T>(2.2) * blend(alongY.x(), alongY.y(), faded.x());
}

/**
 * @brief The gradients of a 4D lattice slice from their hashes, as
 *        webgl-noise derives them.
 * @tparam T The floating-point type
 * @param[in] hashes The hashes of the 4 corners of the slice
 * @return The x, y, z and w components of the 4 gradients.
 */
template <std::floating_point T>
inline std::array<Vec4<T>, 4> gradients4(const Vec4<T>& hashes)
{
    const T half     = T{1} / T{2};
    Vec4<T> gx       = hashes / T{7};
    Vec4<T> gy       = floor(gx) / T{7};
    Vec4<T> gz       = floor(gy) / T{6};
    gx               = fract(gx) - half;
    gy               = fract(gy) - half;
    gz               = fract(gz) - half;
    const Vec4<T> gw = Vec4<T>{static_cast<T>(0.75)} - abs(gx) - abs(gy) - abs(gz);
    const Vec4<T> sw = step(gw, Vec4<T>{});
    gx -= sw * (step(T{0}, gx) - half);
    gy -= sw * (step(T{0}, gy) - half);
    return {gx, gy, gz, gw};
}

/**
 * @brief Classic Perlin noise in 4D, from the lattice corners: the shared
 *        body of the periodic and the plain forms.
 * @tparam T The floating-point type
 * @param[in] low The lower lattice corner, already reduced
 * @param[in] high The upper lattice corner, already reduced
 * @param[in] offset The position relative to the lower corner
 * @return The noise, about [-1, 1].
 */
template <std::floating_point T>
inline T perlin4(const Vec4<T>& low, const Vec4<T>& high, const Vec4<T>& offset)
{
    const Vec4<T> offsetHigh = offset - T{1};
    const Vec4<T> ix{low.x(), high.x(), low.x(), high.x()};
    const Vec4<T> iy{low.y(), low.y(), high.y(), high.y()};
    const Vec4<T> ixy = permute(permute(ix) + iy);

    // Four slices, at (z0, w0), (z0, w1), (z1, w0) and (z1, w1); the lanes of
    // each are the corners 00, 10, 01, 11
    std::array<T, 16> n{};
    for (std::size_t slice = 0; slice < 4; ++slice)
    {
        const bool z1               = slice >= 2;
        const bool w1               = (slice & 1U) != 0;
        const auto [gx, gy, gz, gw] = gradients4(permute(
            permute(ixy + Vec4<T>{z1 ? high.z() : low.z()}) + Vec4<T>{w1 ? high.w() : low.w()}));
        for (std::size_t lane = 0; lane < 4; ++lane)
        {
            const Vec4<T> at{(lane & 1U) != 0 ? offsetHigh.x() : offset.x(),
                             (lane & 2U) != 0 ? offsetHigh.y() : offset.y(),
                             z1 ? offsetHigh.z() : offset.z(), w1 ? offsetHigh.w() : offset.w()};
            n[slice * 4 + lane] = corner(Vec4<T>{gx[lane], gy[lane], gz[lane], gw[lane]}, at);
        }
    }

    const Vec4<T> faded = fade(offset);
    const auto slice    = [&n](const std::size_t index)
    {
        return Vec4<T>{n[index * 4], n[index * 4 + 1], n[index * 4 + 2], n[index * 4 + 3]};
    };
    const Vec4<T> lowZ   = lerp(slice(0), slice(1), faded.w());
    const Vec4<T> highZ  = lerp(slice(2), slice(3), faded.w());
    const Vec4<T> alongZ = lerp(lowZ, highZ, faded.z());
    const Vec2<T> alongY =
        lerp(Vec2<T>{alongZ.x(), alongZ.y()}, Vec2<T>{alongZ.z(), alongZ.w()}, faded.y());
    return static_cast<T>(2.2) * blend(alongY.x(), alongY.y(), faded.x());
}

/**
 * @brief A gradient on the 4D simplex lattice from its hash, as
 *        webgl-noise's `grad4`.
 * @tparam T The floating-point type
 * @param[in] hash The hash of the corner
 * @param[in] scale The scales `(1/294, 1/49, 1/7, 0)`
 * @return The gradient, not normalized.
 */
template <std::floating_point T>
inline Vec4<T> gradient4(const T hash, const Vec4<T>& scale)
{
    Vec3<T> xyz =
        floor(fract(Vec3<T>{hash} * Vec3<T>{scale.x(), scale.y(), scale.z()}) * T{7}) * scale.z()
        - T{1};
    const T w = static_cast<T>(1.5) - dot(abs(xyz), Vec3<T>{T{1}});
    // 1 where a component is negative
    const auto negative = [](const T value)
    {
        return value < T{0} ? T{1} : T{0};
    };
    const Vec3<T> signs{negative(xyz.x()), negative(xyz.y()), negative(xyz.z())};
    xyz = xyz + (signs * T{2} - T{1}) * negative(w);
    return {xyz, w};
}
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief Classic Perlin noise, GLM `perlin`.
 * @tparam V A vector-like type of 2 to 4 floating-point elements
 * @param[in] position The position
 * @return The noise at @p position, smooth and about [-1, 1]; 0 at whole
 *         coordinates.
 */
template <FloatVectorLike V>
inline ValueTypeOf<V> perlin(const V& position)
{
    using T = ValueTypeOf<V>;
    const VectorOf<V> p{position};
    if constexpr (SIZE_OF<V> == 2)
    {
        const Vec4<T> xyxy{p.x(), p.y(), p.x(), p.y()};
        const Vec4<T> corners = mod(floor(xyxy) + Vec4<T>{0, 0, 1, 1}, T{289});
        return detail::perlin2(corners, fract(xyxy) - Vec4<T>{0, 0, 1, 1});
    }
    else if constexpr (SIZE_OF<V> == 3)
    {
        const Vec3<T> low = floor(p);
        return detail::perlin3<false>(detail::mod289(low), detail::mod289(low + T{1}), fract(p));
    }
    else if constexpr (SIZE_OF<V> == 4)
    {
        const Vec4<T> low = floor(p);
        return detail::perlin4(mod(low, T{289}), mod(low + T{1}, T{289}), fract(p));
    }
    else
    {
        static_assert(false, "perlin() takes 2 to 4 components");
    }
}

/**
 * @brief Periodic classic Perlin noise, GLM `perlin(position, rep)`: it
 *        repeats every @p period along each axis, so it tiles.
 * @tparam V A vector-like type of 2 to 4 floating-point elements
 * @tparam P The type of @p period, like @p V
 * @param[in] position The position
 * @param[in] period The period along each axis, a positive whole number
 * @return The noise at @p position, smooth and about [-1, 1].
 */
template <FloatVectorLike V, SameShape<V> P>
inline ValueTypeOf<V> perlin(const V& position, const P& period)
{
    using T = ValueTypeOf<V>;
    const VectorOf<V> p{position};
    const VectorOf<V> r{period};
    if constexpr (SIZE_OF<V> == 2)
    {
        const Vec4<T> xyxy{p.x(), p.y(), p.x(), p.y()};
        const Vec4<T> corners = mod(
            mod(floor(xyxy) + Vec4<T>{0, 0, 1, 1}, Vec4<T>{r.x(), r.y(), r.x(), r.y()}), T{289});
        return detail::perlin2(corners, fract(xyxy) - Vec4<T>{0, 0, 1, 1});
    }
    else if constexpr (SIZE_OF<V> == 3)
    {
        const Vec3<T> low  = mod(floor(p), r);
        const Vec3<T> high = mod(low + T{1}, r);
        return detail::perlin3<true>(mod(low, T{289}), mod(high, T{289}), fract(p));
    }
    else if constexpr (SIZE_OF<V> == 4)
    {
        const Vec4<T> low = mod(floor(p), r);
        return detail::perlin4(low, mod(low + T{1}, r), fract(p));
    }
    else
    {
        static_assert(false, "perlin() takes 2 to 4 components");
    }
}

/**
 * @brief Simplex noise, GLM `simplex`: cheaper than perlin() in 3 and 4
 *        dimensions, with fewer directional artifacts.
 * @tparam V A vector-like type of 2 to 4 floating-point elements
 * @param[in] position The position
 * @return The noise at @p position, smooth and about [-1, 1].
 */
template <FloatVectorLike V>
inline ValueTypeOf<V> simplex(const V& position)
{
    using T = ValueTypeOf<V>;

    const VectorOf<V> v{position};

    if constexpr (SIZE_OF<V> == 2)
    {
        // (3 - sqrt(3)) / 6, (sqrt(3) - 1) / 2, -1 + 2 * C.x, 1 / 41
        const Vec4<T> c{static_cast<T>(0.211324865405187), static_cast<T>(0.366025403784439),
                        static_cast<T>(-0.577350269189626), static_cast<T>(0.024390243902439)};
        Vec2<T> i        = floor(v + dot(v, Vec2<T>{c.y()}));
        const Vec2<T> x0 = v - i + dot(i, Vec2<T>{c.x()});
        const Vec2<T> i1 = x0.x() > x0.y() ? Vec2<T>{1, 0} : Vec2<T>{0, 1};
        Vec4<T> x12 = Vec4<T>{x0.x(), x0.y(), x0.x(), x0.y()} + Vec4<T>{c.x(), c.x(), c.z(), c.z()};
        x12         = Vec4<T>{Vec2<T>{x12.x(), x12.y()} - i1, Vec2<T>{x12.z(), x12.w()}};
        i           = mod(i, T{289});
        const Vec3<T> p = detail::permute(detail::permute(i.y() + Vec3<T>{0, i1.y(), 1}) + i.x()
                                          + Vec3<T>{0, i1.x(), 1});
        const Vec2<T> x1{x12.x(), x12.y()};
        const Vec2<T> x2{x12.z(), x12.w()};
        Vec3<T> m =
            max(Vec3<T>{T{1} / T{2}} - Vec3<T>{dot(x0, x0), dot(x1, x1), dot(x2, x2)}, T{0});
        m                = m * m;
        m                = m * m;
        const Vec3<T> x  = fract(p * c.w()) * T{2} - T{1};
        const Vec3<T> h  = abs(x) - T{1} / T{2};
        const Vec3<T> a0 = x - floor(x + T{1} / T{2});
        m *=
            static_cast<T>(1.79284291400159) - static_cast<T>(0.85373472095314) * (a0 * a0 + h * h);
        const Vec3<T> g{a0.x() * x0.x() + h.x() * x0.y(), a0.y() * x12.x() + h.y() * x12.y(),
                        a0.z() * x12.z() + h.z() * x12.w()};
        return T{130} * dot(m, g);
    }
    else if constexpr (SIZE_OF<V> == 3)
    {
        const Vec2<T> c{static_cast<T>(1.0 / 6.0), static_cast<T>(1.0 / 3.0)};
        const Vec4<T> d{0, T{1} / T{2}, 1, 2};
        Vec3<T> i        = floor(v + dot(v, Vec3<T>{c.y()}));
        const Vec3<T> x0 = v - i + dot(i, Vec3<T>{c.x()});
        const Vec3<T> g  = step(Vec3<T>{x0.y(), x0.z(), x0.x()}, x0);
        const Vec3<T> l  = T{1} - g;
        const Vec3<T> i1 = min(g, Vec3<T>{l.z(), l.x(), l.y()});
        const Vec3<T> i2 = max(g, Vec3<T>{l.z(), l.x(), l.y()});
        const Vec3<T> x1 = x0 - i1 + c.x();
        const Vec3<T> x2 = x0 - i2 + c.y();
        const Vec3<T> x3 = x0 - d.y();
        i                = detail::mod289(i);
        const Vec4<T> p =
            detail::permute(detail::permute(detail::permute(i.z() + Vec4<T>{0, i1.z(), i2.z(), 1})
                                            + i.y() + Vec4<T>{0, i1.y(), i2.y(), 1})
                            + i.x() + Vec4<T>{0, i1.x(), i2.x(), 1});

        const T seventh  = static_cast<T>(0.142857142857);
        const Vec3<T> ns = seventh * Vec3<T>{d.w(), d.y(), d.z()} - Vec3<T>{d.x(), d.z(), d.x()};
        const Vec4<T> j  = p - T{49} * floor(p * ns.z() * ns.z());
        const Vec4<T> xs = floor(j * ns.z());
        const Vec4<T> ys = floor(j - T{7} * xs);
        const Vec4<T> x  = xs * ns.x() + ns.y();
        const Vec4<T> y  = ys * ns.x() + ns.y();
        const Vec4<T> h  = T{1} - abs(x) - abs(y);
        const Vec4<T> b0{x.x(), x.y(), y.x(), y.y()};
        const Vec4<T> b1{x.z(), x.w(), y.z(), y.w()};
        const Vec4<T> s0 = floor(b0) * T{2} + T{1};
        const Vec4<T> s1 = floor(b1) * T{2} + T{1};
        const Vec4<T> sh = -step(h, Vec4<T>{});
        const Vec4<T> a0 =
            Vec4<T>{b0.x(), b0.z(), b0.y(), b0.w()}
            + Vec4<T>{s0.x(), s0.z(), s0.y(), s0.w()} * Vec4<T>{sh.x(), sh.x(), sh.y(), sh.y()};
        const Vec4<T> a1 =
            Vec4<T>{b1.x(), b1.z(), b1.y(), b1.w()}
            + Vec4<T>{s1.x(), s1.z(), s1.y(), s1.w()} * Vec4<T>{sh.z(), sh.z(), sh.w(), sh.w()};

        // The gradients at the 4 corners, normalized
        std::array<Vec3<T>, 4> gradients{
            Vec3<T>{a0.x(), a0.y(), h.x()}, Vec3<T>{a0.z(), a0.w(), h.y()},
            Vec3<T>{a1.x(), a1.y(), h.z()}, Vec3<T>{a1.z(), a1.w(), h.w()}};
        for (Vec3<T>& gradient : gradients)
            gradient *= detail::taylor_inverse_sqrt(dot(gradient, gradient));

        Vec4<T> m =
            max(static_cast<T>(0.6) - Vec4<T>{dot(x0, x0), dot(x1, x1), dot(x2, x2), dot(x3, x3)},
                T{0});
        m = m * m;
        return T{42}
             * dot(m * m, Vec4<T>{dot(gradients[0], x0), dot(gradients[1], x1),
                                  dot(gradients[2], x2), dot(gradients[3], x3)});
    }
    else if constexpr (SIZE_OF<V> == 4)
    {
        // (5 - sqrt(5)) / 20 and its multiples, and (sqrt(5) - 1) / 4
        const Vec4<T> c{static_cast<T>(0.138196601125011), static_cast<T>(0.276393202250021),
                        static_cast<T>(0.414589803375032), static_cast<T>(-0.447213595499958)};
        const T f4 = static_cast<T>(0.309016994374947451);

        Vec4<T> i        = floor(v + dot(v, Vec4<T>{f4}));
        const Vec4<T> x0 = v - i + dot(i, Vec4<T>{c.x()});

        // Rank the components to find the simplex
        const Vec3<T> isX  = step(Vec3<T>{x0.y(), x0.z(), x0.w()}, Vec3<T>{x0.x()});
        const Vec3<T> isYZ = step(Vec3<T>{x0.z(), x0.w(), x0.w()}, Vec3<T>{x0.y(), x0.y(), x0.z()});
        Vec4<T> i0{isX.x() + isX.y() + isX.z(), T{1} - isX.x(), T{1} - isX.y(), T{1} - isX.z()};
        i0.y() += isYZ.x() + isYZ.y();
        i0.z() += T{1} - isYZ.x();
        i0.w() += T{1} - isYZ.y();
        i0.z() += isYZ.z();
        i0.w() += T{1} - isYZ.z();
        const Vec4<T> i3 = clamp(i0, T{0}, T{1});
        const Vec4<T> i2 = clamp(i0 - T{1}, T{0}, T{1});
        const Vec4<T> i1 = clamp(i0 - T{2}, T{0}, T{1});

        const Vec4<T> x1 = x0 - i1 + c.x();
        const Vec4<T> x2 = x0 - i2 + c.y();
        const Vec4<T> x3 = x0 - i3 + c.z();
        const Vec4<T> x4 = x0 + c.w();

        i          = mod(i, T{289});
        const T j0 = detail::permute(
            detail::permute(detail::permute(detail::permute(i.w()) + i.z()) + i.y()) + i.x());
        const Vec4<T> j1 = detail::permute(
            detail::permute(
                detail::permute(detail::permute(i.w() + Vec4<T>{i1.w(), i2.w(), i3.w(), 1}) + i.z()
                                + Vec4<T>{i1.z(), i2.z(), i3.z(), 1})
                + i.y() + Vec4<T>{i1.y(), i2.y(), i3.y(), 1})
            + i.x() + Vec4<T>{i1.x(), i2.x(), i3.x(), 1});

        const Vec4<T> scale{T{1} / T{294}, T{1} / T{49}, T{1} / T{7}, 0};
        std::array<Vec4<T>, 5> gradients{
            detail::gradient4(j0, scale), detail::gradient4(j1.x(), scale),
            detail::gradient4(j1.y(), scale), detail::gradient4(j1.z(), scale),
            detail::gradient4(j1.w(), scale)};
        for (Vec4<T>& gradient : gradients)
            gradient *= detail::taylor_inverse_sqrt(dot(gradient, gradient));

        Vec3<T> m0 =
            max(static_cast<T>(0.6) - Vec3<T>{dot(x0, x0), dot(x1, x1), dot(x2, x2)}, T{0});
        Vec2<T> m1 = max(static_cast<T>(0.6) - Vec2<T>{dot(x3, x3), dot(x4, x4)}, T{0});
        m0         = m0 * m0;
        m1         = m1 * m1;
        return T{49}
             * (dot(m0 * m0,
                    Vec3<T>{dot(gradients[0], x0), dot(gradients[1], x1), dot(gradients[2], x2)})
                + dot(m1 * m1, Vec2<T>{dot(gradients[3], x3), dot(gradients[4], x4)}));
    }
    else
    {
        static_assert(false, "simplex() takes 2 to 4 components");
    }
}
} // namespace aest::math
