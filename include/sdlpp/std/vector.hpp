#ifndef SDLPP_STD_VECTOR_HPP
#define SDLPP_STD_VECTOR_HPP

#include <vector>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename T>
using vector
= std::vector<T, sdl::allocator<T>>;

} // namespace sdl

#endif // SDLPP_STD_VECTOR_HPP
