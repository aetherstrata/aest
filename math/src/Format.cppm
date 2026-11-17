/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file Format.cppm
 * @brief Partition `aest.math:format`: `std::formatter` for vectors, the
 *        kinds of the pipeline, swizzles, matrices, quaternions and dual
 *        quaternions,
 *        so that `std::format` and `std::print` write them.
 *
 * A vector writes as its components in parentheses, `(1, 2, 3)`, and the
 * format spec applies to each component: `std::format("{:.2f}", v)` gives
 * `(1.00, 2.00, 3.00)`. A matrix writes its columns as vectors, as GLM's
 * `to_string` does: `((1, 0), (0, 1))`. A quaternion writes `w` first, as its constructor
 * takes it, `(1, 0, 0, 0)`; a dual quaternion writes its real part, then
 * its dual part, `((1, 0, 0, 0), (0, 0.5, 0, 0))`. These replace the
 * standard range formatting, `[1, 2, 3]`, which would write a quaternion
 * in memory order.
 */
export module aest.math:format;

import std;
import :dual_quaternion;
import :matrix;
import :quaternion;
import :swizzle;
import :transform;
import :vector;

namespace aest::math::detail
{
/**
 * @brief The formatter of a list of components: it parses the format spec of
 *        one component and writes each one with it, in parentheses.
 * @tparam T The element type, which `std::formatter` takes
 */
template <typename T>
struct ComponentFormatter
{
    std::formatter<T, char> element; ///< The formatter of each component.

    /**
     * @brief Parses the format spec, the one of a component.
     * @param[in,out] context The parse context
     * @return The end of the spec.
     */
    constexpr auto parse(std::format_parse_context& context) { return element.parse(context); }

    /**
     * @brief Writes components, comma-separated in parentheses.
     * @tparam Components The type of @p components, a range of @p T
     * @tparam Context The format context
     * @param[in] components The components, in the order to write them
     * @param[in,out] context The format context
     * @return The end of the output.
     */
    template <typename Components, typename Context>
    auto write(const Components& components, Context& context) const
    {
        auto out   = context.out();
        *out++     = '(';
        bool first = true;
        for (const T component : components)
        {
            if (!first)
                out = std::ranges::copy(std::string_view{", "}, out).out;
            first = false;
            context.advance_to(out);
            out = element.format(component, context);
        }
        *out++ = ')';
        return out;
    }
};
} // namespace aest::math::detail

/**
 * @brief Writes a vector as `(x, y, z)`, the format spec applying to each
 *        component.
 * @tparam T The element type, which `std::formatter` takes
 * @tparam Size The number of components
 */
template <typename T, std::size_t Size>
struct std::formatter<aest::math::Vector<T, Size>, char> : aest::math::detail::ComponentFormatter<T>
{
    /**
     * @brief Writes a vector.
     * @tparam Context The format context
     * @param[in] vector The vector
     * @param[in,out] context The format context
     * @return The end of the output.
     */
    template <typename Context>
    auto format(const aest::math::Vector<T, Size>& vector, Context& context) const
    {
        return this->write(vector, context);
    }
};

/**
 * @brief Writes a point as its vector.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
struct std::formatter<aest::math::Point<T, N>, char>
    : std::formatter<aest::math::Vector<T, N>, char>
{};

/**
 * @brief Writes a direction as its vector.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
struct std::formatter<aest::math::Direction<T, N>, char>
    : std::formatter<aest::math::Vector<T, N>, char>
{};

/**
 * @brief Writes a normal as its vector.
 * @tparam T The element type
 * @tparam N The dimension
 */
template <typename T, std::size_t N>
struct std::formatter<aest::math::Normal<T, N>, char>
    : std::formatter<aest::math::Vector<T, N>, char>
{};

/**
 * @brief Writes a swizzle view as the vector of its components.
 * @tparam V The viewed vector type
 * @tparam Indices The viewed components
 */
template <typename V, std::size_t... Indices>
struct std::formatter<aest::math::Swizzle<V, Indices...>, char>
    : aest::math::detail::ComponentFormatter<aest::math::ValueTypeOf<V>>
{
    /**
     * @brief Writes a swizzle view.
     * @tparam Context The format context
     * @param[in] view The view
     * @param[in,out] context The format context
     * @return The end of the output.
     */
    template <typename Context>
    auto format(const aest::math::Swizzle<V, Indices...>& view, Context& context) const
    {
        return this->write(view, context);
    }
};

/**
 * @brief Writes a matrix column by column, each column as a vector, as GLM's
 *        `to_string`: `((1, 0), (0, 1))`, the format spec applying to each
 *        element.
 * @tparam T The element type, which `std::formatter` takes
 * @tparam Rows The number of rows
 * @tparam Columns The number of columns
 */
template <typename T, std::size_t Rows, std::size_t Columns>
struct std::formatter<aest::math::Matrix<T, Rows, Columns>, char>
    : std::formatter<aest::math::Vector<T, Rows>, char>
{
    /**
     * @brief Writes a matrix.
     * @tparam Context The format context
     * @param[in] matrix The matrix
     * @param[in,out] context The format context
     * @return The end of the output.
     */
    template <typename Context>
    auto format(const aest::math::Matrix<T, Rows, Columns>& matrix, Context& context) const
    {
        const std::formatter<aest::math::Vector<T, Rows>, char>& column = *this;

        auto out = context.out();
        *out++   = '(';
        for (std::size_t index = 0; index < Columns; ++index)
        {
            if (index > 0)
                out = std::ranges::copy(std::string_view{", "}, out).out;
            context.advance_to(out);
            out = column.format(matrix[index], context);
        }
        *out++ = ')';
        return out;
    }
};

/**
 * @brief Writes a quaternion as `(w, x, y, z)`, the order of its
 *        constructor, the format spec applying to each coefficient.
 * @tparam T The element type
 */
template <typename T>
struct std::formatter<aest::math::Quaternion<T>, char> : aest::math::detail::ComponentFormatter<T>
{
    /**
     * @brief Writes a quaternion.
     * @tparam Context The format context
     * @param[in] q The quaternion
     * @param[in,out] context The format context
     * @return The end of the output.
     */
    template <typename Context>
    auto format(const aest::math::Quaternion<T>& q, Context& context) const
    {
        return this->write(std::array{q.w(), q.x(), q.y(), q.z()}, context);
    }
};

/**
 * @brief Writes a dual quaternion as `(real, dual)`, each part as a
 *        quaternion, the format spec applying to each coefficient.
 * @tparam T The element type
 */
template <typename T>
struct std::formatter<aest::math::DualQuaternion<T>, char>
    : std::formatter<aest::math::Quaternion<T>, char>
{
    /**
     * @brief Writes a dual quaternion.
     * @tparam Context The format context
     * @param[in] dq The dual quaternion
     * @param[in,out] context The format context
     * @return The end of the output.
     */
    template <typename Context>
    auto format(const aest::math::DualQuaternion<T>& dq, Context& context) const
    {
        const std::formatter<aest::math::Quaternion<T>, char>& part = *this;

        auto out = context.out();
        *out++   = '(';
        context.advance_to(out);

        out = part.format(dq.real, context);
        out = std::ranges::copy(std::string_view{", "}, out).out;
        context.advance_to(out);

        out    = part.format(dq.dual, context);
        *out++ = ')';
        return out;
    }
};
