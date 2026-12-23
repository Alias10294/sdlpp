#ifndef SDLPP_POWER_HPP
#define SDLPP_POWER_HPP

#include <SDL3/SDL_power.h>
#include <chrono>
#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>
#include "error.hpp"

namespace sdl
{
enum class power_state
  : std::underlying_type_t<SDL_PowerState>
{
  unknown    = SDL_POWERSTATE_UNKNOWN,
  on_battery = SDL_POWERSTATE_ON_BATTERY,
  no_battery = SDL_POWERSTATE_NO_BATTERY,
  charging   = SDL_POWERSTATE_CHARGING,
  charged    = SDL_POWERSTATE_CHARGED,
};


// forward declaration to bypass hidden friend declaration
class power_info;

[[nodiscard]] inline
power_info
get_power_info();


class power_info
{
private:
  SDL_PowerState m_state;
  int            m_seconds;
  int            m_percent;

private:
  constexpr
  power_info(
      SDL_PowerState state,
      int            seconds,
      int            percent)
  noexcept
    : m_state  {state}
    , m_seconds{seconds}
    , m_percent{percent}
  { }

public:
  constexpr
  power_info()
  noexcept
    : m_state  {SDL_POWERSTATE_UNKNOWN}
    , m_seconds{-1}
    , m_percent{-1}
  { }


  [[nodiscard]] constexpr
  power_state
  get_state_estimate() const
  noexcept
  { return static_cast<power_state>(this->m_state); }

  [[nodiscard]] constexpr
  bool
  has_remaining_time_estimate() const
  noexcept
  { return this->m_seconds != -1; }

  [[nodiscard]] constexpr
  std::optional<std::chrono::seconds>
  get_remaining_time_estimate() const
  noexcept
  {
    return this->has_remaining_time_estimate()
         ? std::optional<std::chrono::seconds>{std::in_place, this->m_seconds}
         : std::nullopt;
  }

  [[nodiscard]] constexpr
  bool
  has_percentage_estimate() const
  noexcept
  { return this->m_percent != -1; }

  [[nodiscard]] constexpr
  std::optional<std::uint8_t>
  get_percentage_estimate() const
  noexcept
  {
    return this->has_percentage_estimate()
         ? std::optional{static_cast<std::uint8_t>(this->m_percent)}
         : std::nullopt;
  }


  void
  refresh()
  { *this = get_power_info(); }

public:
  [[nodiscard]] friend
  power_info
  get_power_info()
  {
    int        seconds;
    int        percent;
    auto const state  {SDL_GetPowerInfo(&seconds, &percent)};
    if (state == SDL_POWERSTATE_ERROR)
      throw error{};

    return power_info{state, seconds, percent};
  }
};

} // namespace sdl

#endif //SDLPP_POWER_HPP