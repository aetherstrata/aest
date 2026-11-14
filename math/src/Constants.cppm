/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Constants.cppm
 * @brief Partition `aest.math:constants`: π and the other constants of GLM's
 *        `gtc/constants`, as variable templates such as `PI<double>`.
 */
module;
#include <concepts>
#include <limits>
#include <numbers>
export module aest.math:constants;

export namespace aest::math
{
/**
 * @brief The machine epsilon of @p T, GLM `epsilon`: the gap between 1 and the next value.
 * @tparam T The floating-point type, `float` by default: `EPSILON<>`
 */
// Scaling by a power of 2 is exact, so the multiples of std::numbers values
// are correctly rounded; the others are literals of 38 digits.

template <std::floating_point T = float>
inline constexpr T EPSILON = std::numeric_limits<T>::epsilon();

/**
 * @brief 0, GLM `zero`.
 * @tparam T The floating-point type, `float` by default: `ZERO<>`
 */
template <std::floating_point T = float>
inline constexpr T ZERO = T{0};

/**
 * @brief 1, GLM `one`.
 * @tparam T The floating-point type, `float` by default: `ONE<>`
 */
template <std::floating_point T = float>
inline constexpr T ONE = T{1};

/**
 * @brief π, GLM `pi`.
 * @tparam T The floating-point type, `float` by default: `PI<>`
 */
template <std::floating_point T = float>
inline constexpr T PI = std::numbers::pi_v<T>;

/**
 * @brief 2π, a full turn in radians, GLM `two_pi`.
 * @tparam T The floating-point type, `float` by default: `TWO_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T TWO_PI = T{2} * std::numbers::pi_v<T>;

/**
 * @brief √π, GLM `root_pi`.
 * @tparam T The floating-point type, `float` by default: `ROOT_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_PI = static_cast<T>(1.7724538509055160272981674833411451828L);

/**
 * @brief π/2, GLM `half_pi`.
 * @tparam T The floating-point type, `float` by default: `HALF_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T HALF_PI = std::numbers::pi_v<T> / T{2};

/**
 * @brief 3π/2, GLM `three_over_two_pi`.
 * @tparam T The floating-point type, `float` by default: `THREE_OVER_TWO_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T THREE_OVER_TWO_PI = static_cast<T>(4.7123889803846898576939650749192543263L);

/**
 * @brief π/4, GLM `quarter_pi`.
 * @tparam T The floating-point type, `float` by default: `QUARTER_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T QUARTER_PI = std::numbers::pi_v<T> / T{4};

/**
 * @brief 1/π, GLM `one_over_pi`.
 * @tparam T The floating-point type, `float` by default: `ONE_OVER_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T ONE_OVER_PI = std::numbers::inv_pi_v<T>;

/**
 * @brief 1/(2π), GLM `one_over_two_pi`.
 * @tparam T The floating-point type, `float` by default: `ONE_OVER_TWO_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T ONE_OVER_TWO_PI = std::numbers::inv_pi_v<T> / T{2};

/**
 * @brief 2/π, GLM `two_over_pi`.
 * @tparam T The floating-point type, `float` by default: `TWO_OVER_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T TWO_OVER_PI = T{2} * std::numbers::inv_pi_v<T>;

/**
 * @brief 4/π, GLM `four_over_pi`.
 * @tparam T The floating-point type, `float` by default: `FOUR_OVER_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T FOUR_OVER_PI = T{4} * std::numbers::inv_pi_v<T>;

/**
 * @brief 2/√π, GLM `two_over_root_pi`.
 * @tparam T The floating-point type, `float` by default: `TWO_OVER_ROOT_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T TWO_OVER_ROOT_PI = T{2} * std::numbers::inv_sqrtpi_v<T>;

/**
 * @brief 1/√2, GLM `one_over_root_two`.
 * @tparam T The floating-point type, `float` by default: `ONE_OVER_ROOT_TWO<>`
 */
template <std::floating_point T = float>
inline constexpr T ONE_OVER_ROOT_TWO = std::numbers::sqrt2_v<T> / T{2};

/**
 * @brief √(π/2), GLM `root_half_pi`.
 * @tparam T The floating-point type, `float` by default: `ROOT_HALF_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_HALF_PI = static_cast<T>(1.2533141373155002512078826424055226265L);

/**
 * @brief √(2π), GLM `root_two_pi`.
 * @tparam T The floating-point type, `float` by default: `ROOT_TWO_PI<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_TWO_PI = static_cast<T>(2.5066282746310005024157652848110452530L);

/**
 * @brief √(ln 4), GLM `root_ln_four`.
 * @tparam T The floating-point type, `float` by default: `ROOT_LN_FOUR<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_LN_FOUR = static_cast<T>(1.1774100225154746910115693264596996377L);

/**
 * @brief e, the base of the natural logarithm, GLM `e`.
 * @tparam T The floating-point type, `float` by default: `E<>`
 */
template <std::floating_point T = float>
inline constexpr T E = std::numbers::e_v<T>;

/**
 * @brief γ, the Euler–Mascheroni constant, GLM `euler`.
 * @tparam T The floating-point type, `float` by default: `EULER<>`
 */
template <std::floating_point T = float>
inline constexpr T EULER = std::numbers::egamma_v<T>;

/**
 * @brief √2, GLM `root_two`.
 * @tparam T The floating-point type, `float` by default: `ROOT_TWO<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_TWO = std::numbers::sqrt2_v<T>;

/**
 * @brief √3, GLM `root_three`.
 * @tparam T The floating-point type, `float` by default: `ROOT_THREE<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_THREE = std::numbers::sqrt3_v<T>;

/**
 * @brief √5, GLM `root_five`.
 * @tparam T The floating-point type, `float` by default: `ROOT_FIVE<>`
 */
template <std::floating_point T = float>
inline constexpr T ROOT_FIVE = static_cast<T>(2.2360679774997896964091736687312762354L);

/**
 * @brief ln 2, GLM `ln_two`.
 * @tparam T The floating-point type, `float` by default: `LN_TWO<>`
 */
template <std::floating_point T = float>
inline constexpr T LN_TWO = std::numbers::ln2_v<T>;

/**
 * @brief ln 10, GLM `ln_ten`.
 * @tparam T The floating-point type, `float` by default: `LN_TEN<>`
 */
template <std::floating_point T = float>
inline constexpr T LN_TEN = std::numbers::ln10_v<T>;

/**
 * @brief ln(ln 2), GLM `ln_ln_two`.
 * @tparam T The floating-point type, `float` by default: `LN_LN_TWO<>`
 */
template <std::floating_point T = float>
inline constexpr T LN_LN_TWO = static_cast<T>(-0.36651292058166432701243915823266946945L);

/**
 * @brief 1/3, GLM `third`.
 * @tparam T The floating-point type, `float` by default: `THIRD<>`
 */
template <std::floating_point T = float>
inline constexpr T THIRD = static_cast<T>(0.33333333333333333333333333333333333333L);

/**
 * @brief 2/3, GLM `two_thirds`.
 * @tparam T The floating-point type, `float` by default: `TWO_THIRDS<>`
 */
template <std::floating_point T = float>
inline constexpr T TWO_THIRDS = static_cast<T>(0.66666666666666666666666666666666666667L);

/**
 * @brief φ, the golden ratio, GLM `golden_ratio`.
 * @tparam T The floating-point type, `float` by default: `GOLDEN_RATIO<>`
 */
template <std::floating_point T = float>
inline constexpr T GOLDEN_RATIO = std::numbers::phi_v<T>;

/**
 * @brief cos(1/2), GLM `cos_one_over_two`.
 * @tparam T The floating-point type, `float` by default: `COS_ONE_OVER_TWO<>`
 */
template <std::floating_point T = float>
inline constexpr T COS_ONE_OVER_TWO = static_cast<T>(0.87758256189037271611628158260382965199L);

} // namespace aest::math
