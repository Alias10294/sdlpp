#ifndef SDLPP_STD_DEQUE_HPP
#define SDLPP_STD_DEQUE_HPP

#include <deque>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename T>
using deque
= std::deque<T, sdl::allocator<T>>;

} // namespace sdl

#endif // SDLPP_STD_DEQUE_HPP
