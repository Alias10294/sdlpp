#ifndef SDLPP_MEMORY_HPP
#define SDLPP_MEMORY_HPP

#include <SDL3/SDL_stdinc.h>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <type_traits>

namespace sdl
{
template<
    typename T>
requires
    std::is_object_v<T>
 && std::same_as<T, std::remove_cv_t<T>>
class allocator
{
public:
  using value_type
  = T;

private:
  [[nodiscard]] static constexpr
  std::size_t
  s_max_size()
  noexcept
  { return std::numeric_limits<std::size_t>::max() / sizeof(T); }

  [[nodiscard]] static constexpr
  bool
  s_is_default_aligned()
  noexcept
  {
    return alignof(T) <= alignof(std::max_align_t)
        && alignof(T) <= 2 * sizeof(void *);
  }

public:
  constexpr
  allocator()
  noexcept
  = default;

  template<
      typename U>
  constexpr
  allocator(
      allocator<U>)
  noexcept
  { }


  template<
      typename U>
  friend constexpr
  bool
  operator==(
      allocator    const &,
      allocator<U> const &)
  noexcept
  { return true; }


  [[nodiscard]] static
  T *
  allocate(
      std::size_t n)
  requires
      requires { sizeof(T); }
  {
    if (n > s_max_size())
      throw std::bad_array_new_length{};

    if (n == 0)
      return nullptr;

    void *ptr;

    if constexpr (s_is_default_aligned())
      ptr = SDL_malloc(n * sizeof(T));
    else
      ptr = SDL_aligned_alloc(alignof(T), n * sizeof(T));

    if (!ptr)
      throw std::bad_alloc{};

    return static_cast<T *>(ptr);
  }

  static
  void
  deallocate(
      T *ptr,
      std::size_t)
  noexcept
  requires
      requires { sizeof(T); }
  {
    if constexpr (s_is_default_aligned())
      SDL_free(ptr);
    else
      SDL_aligned_free(ptr);
  }
};


using malloc_function  = SDL_malloc_func;
using calloc_function  = SDL_calloc_func;
using realloc_function = SDL_realloc_func;
using free_function    = SDL_free_func;

struct memory_functions
{
  malloc_function  malloc;
  calloc_function  calloc;
  realloc_function realloc;
  free_function    free;
};


[[nodiscard]] inline
memory_functions
get_default_memory_functions()
noexcept
{
  memory_functions fns;

  SDL_GetOriginalMemoryFunctions(
      &fns.malloc,
      &fns.calloc,
      &fns.realloc,
      &fns.free);
  return fns;
}

[[nodiscard]] inline
memory_functions
get_memory_functions()
noexcept
{
  memory_functions fns;

  SDL_GetMemoryFunctions(
      &fns.malloc,
      &fns.calloc,
      &fns.realloc,
      &fns.free);
  return fns;
}

[[nodiscard]] inline
bool
set_memory_functions(
    malloc_function  malloc_fn,
    calloc_function  calloc_fn,
    realloc_function realloc_fn,
    free_function    free_fn)
noexcept
{
  return SDL_SetMemoryFunctions(
      malloc_fn,
      calloc_fn,
      realloc_fn,
      free_fn);
}

inline
bool
set_memory_functions(
    memory_functions const &fns)
noexcept
{
  return set_memory_functions(
      fns.malloc,
      fns.calloc,
      fns.realloc,
      fns.free);
}

} // namespace sdl

#endif // SDLPP_MEMORY_HPP
