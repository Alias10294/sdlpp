#ifndef SDLPP_INIT_HPP
#define SDLPP_INIT_HPP

#include <SDL3/SDL_init.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include "detail/string.hpp"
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

  return std::optional<sdl::string>{std::in_place, value};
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
class init_guard
{
public:
  static constexpr init_flags flags
  {Flags};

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
  { SDL_QuitSubSystem(flags); }
};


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


template<
    init_flags Flags>
[[nodiscard]]
init_guard<Flags>
init()
{ return init_guard<Flags>{}; }


[[nodiscard]] inline
init_flags
was_init(
    init_flags flags = 0)
noexcept
{ return SDL_WasInit(flags); }


// TODO: run_on_main_thread

} // namespace sdl

#endif // SDLPP_INIT_HPP
