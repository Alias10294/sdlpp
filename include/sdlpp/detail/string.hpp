#ifndef SDLPP_DETAIL_STRING_HPP
#define SDLPP_DETAIL_STRING_HPP

#include <string>

namespace sdl::detail
{
template<
    typename Char>
[[nodiscard]]
Char const *
c_str(
    Char const *str)
noexcept
requires
    requires { std::char_traits<Char>{}; }
{ return str; }

template<
    typename CharT,
    typename Traits,
    typename Alloc>
[[nodiscard]]
auto
c_str(
    std::basic_string<CharT, Traits, Alloc> const &str)
noexcept
{ return str.c_str(); }

} // namespace sdl::detail

#endif // SDLPP_DETAIL_STRING_HPP
