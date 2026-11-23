#ifndef SDLPP_INIT_HPP
#define SDLPP_INIT_HPP

#include <SDL3/SDL_init.h>
#include <concepts>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include "detail/string.hpp"
#include "std/list.hpp"
#include "std/string.hpp"
#include "error.hpp"

namespace sdl
{
using init_flags
= SDL_InitFlags;

inline constexpr init_flags init_audio   {SDL_INIT_AUDIO   };
inline constexpr init_flags init_camera  {SDL_INIT_CAMERA  };
inline constexpr init_flags init_events  {SDL_INIT_EVENTS  };
inline constexpr init_flags init_gamepad {SDL_INIT_GAMEPAD };
inline constexpr init_flags init_haptic  {SDL_INIT_HAPTIC  };
inline constexpr init_flags init_joystick{SDL_INIT_JOYSTICK};
inline constexpr init_flags init_sensor  {SDL_INIT_SENSOR  };
inline constexpr init_flags init_video   {SDL_INIT_VIDEO   };

inline constexpr
init_flags
init_all
{init_audio | init_camera | init_events | init_gamepad | init_haptic | init_joystick | init_sensor | init_video};

namespace detail
{
[[nodiscard]] constexpr
init_flags
init_dependency_flags(
    init_flags flags)
noexcept
{
  if (flags & init_gamepad)
    flags |= init_joystick;

  if (flags & (init_audio | init_camera | init_joystick | init_sensor | init_video))
    flags |= init_events;

  return flags;
}

} // namespace detail


inline constexpr auto app_metadata_property_name      {SDL_PROP_APP_METADATA_NAME_STRING      };
inline constexpr auto app_metadata_property_version   {SDL_PROP_APP_METADATA_VERSION_STRING   };
inline constexpr auto app_metadata_property_identifier{SDL_PROP_APP_METADATA_IDENTIFIER_STRING};
inline constexpr auto app_metadata_property_creator   {SDL_PROP_APP_METADATA_CREATOR_STRING   };
inline constexpr auto app_metadata_property_copyright {SDL_PROP_APP_METADATA_COPYRIGHT_STRING };
inline constexpr auto app_metadata_property_url       {SDL_PROP_APP_METADATA_URL_STRING       };
inline constexpr auto app_metadata_property_type      {SDL_PROP_APP_METADATA_TYPE_STRING      };


template<
    typename Name,
    typename Version,
    typename Identifier>
void
set_app_metadata(
    Name       const &name,
    Version    const &version,
    Identifier const &identifier)
requires
    std::same_as<decltype(detail::c_str(name      )), char const *>
 && std::same_as<decltype(detail::c_str(version   )), char const *>
 && std::same_as<decltype(detail::c_str(identifier)), char const *>
{
  if (!SDL_SetAppMetadata(
      detail::c_str(name      ),
      detail::c_str(version   ),
      detail::c_str(identifier)))
    throw sdl::error{};
}

template<
    typename Name,
    typename Value>
void
set_app_metadata_property(
    Name  const &name,
    Value const &value)
requires
    std::same_as<decltype(detail::c_str(name )), char const *>
 && std::same_as<decltype(detail::c_str(value)), char const *>
{
  if (!SDL_SetAppMetadataProperty(
      detail::c_str(name ),
      detail::c_str(value)))
    throw sdl::error{};
}

template<
    typename Name>
[[nodiscard]]
std::optional<sdl::string>
get_app_metadata_property(
    Name const &name)
requires std::same_as<decltype(detail::c_str(name)), char const *>
{
  auto value{SDL_GetAppMetadataProperty(detail::c_str(name))};
  if (!value)
    return std::nullopt;

  return std::optional<sdl::string>{
      std::in_place,
      value};
}


namespace detail
{
inline std::thread::id main_thread_id
{};

inline
void
set_main_thread_to_this_thread()
{ main_thread_id = std::this_thread::get_id(); }

} // namespace detail


[[nodiscard]] inline
bool
is_main_thread()
noexcept
{ return std::this_thread::get_id() == detail::main_thread_id; }


template<init_flags Flags>
requires (
    (Flags != 0)
 && (Flags & ~init_all) == 0)
class init_guard;

template<
    typename,
    init_flags>
struct is_init_guard_for
  : std::false_type
{ };

template<
    typename   T,
    init_flags Flags>
inline constexpr
bool
is_init_guard_for_v
{is_init_guard_for<T, Flags>::value};

template<
    typename   T,
    init_flags Flags>
concept init_guard_for
= is_init_guard_for_v<T, Flags>;

template<
    init_flags Provided,
    init_flags Required>
struct is_init_guard_for<
    init_guard<Provided>,
    Required>
  : std::bool_constant<(detail::init_dependency_flags(Provided) & Required) == Required>
{ };


namespace detail::init
{
template<
    typename    Fn,
    typename ...Args>
class task
{
private:
  std::tuple<Fn, Args ...> m_data;

public:
  template<
      typename    F,
      typename ...A>
  explicit
  task(
      F &&   fn,
      A &&...args)
    : m_data{std::forward<F>(fn), std::forward<A>(args)...}
  { }


  void
  operator()()
  {
    std::apply(
        [](
            auto &   fn,
            auto &...args)
        {
          static_cast<void>(std::invoke(
              std::move(fn),
              std::move(args)...));
        },
        this->m_data);
  }
};


namespace sync
{
template<
    typename Task>
struct task_state
{
  Task              *task;
  std::exception_ptr eptr;
};

template<
    typename Task>
void SDLCALL
callback(
    void *userdata)
noexcept
{
  auto &[task, eptr]{*static_cast<task_state<Task> *>(userdata)};

  try
  { (*task)(); }
  catch (...)
  { eptr = std::current_exception(); }
}

} // namespace sync
} // namespace detail::init

template<
    typename    Guard,
    typename    Fn,
    typename ...Args>
void
run_on_main_thread(
    Guard    &guard,
    Fn      &&fn,
    Args &&...args)
requires
    init_guard_for<
        std::remove_cvref_t<Guard>,
        sdl::init_events>
 && std::invocable<
        std::decay_t<Fn  >,
        std::decay_t<Args> ...>
{
  using task_type  = detail::init::task<std::decay_t<Fn>, std::decay_t<Args> ...>;
  using task_state = detail::init::sync::task_state<task_type>;

  task_type task{
      std::forward<Fn  >(fn  ),
      std::forward<Args>(args)...};
  if (is_main_thread())
  { task(); return; }

  task_state state{
     .task{&task},
     .eptr{}};

  if (!SDL_RunOnMainThread(
      &detail::init::sync::callback<task_type>,
      static_cast<void *>(&state),
      true))
    throw sdl::error{};

  if (state.eptr)
    std::rethrow_exception(state.eptr);
}


namespace detail::init::async
{
template<
    typename Task>
void
destroy_task(
    void *obj)
noexcept
{
  using alloc_type   = sdl::allocator<Task>;
  using alloc_traits = std::allocator_traits<alloc_type>;

  alloc_type alloc{};
  Task      *ptr  {static_cast<Task *>(obj)};

  std::destroy_at         (ptr);
  alloc_traits::deallocate(alloc, ptr, 1);
}

struct task_entry
{
  sdl::list<task_entry>::iterator pos;
  void                           *obj;
  void                          (*destroy)(void *) noexcept;

  template<
      typename    Task,
      typename ...Args>
  task_entry(
      std::in_place_type_t<Task>,
      Args &&...args)
    : obj    {}
    , destroy{&destroy_task<Task>}
  {
    using alloc_type   = sdl::allocator<Task>;
    using alloc_traits = std::allocator_traits<alloc_type>;

    alloc_type alloc{};
    Task      *ptr  {alloc_traits::allocate(alloc, 1)};

    try
    { std::construct_at(ptr, std::forward<Args>(args)...); }
    catch (...)
    { alloc_traits::deallocate(alloc, ptr, 1); throw; }

    this->obj = ptr;
  }

  task_entry(task_entry const &) = delete;
  task_entry(task_entry &&     ) = delete;

  ~task_entry()
  noexcept
  { this->destroy(this->obj); }
};

inline sdl::list<task_entry> pending{};
inline std::mutex            mtx    {};

template<
    typename Task>
void SDLCALL
callback(
    void *userdata)
noexcept
{
  auto           const *entry  {static_cast<task_entry *>(userdata)};
  sdl::list<task_entry> current{};

  { std::lock_guard lock{mtx};
    current.splice(
        current.end(),
        pending,
        entry->pos);
  }

  try
  { (*static_cast<Task *>(current.front().obj))(); }
  catch (...)
  { std::terminate(); }
}

} // namespace detail::init::async

template<
    typename    Guard,
    typename    Fn,
    typename ...Args>
void
async_run_on_main_thread(
    Guard    &guard,
    Fn      &&fn,
    Args &&...args)
requires
    init_guard_for<
        std::remove_cvref_t<Guard>,
        sdl::init_events>
 && std::invocable<
        std::decay_t<Fn  >,
        std::decay_t<Args> ...>
{
  using task_type       = detail::init::task<std::decay_t<Fn>, std::decay_t<Args> ...>;
  using task_entry_list = decltype(detail::init::async::pending);

  if (is_main_thread())
  {
    task_type task{
        std::forward<Fn  >(fn),
        std::forward<Args>(args)...};

    try
    { task(); }
    catch (...)
    { std::terminate(); }

    return;
  }

  task_entry_list staged  {};
  auto            it      {staged.emplace(
      staged.end(),
      std::in_place_type<task_type>,
      std::forward<Fn  >(fn  ),
      std::forward<Args>(args)...)};
  task_entry_list rejected{};
  bool            success;

  it->pos = it;

  { std::lock_guard lock   {detail::init::async::mtx};
    auto           &pending{detail::init::async::pending};

    pending.splice(
        pending.end(),
        staged,
        it);

    success = SDL_RunOnMainThread(
        &detail::init::async::callback<task_type>,
        static_cast<void *>(std::addressof(*it)),
        false);
    if (!success)
    {
      rejected.splice(
          rejected.end(),
          pending,
          it);
    }
  }

  if (!success)
  {
    rejected.clear();
    throw sdl::error{};
  }
}


[[nodiscard]] inline
init_flags
was_init(
    init_flags flags = 0)
noexcept
{ return SDL_WasInit(flags); }

template<init_flags Flags>
requires (
    (Flags != 0)
 && (Flags & ~init_all) == 0)
class init_guard
{
public:
  static constexpr init_flags flags
  {Flags};

private:
  static
  void
  quit_subsystem()
  noexcept
  {
    if constexpr (detail::init_dependency_flags(flags) & init_events)
    { // abandon main-thread scheduled tasks when event subsystem is quit
      decltype(detail::init::async::pending) abandoned{};

      { std::lock_guard lock{detail::init::async::mtx};
        SDL_QuitSubSystem(flags);

        if (!(was_init(init_events) & init_events))
        {
          abandoned.splice(
              abandoned.end(),
              detail::init::async::pending);
        }
      }
    }
    else
      SDL_QuitSubSystem(flags);
  }

public:
  init_guard()
  {
    if (!is_main_thread())
      throw std::logic_error{"object must be constructed on the main thread"};

    if (!SDL_InitSubSystem(flags))
      throw sdl::error{};
  }

  init_guard(init_guard const &) = delete;
  init_guard(init_guard &&     ) = delete;

  init_guard &operator=(init_guard const &) = delete;
  init_guard &operator=(init_guard &&     ) = delete;

  ~init_guard()
  noexcept
  { quit_subsystem(); }
};

template<
    init_flags Flags>
[[nodiscard]]
init_guard<Flags>
init()
{ return init_guard<Flags>{}; }

} // namespace sdl

#endif // SDLPP_INIT_HPP
