#ifndef SDLPP_VERSION_HPP
#define SDLPP_VERSION_HPP

#include <SDL3/SDL_version.h>
#include <cstddef>
#include <format>
#include <functional>

namespace sdl
{
class version
{
private:
  int m_value;

public:
  constexpr
  version(
      int major,
      int minor,
      int micro)
  noexcept
    : m_value{SDL_VERSIONNUM(major, minor, micro)}
  { }

  constexpr bool operator== (version const &) const noexcept = default;
  constexpr auto operator<=>(version const &) const noexcept = default;


  [[nodiscard]] constexpr int value() const noexcept { return this->m_value; }
  [[nodiscard]] constexpr int major() const noexcept { return SDL_VERSIONNUM_MAJOR(this->m_value); }
  [[nodiscard]] constexpr int minor() const noexcept { return SDL_VERSIONNUM_MINOR(this->m_value); }
  [[nodiscard]] constexpr int micro() const noexcept { return SDL_VERSIONNUM_MICRO(this->m_value); }
};


inline constexpr version compiled_version{
    SDL_MAJOR_VERSION,
    SDL_MINOR_VERSION,
    SDL_MICRO_VERSION};


[[nodiscard]]
version
get_version()
noexcept
{
  int const value{SDL_GetVersion()};

  return version{
      SDL_VERSIONNUM_MAJOR(value),
      SDL_VERSIONNUM_MINOR(value),
      SDL_VERSIONNUM_MICRO(value)};
}


[[nodiscard]]
char const *
get_revision()
noexcept
{ return SDL_GetRevision(); }

} // namespace sdl


template<>
struct std::hash<
    sdl::version>
{
  [[nodiscard]] constexpr
  std::size_t
  operator()(
      sdl::version const &version) const
  noexcept
  { return std::hash<int>{}(version.value()); }
};

template<>
struct std::formatter<
    sdl::version>
  : std::formatter<int>
{
  template<
      typename FormatContext>
  auto
  format(
      sdl::version const &version,
      FormatContext      &ctx) const
  { return formatter<int>::format(version.value(), ctx); }
};


#endif // SDLPP_VERSION_HPP
