#ifndef SDLPP_LOG_HPP
#define SDLPP_LOG_HPP

#include <SDL3/SDL_log.h>
#include <concepts>
#include <exception>
#include <format>
#include <functional>
#include <iterator>
#include <locale>
#include <memory>
#include <mutex>
#include <string_view>
#include <type_traits>
#include <utility>
#include "detail/string.hpp"
#include "std/string.hpp"
#include "memory.hpp"
#include "error.hpp"

namespace sdl
{
enum class log_priority
  : std::underlying_type_t<SDL_LogPriority>
{
  trace    = SDL_LOG_PRIORITY_TRACE,
  verbose  = SDL_LOG_PRIORITY_VERBOSE,
  debug    = SDL_LOG_PRIORITY_DEBUG,
  info     = SDL_LOG_PRIORITY_INFO,
  warn     = SDL_LOG_PRIORITY_WARN,
  error    = SDL_LOG_PRIORITY_ERROR,
  critical = SDL_LOG_PRIORITY_CRITICAL
};

enum class log_category
  : std::underlying_type_t<SDL_LogCategory>
{
  application = SDL_LOG_CATEGORY_APPLICATION,
  error       = SDL_LOG_CATEGORY_ERROR,
  assert      = SDL_LOG_CATEGORY_ASSERT,
  system      = SDL_LOG_CATEGORY_SYSTEM,
  audio       = SDL_LOG_CATEGORY_AUDIO,
  video       = SDL_LOG_CATEGORY_VIDEO,
  render      = SDL_LOG_CATEGORY_RENDER,
  input       = SDL_LOG_CATEGORY_INPUT,
  test        = SDL_LOG_CATEGORY_TEST,
  gpu         = SDL_LOG_CATEGORY_GPU,

  custom      = SDL_LOG_CATEGORY_CUSTOM,
};


inline
void
set_log_priorities(
    log_priority priority)
noexcept
{ SDL_SetLogPriorities(static_cast<SDL_LogPriority>(priority)); }

template<
    typename Category>
void
set_log_priority(
    Category     category,
    log_priority priority)
noexcept
requires
    requires { static_cast<int>(category); }
{
  SDL_SetLogPriority(
      static_cast<SDL_LogCategory>(category),
      static_cast<SDL_LogPriority>(priority));
}

template<
    typename Category>
[[nodiscard]]
log_priority
get_log_priority(
    Category category)
noexcept
requires
    requires { static_cast<int>(category); }
{ return static_cast<log_priority>(SDL_GetLogPriority(static_cast<SDL_LogCategory>(category))); }

inline
void
reset_log_priorities()
noexcept
{ SDL_ResetLogPriorities(); }


template<
    typename Prefix>
void
set_log_priority_prefix(
    log_priority priority,
    Prefix     &&prefix)
requires
    detail::string::as_c<Prefix>
{
  if (!SDL_SetLogPriorityPrefix(
      static_cast<SDL_LogPriority>(priority),
      detail::string::get_c(std::forward<Prefix>(prefix))))
    throw sdl::error{};
}


template<
    typename    Category,
    typename ...Args>
void
log_message(
    Category                     category,
    log_priority                 priority,
    std::format_string<Args ...> fmt,
    Args                    &&...args)
requires
    requires { static_cast<int>(category); }
{
  if (static_cast<SDL_LogPriority>(priority) < SDL_GetLogPriority(static_cast<int>(category)))
    return;

  sdl::string msg;
  msg.reserve(std::formatted_size(fmt, std::forward<Args>(args)...));

  std::format_to(
      std::back_inserter(msg),
      std::move(fmt),
      std::forward<Args>(args)...);
  SDL_LogMessage(
      static_cast<int            >(category),
      static_cast<SDL_LogPriority>(priority),
      "%s",
      msg.c_str());
}

template<
    typename    Category,
    typename ...Args>
void
log_message(
    Category                     category,
    log_priority                 priority,
    std::locale           const &loc,
    std::format_string<Args ...> fmt,
    Args                    &&...args)
requires
    requires { static_cast<int>(category); }
{
  if (static_cast<SDL_LogPriority>(priority) < SDL_GetLogPriority(static_cast<int>(category)))
    return;

  sdl::string msg;
  msg.reserve(std::formatted_size(loc, fmt, std::forward<Args>(args)...));

  std::format_to(
      std::back_inserter(msg),
      loc,
      std::move(fmt),
      std::forward<Args>(args)...);
  SDL_LogMessage(
      static_cast<int            >(category),
      static_cast<SDL_LogPriority>(priority),
      "%s",
      msg.c_str());
}


template<
    log_priority Priority,
    typename     Category,
    typename  ...Args>
void
log(
    Category                     category,
    std::format_string<Args ...> fmt,
    Args                    &&...args)
requires
    requires { static_cast<int>(category); }
{
  log_message(
      category,
      Priority,
      std::move(fmt),
      std::forward<Args>(args)...);
}

template<
    log_priority Priority,
    typename     Category,
    typename  ...Args>
void
log(
    Category                     category,
    std::locale           const &loc,
    std::format_string<Args ...> fmt,
    Args                    &&...args)
requires
    requires { static_cast<int>(category); }
{
  log_message(
      category,
      Priority,
      loc,
      std::move(fmt),
      std::forward<Args>(args)...);
}

template<
    typename ...Args>
void
log(
    std::format_string<Args ...> fmt,
    Args                    &&...args)
{
  log<log_priority::info>(
      log_category::application,
      std::move(fmt),
      std::forward<Args>(args)...);
}

template<
    typename ...Args>
void
log(
    std::locale           const &loc,
    std::format_string<Args ...> fmt,
    Args                    &&...args)
{
  log<log_priority::info>(
      log_category::application,
      loc,
      std::move(fmt),
      std::forward<Args>(args)...);
}


using log_output_function
= SDL_LogOutputFunction;

template<
    typename Fn>
concept log_output_callable
= std::invocable<
    Fn &,
    log_category, log_priority, std::string_view>;


[[nodiscard]] inline
log_output_function
get_default_log_output_function()
noexcept
{ return SDL_GetDefaultLogOutputFunction(); }


namespace detail::log
{
struct output_function_deleter
{
  void (*destroy)(void *) noexcept
  {};

  void
  operator()(
      void *fn) const
  noexcept
  { if (fn) this->destroy(fn); }
};

template<
    typename Fn>
void
destroy(
    void *fn)
noexcept
{
  using alloc_type   = sdl::allocator<Fn>;
  using alloc_traits = std::allocator_traits<alloc_type>;

  alloc_type alloc{};
  auto      *ptr  {static_cast<Fn *>(fn)};

  std::destroy_at(ptr);
  alloc_traits::deallocate(alloc, ptr, 1);
}

using output_function_ptr
= std::unique_ptr<void, output_function_deleter>;

template<
    typename    Fn,
    typename ...Args>
output_function_ptr
make_output_function_ptr(Args &&...args)
{
  using alloc_type   = sdl::allocator<Fn>;
  using alloc_traits = std::allocator_traits<alloc_type>;

  alloc_type alloc{};
  Fn        *ptr  {alloc_traits::allocate(alloc, 1)};

  try
  { std::construct_at(ptr, std::forward<Args>(args)...); }
  catch (...)
  { alloc_traits::deallocate(alloc, ptr, 1); throw; }

  return output_function_ptr{
      ptr,
      output_function_deleter{&destroy<Fn>}};
}


struct output_function_manager
{
  output_function_ptr fn;
  std::mutex          mtx;

  ~output_function_manager()
  noexcept
  {
    if (this->fn)
    {
      SDL_SetLogOutputFunction(
          SDL_GetDefaultLogOutputFunction(),
          nullptr);
    }
  }
};

inline output_function_manager output_function_mgr
{};


template<
    typename Fn>
void SDLCALL
output_function(
    void           *userdata,
    int             category,
    SDL_LogPriority priority,
    const char     *message)
noexcept
{
  try
  {
    std::invoke(
        *static_cast<Fn *>(userdata),
          static_cast<log_category>(category),
          static_cast<log_priority>(priority),
          std::string_view{message});
  }
  catch (...)
  { std::terminate(); }
}

} // namespace detail::log


template<
    typename Fn>
void
set_log_output_function(
    Fn &&arg_fn)
requires
    log_output_callable<std::decay_t<Fn>>
 && std::constructible_from<
        std::decay_t<Fn>,
        Fn &&>
{
  auto        &[fn, mtx]{detail::log::output_function_mgr};
  auto         next_fn  {detail::log::make_output_function_ptr<std::decay_t<Fn>>(std::forward<Fn>(arg_fn))};
  decltype(fn) prev_fn; // waits out the lock_guard before destroying the previous callback's data

  { std::lock_guard lock{mtx};
    SDL_SetLogOutputFunction(
        &detail::log::output_function<std::decay_t<Fn>>,
        next_fn.get());

    prev_fn = std::move(fn);
    fn      = std::move(next_fn);
  } // only now prev_fn is destroyed
}

inline
void
set_log_output_function(
    log_output_function next_fn,
    void               *userdata)
{
  auto        &[fn, mtx]{detail::log::output_function_mgr};
  decltype(fn) prev_fn; // waits out the lock_guard before destroying the previous callback's data

  { std::lock_guard lock{mtx};
    SDL_SetLogOutputFunction(
        next_fn,
        userdata);

    prev_fn = std::move(fn);
  } // only now prev_fn is destroyed
}

inline
void
reset_log_output_function()
{
  auto        &[fn, mtx]{detail::log::output_function_mgr};
  decltype(fn) prev_fn; // waits out the lock_guard before destroying the previous callback's data

  { std::lock_guard lock{mtx};
    SDL_SetLogOutputFunction(
        SDL_GetDefaultLogOutputFunction(),
        nullptr);

    prev_fn = std::move(fn);
  } // only now prev_fn is destroyed
}

} // namespace sdl

#endif // SDLPP_LOG_HPP
