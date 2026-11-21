#ifndef SDLPP_STD_SYNCSTREAM_HPP
#define SDLPP_STD_SYNCSTREAM_HPP

#include <syncstream>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename CharT,
    typename Traits    = std::char_traits<CharT>,
    typename Allocator = sdl::allocator<CharT>>
using basic_syncbuf
= std::basic_syncbuf<CharT, Traits, Allocator>;

using syncbuf  = basic_syncbuf<char   >;
using wsyncbuf = basic_syncbuf<wchar_t>;


template<
    typename CharT,
    typename Traits    = std::char_traits<CharT>,
    typename Allocator = sdl::allocator<CharT>>
using basic_osyncstream
= std::basic_osyncstream<CharT, Traits, Allocator>;

using osyncstream  = basic_osyncstream<char   >;
using wosyncstream = basic_osyncstream<wchar_t>;

} // namespace sdl

#endif // SDLPP_STD_SYNCSTREAM_HPP
