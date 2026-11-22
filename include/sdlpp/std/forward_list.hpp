#ifndef SDLPP_STD_FORWARD_LIST_HPP
#define SDLPP_STD_FORWARD_LIST_HPP

#include <forward_list>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename T>
using forward_list
= std::forward_list<T, sdl::allocator<T>>;

} // namespace sdl

#endif // SDLPP_STD_FORWARD_LIST_HPP
