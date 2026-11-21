#ifndef SDLPP_STD_REGEX_HPP
#define SDLPP_STD_REGEX_HPP

#include <regex>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename BiDirIt,
    typename Allocator = sdl::allocator<std::sub_match<BiDirIt>>>
using match_results
= std::match_results<BiDirIt, Allocator>;

} // namespace sdl

#endif // SDLPP_STD_REGEX_HPP
