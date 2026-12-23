#ifndef SDLPP_LOADSO_HPP
#define SDLPP_LOADSO_HPP

#include <SDL3/SDL_loadso.h>
#include <filesystem>
#include <string>
#include <type_traits>
#include <utility>
#include "error.hpp"
#include "memory.hpp"

namespace sdl
{
template<
    typename T>
struct is_shared_object_function
  : std::bool_constant<
        std::is_function_v<T>
     && std::is_pointer_v <std::add_pointer_t<T>>>
{ };

template<
    typename T>
inline constexpr
bool
is_shared_object_function_v{is_shared_object_function<T>::value};

template<
    typename T>
concept shared_object_function
= is_shared_object_function_v<T>;


class shared_object
{
private:
  SDL_SharedObject *m_ptr;

public:
  shared_object(
      shared_object const &)
  = delete;

  constexpr
  shared_object(
      shared_object &&other)
  noexcept
    : m_ptr{std::exchange(other.m_ptr, nullptr)}
  { }

  explicit
  shared_object(
      char const *file)
    : m_ptr{SDL_LoadObject(file)}
  {
    if (!this->m_ptr)
      throw error{};
  }

  template<
      typename Traits,
      typename Alloc>
  explicit
  shared_object(
      std::basic_string<char, Traits, Alloc> const &str)
    : shared_object{str.c_str()}
  { }

  explicit
  shared_object(
      std::filesystem::path const &p)
    : shared_object{reinterpret_cast<char const *>(p.string<
          char8_t,
          std::char_traits<char8_t>,
          allocator       <char8_t>>()
         .c_str())}
  { }

  ~shared_object()
  noexcept
  {
    if (this->m_ptr)
      SDL_UnloadObject(this->m_ptr);
  }


  shared_object &
  operator=(
      shared_object const &)
  = delete;

  shared_object &
  operator=(
      shared_object &&other)
  noexcept
  {
    if (this == &other)
      return *this;

    if (this->m_ptr)
      SDL_UnloadObject(this->m_ptr);

    this->m_ptr = std::exchange(other.m_ptr, nullptr);
    return *this;
  }

  constexpr
  void
  swap(
      shared_object &other)
  noexcept
  { std::swap(this->m_ptr, other.m_ptr); }

  friend constexpr
  void
  swap(
      shared_object &lhs,
      shared_object &rhs)
  noexcept
  { lhs.swap(rhs); }


  template<
      typename T>
  [[nodiscard]]
  std::add_pointer_t<T>
  try_load_function(
      char const *s) const &
  noexcept
  requires
      is_shared_object_function_v<T>
  { return reinterpret_cast<std::add_pointer_t<T>>(SDL_LoadFunction(this->m_ptr, s)); }

  template<
      typename T,
      typename Traits,
      typename Alloc>
  [[nodiscard]]
  std::add_pointer_t<T>
  try_load_function(
      std::basic_string<char, Traits, Alloc> const &str) const &
  noexcept
  requires
      is_shared_object_function_v<T>
  { return reinterpret_cast<std::add_pointer_t<T>>(SDL_LoadFunction(this->m_ptr, str.c_str())); }

  template<
      typename T>
  decltype(auto)
  try_load_function(
      char const *) const &&
  = delete;

  template<
     typename T,
     typename Traits,
     typename Alloc>
  decltype(auto)
  try_load_function(
      std::basic_string<char, Traits, Alloc> const &) const &&
  = delete;


  template<
      typename T>
  [[nodiscard]]
  std::add_pointer_t<T>
  load_function(
      char const *s) const &
  requires
      is_shared_object_function_v<T>
  {
    auto const res{this->try_load_function<T>(s)};
    if (!res)
      throw error{};

    return res;
  }

  template<
      typename T,
      typename Traits,
      typename Alloc>
  [[nodiscard]]
  std::add_pointer_t<T>
  load_function(
      std::basic_string<char, Traits, Alloc> const &str) const &
  requires
      is_shared_object_function_v<T>
  { return this->load_function<T>(str.c_str()); }

  template<
      typename T>
  decltype(auto)
  load_function(
      char const *) const &&
  = delete;

  template<
     typename T,
     typename Traits,
     typename Alloc>
  decltype(auto)
  load_function(
      std::basic_string<char, Traits, Alloc> const &) const &&
  = delete;
};

} // namespace sdl

#endif // SDLPP_LOADSO_HPP