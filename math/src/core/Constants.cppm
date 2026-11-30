/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Constants.cppm
 * @brief Partition `aest.math:constants`: pi and other constants as variable templates
 *        such as `PI<double>`.
 */
export module aest.math:constants;

import std;

export namespace aest::math
{
/**
 * @brief The machine epsilon of @p T: the gap between 1 and the next value.
 * @tparam T The floating-point type, `float` by default: `EPSILON<>`
 */
// Scaling by a power of 2 is exact, so the multiples of std::numbers values
// are correctly rounded.

template <std::floating_point T = float>
inline constexpr T EPSILON = std::numeric_limits<T>::epsilon();

/**
 * @brief Pi.
 * @tparam T The floating-point type, `float` by default: `PI<>`
 */
template <std::floating_point T = float>
inline constexpr T PI = std::numbers::pi_v<T>;

/**
 * @brief 2 pi, a full turn in radians.
 * @tparam T The floating-point type, `float` by default: `TWO_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T TWO_PI = T{2} * std::numbers::pi_v<T>;

/**
 * @brief Pi/2.
 * @tparam T The floating-point type, `float` by default: `HALF_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T HALF_PI = std::numbers::pi_v<T> / T{2};

/**
 * @brief Pi/4.
 * @tparam T The floating-point type, `float` by default: `QUARTER_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T QUARTER_PI = std::numbers::pi_v<T> / T{4};

/**
 * @brief 1/pi.
 * @tparam T The floating-point type, `float` by default: `INV_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T INV_PI = std::numbers::inv_pi_v<T>;

/**
 * @brief 1/sqrt(2).
 * @tparam T The floating-point type, `float` by default: `INV_ROOT_TWO<>`
 */
template <std::floating_point T = float>
inline constexpr T INV_ROOT_TWO = std::numbers::sqrt2_v<T> / T{2};

/**
 * @brief e, the base of the natural logarithm.
 * @tparam T The floating-point type, `float` by default: `E<>`
 */
template <std::floating_point T = float>
inline constexpr T E = std::numbers::e_v<T>;

/**
 * @brief Gamma, the Euler-Mascheroni constant.
 * @tparam T The floating-point type, `float` by default: `EULER<>`
 */
template <std::floating_point T = float>
inline constexpr T EULER = std::numbers::egamma_v<T>;

/**
 * @brief sqrt(2).
 * @tparam T The floating-point type, `float` by default: `ROOT_TWO<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_TWO = std::numbers::sqrt2_v<T>;

/**
 * @brief sqrt(3).
 * @tparam T The floating-point type, `float` by default: `ROOT_THREE<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_THREE = std::numbers::sqrt3_v<T>;

/**
 * @brief ln(2).
 * @tparam T The floating-point type, `float` by default: `LN_TWO<>`
 */
template <std::floating_point T = float>
inline constexpr T LN_TWO = std::numbers::ln2_v<T>;

/**
 * @brief ln(10).
 * @tparam T The floating-point type, `float` by default: `LN_TEN<>`
 */
template <std::floating_point T = float>
inline constexpr T LN_TEN = std::numbers::ln10_v<T>;

/**
 * @brief Phi, the golden ratio.
 * @tparam T The floating-point type, `float` by default: `GOLDEN_RATIO<>`
 */
template <std::floating_point T = float>
inline constexpr T GOLDEN_RATIO = std::numbers::phi_v<T>;
} // namespace aest::math
