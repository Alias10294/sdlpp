#ifndef SDLPP_STD_STACK_HPP
#define SDLPP_STD_STACK_HPP

#include <stack>
#include "deque.hpp"

namespace sdl
{
template<
    typename T,
    typename Container = sdl::deque<T>>
using stack
= std::stack<T, Container>;

} // namespace sdl

#endif // SDLPP_STD_STACK_HPP
