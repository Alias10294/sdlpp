#ifndef SDLPP_STD_LIST_HPP
#define SDLPP_STD_LIST_HPP

#include <list>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename T>
using list
= std::list<T, sdl::allocator<T>>;

} // namespace sdl

#endif // SDLPP_STD_LIST_HPP
