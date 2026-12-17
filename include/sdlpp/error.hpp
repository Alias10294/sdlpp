#ifndef SDLPP_ERROR_HPP
#define SDLPP_ERROR_HPP

#include "SDL3/SDL_error.h"
#include <format>
#include <iterator>
#include <locale>
#include <stdexcept>
#include <string_view>
#include <utility>
#include "std/string.hpp"

namespace sdl
{
[[nodiscard]] inline
std::string_view
get_error()
noexcept
{ return SDL_GetError(); }

inline
void
clear_error()
noexcept
{ SDL_ClearError(); }

template<
    typename ...Args>
bool
set_error(
    std::format_string<Args ...> fmt,
    Args                    &&...args)
{
  sdl::string msg;
  msg.reserve(std::formatted_size(fmt, args...));

  std::format_to(
      std::back_inserter(msg),
      std::move(fmt),
      std::forward<Args>(args)...);
  return SDL_SetError(
      "%s",
      msg.c_str());
}

template<
    typename ...Args>
bool
set_error(
    std::locale           const &loc,
    std::format_string<Args ...> fmt,
    Args                    &&...args)
{
  sdl::string msg;
  msg.reserve(std::formatted_size(loc, fmt, args...));

  std::format_to(
      std::back_inserter(msg),
      loc,
      std::move(fmt),
      std::forward<Args>(args)...);
  return SDL_SetError(
      "%s",
      msg.c_str());
}


class error
  : public std::runtime_error
{
public:
  error()
    : std::runtime_error{get_error().data()}
  { }
};

} // namespace sdl

#endif // SDLPP_ERROR_HPP
