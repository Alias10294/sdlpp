#ifndef SDLPP_DATA_HPP
#define SDLPP_DATA_HPP

#include <concepts>
#include <cstddef>
#include <format>
#include <ratio>
#include <string_view>
#include <type_traits>
#include "detail/quantity.hpp"

namespace sdl
{
using kibi = std::ratio<            1'024>;
using mebi = std::ratio<        1'048'576>;
using gibi = std::ratio<    1'073'741'824>;
using tebi = std::ratio<1'099'511'627'776>;


namespace data
{
namespace detail
{
struct size_dim
{ };

} // namespace detail

template<
    typename Rep,
    typename Ratio = std::ratio<1>>
requires
    (Ratio::num > 0 && Ratio::den == 1)
using size
= sdl::detail::quantity<detail::size_dim, Rep, Ratio>;

using bytes     = size<std::size_t>;
using kilobytes = size<std::size_t, std::kilo>;
using kibibytes = size<std::size_t,      kibi>;
using megabytes = size<std::size_t, std::mega>;
using mebibytes = size<std::size_t,      mebi>;
using gigabytes = size<std::size_t, std::giga>;
using gibibytes = size<std::size_t,      gibi>;
using terabytes = size<std::size_t, std::tera>;
using tebibytes = size<std::size_t,      tebi>;


using sdl::detail::floor;
using sdl::detail::ceil;
using sdl::detail::round;
using sdl::detail::abs;


template<
    typename ToB,
    typename Rep,
    typename Ratio>
constexpr
ToB
size_cast(
    size<Rep, Ratio> const &sz)
{ return sdl::detail::quantity_cast<ToB>(sz); }

} // namespace data


namespace data_literals
{
constexpr
data::bytes
operator""_B(
    unsigned long long d)
{ return data::bytes{d}; }

constexpr
data::kilobytes
operator""_kB(
    unsigned long long d)
{ return data::kilobytes{d}; }

constexpr
data::kibibytes
operator""_KiB(
    unsigned long long d)
{ return data::kibibytes{d}; }

constexpr
data::megabytes
operator""_MB(
    unsigned long long d)
{ return data::megabytes{d}; }

constexpr
data::mebibytes
operator""_MiB(
    unsigned long long d)
{ return data::mebibytes{d}; }

constexpr
data::gigabytes
operator""_GB(
    unsigned long long d)
{ return data::gigabytes{d}; }

constexpr
data::gibibytes
operator""_GiB(
    unsigned long long d)
{ return data::gibibytes{d}; }

constexpr
data::terabytes
operator""_TB(
    unsigned long long d)
{ return data::terabytes{d}; }

constexpr
data::tebibytes
operator""_TiB(
    unsigned long long d)
{ return data::tebibytes{d}; }

} // namespace data_literals
} // namespace sdl

// TODO: locale and formatter

#endif // SDLPP_DATA_HPP
