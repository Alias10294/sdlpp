#ifndef SDLPP_STD_STRING_HPP
#define SDLPP_STD_STRING_HPP

#include <string>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename CharT,
    typename Traits = std::char_traits<CharT>>
using basic_string
= std::basic_string<
    CharT,
    Traits,
    sdl::allocator<CharT>>;

using string    = basic_string<char    >;
using wstring   = basic_string<wchar_t >;
using u8string  = basic_string<char8_t >;
using u16string = basic_string<char16_t>;
using u32string = basic_string<char32_t>;

} // namespace sdl

#endif // SDLPP_STD_STRING_HPP
