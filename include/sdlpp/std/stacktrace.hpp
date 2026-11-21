#ifndef SDLPP_STD_STACKTRACE_HPP
#define SDLPP_STD_STACKTRACE_HPP

#include <stacktrace>
#include "sdlpp/memory.hpp"

namespace sdl
{
using stacktrace
= std::basic_stacktrace<sdl::allocator<std::stacktrace_entry>>;

} // namespace sdl

#endif // SDLPP_STD_STACKTRACE_HPP
