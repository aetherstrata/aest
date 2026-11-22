/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Conventions.cppm
 * @brief Partition `aest.math:conventions`: the tags that choose the
 *        handedness of view space and the depth range of clip space.
 */
export module aest.math:conventions;

import std;

export namespace aest::math
{
/// @name Conventions
/// @{

/**
 * @brief Right-handed view space, as OpenGL and GLM by default: the camera
 *        looks down -z, with +y up and +x to the right.
 */
struct RightHanded
{};

/**
 * @brief Left-handed view space, as Direct3D: the camera looks down +z,
 *        with +y up and +x to the right.
 */
struct LeftHanded
{};

/**
 * @brief Depth from 0 at the near plane to 1 at the far one, as Vulkan,
 *        Direct3D, Metal and WebGPU: GLM's `ZO`.
 */
struct ZeroToOne
{};

/**
 * @brief Depth from -1 at the near plane to 1 at the far one, as OpenGL
 *        by default: GLM's `NO`.
 */
struct NegativeOneToOne
{};

/**
 * @brief Depth from 1 at the near plane to 0 at the far one: reversed Z.
 *
 * With a floating-point depth buffer and a greater-than depth test, it
 * spreads the precision of the depth buffer evenly over the distance,
 * where the other ranges crowd it near the camera. It is ZeroToOne with the
 * planes swapped, and with an infinite far plane maps infinity to 0.
 */
struct ReversedZ
{};

/**
 * @brief A tag choosing the handedness of view space: aest::math::RightHanded
 *        or aest::math::LeftHanded.
 * @tparam H The type to check
 */
template <typename H>
concept HandednessTag = std::same_as<H, RightHanded> || std::same_as<H, LeftHanded>;

/**
 * @brief A tag choosing the depth range of clip space:
 *        aest::math::ZeroToOne, aest::math::NegativeOneToOne or
 *        aest::math::ReversedZ.
 * @tparam D The type to check
 */
template <typename D>
concept DepthTag =
    std::same_as<D, ZeroToOne> || std::same_as<D, NegativeOneToOne> || std::same_as<D, ReversedZ>;

/// @}
} // namespace aest::math
