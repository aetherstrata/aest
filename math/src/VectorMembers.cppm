/**
 * @copyright Copyright (c) 2026 Davide Pierotti, MIT License (see LICENSE.md)
 * @author Davide Pierotti
 * @file VectorMembers.cppm
 * @brief Partition `aest.math:vector_members`: the member functions of
 *        aest::math::Vector that chain, `v.normalize().map(f)`, each calling
 *        the free function of the same name.
 */
export module aest.math:vector_members;

import std;
import :component_iterator;
import :swizzle;
import :vector_like;

namespace aest::math::detail
{
/**
 * @brief Calls the free functions behind the members of
 *        aest::math::VectorMembers.
 *
 * Declared here and defined in `:geometric`, after the free functions: the
 * members name it with the vector type, so it is only needed complete where
 * a member is called.
 *
 * @tparam V The vector type
 */
template <typename V>
struct VectorMemberFunctions;
} // namespace aest::math::detail

export namespace aest::math
{
/**
 * @brief The member functions of aest::math::Vector beyond swizzle(), for
 *        chaining: `v.normalize()` is `normalize(v)`.
 *
 * Swizzle views have no members: call the free functions on them, `length(swizzle<0, 1>(v))`.
 *
 * It derives from aest::math::SwizzleBase rather than sitting beside it,
 * so that a vector has a single empty base and stays as small as its
 * components on every compiler.
 *
 * @tparam Derived The vector type
 */
template <typename Derived>
struct VectorMembers : SwizzleBase<Derived>
{
    /**
     * @brief Squared length, as aest::math::length2().
     * @return The dot product of the vector with itself.
     */
    constexpr auto length2() const
        requires(!std::same_as<ValueTypeOf<Derived>, bool>)
    {
        return detail::VectorMemberFunctions<Derived>::length2(self());
    }

    /**
     * @brief Length, as aest::math::length().
     * @return The Euclidean length of the vector.
     */
    inline auto length() const
        requires std::floating_point<ValueTypeOf<Derived>>
    {
        return detail::VectorMemberFunctions<Derived>::length(self());
    }

    /**
     * @brief Unit vector, as aest::math::normalize().
     * @return The vector divided by its length.
     */
    inline auto normalize() const
        requires std::floating_point<ValueTypeOf<Derived>>
    {
        return detail::VectorMemberFunctions<Derived>::normalize(self());
    }

    /**
     * @brief Applies a function to each component, as aest::math::map().
     * @tparam F The function type
     * @param[in] function The function, called with each component
     * @return The vector of what @p function returns, of that element type.
     */
    template <typename F>
        requires std::invocable<F&, const ValueTypeOf<Derived>&>
    constexpr auto map(F function) const
    {
        return detail::VectorMemberFunctions<Derived>::map(self(), std::move(function));
    }

    /**
     * @brief The first component, for ranged-for and the standard
     *        algorithms: `for (float& c : v) c *= 2;`.
     * @return A writable iterator, which must not outlive the vector.
     */
    constexpr ComponentIterator<Derived> begin() { return {&mutable_self(), 0}; }

    /** @brief One past the last component. @return A writable iterator. */
    constexpr ComponentIterator<Derived> end()
    {
        return {&mutable_self(), static_cast<std::ptrdiff_t>(SIZE_OF<Derived>)};
    }

    /** @brief The first component, read-only. @return A read-only iterator. */
    constexpr ComponentIterator<const Derived> begin() const { return {&self(), 0}; }

    /** @brief One past the last component, read-only. @return A read-only iterator. */
    constexpr ComponentIterator<const Derived> end() const
    {
        return {&self(), static_cast<std::ptrdiff_t>(SIZE_OF<Derived>)};
    }

    /** @brief The number of components. @return `SIZE_OF<Derived>`. */
    static constexpr std::size_t size() { return SIZE_OF<Derived>; }

private:
    /** @brief The vector, as its own type. @return The vector. */
    constexpr const Derived& self() const { return static_cast<const Derived&>(*this); }
    /** @brief The vector, as its own writable type. @return The vector. */
    constexpr Derived& mutable_self() { return static_cast<Derived&>(*this); }
};
} // namespace aest::math
