#ifndef SDLPP_VERSION_HPP
#define SDLPP_VERSION_HPP

#include <SDL3/SDL_version.h>
#include <SDL3/SDL_revision.h>
#include <compare>
#include <cstddef>
#include <format>
#include <functional>

namespace sdl
{
class version
{
private:
  int m_major;
  int m_minor;
  int m_micro;

public:
  constexpr
  version(
      int major,
      int minor,
      int micro)
  noexcept
    : m_major{major}
    , m_minor{minor}
    , m_micro{micro}
  { }

  constexpr bool operator== (version const &) const noexcept = default;
  constexpr auto operator<=>(version const &) const noexcept = default;


  [[nodiscard]] constexpr int major() const noexcept { return SDL_VERSIONNUM_MAJOR(this->m_major); }
  [[nodiscard]] constexpr int minor() const noexcept { return SDL_VERSIONNUM_MINOR(this->m_minor); }
  [[nodiscard]] constexpr int micro() const noexcept { return SDL_VERSIONNUM_MICRO(this->m_micro); }
};


inline constexpr version compiled_version {SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION};
inline constexpr auto    compiled_revision{SDL_REVISION};


[[nodiscard]] inline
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

[[nodiscard]] inline
char const *
get_revision()
noexcept
{ return SDL_GetRevision(); }

} // namespace sdl


template<>
struct std::hash<
    sdl::version>
{
  [[nodiscard]]
  std::size_t
  operator()(
      sdl::version const &version) const
  noexcept
  {
    return std::hash<int>{}(SDL_VERSIONNUM(
        version.major(),
        version.minor(),
        version.micro()));
  }
};

template<
    typename Char>
struct std::formatter<
    sdl::version,
    Char>
{
  constexpr
  auto
  parse(
      std::basic_format_parse_context<Char> &ctx) const
  { return ctx.begin(); }

  auto
  format(
      sdl::version                    const &version,
      std::basic_format_parse_context<Char> &ctx) const
  {
    return std::format_to(
        ctx.out(),
        "{}.{}.{}",
        version.major(), version.minor(), version.micro());
  }
};


#endif // SDLPP_VERSION_HPP
