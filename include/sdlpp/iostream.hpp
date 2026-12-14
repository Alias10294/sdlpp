#ifndef SDLPP_IOSTREAM_HPP
#define SDLPP_IOSTREAM_HPP

#include <SDL3/SDL_iostream.h>
#include <bit>
#include <type_traits>
#include "error.hpp"

namespace sdl
{
enum class iostatus
  : std::underlying_type_t<SDL_IOStatus>
{
  ready     = SDL_IO_STATUS_READY,
  error     = SDL_IO_STATUS_ERROR,
  eof       = SDL_IO_STATUS_EOF,
  not_ready = SDL_IO_STATUS_NOT_READY,
  readonly  = SDL_IO_STATUS_READONLY,
  writeonly = SDL_IO_STATUS_WRITEONLY
};


class ioerror
  : public error
{
private:
  iostatus m_status;

public:
  explicit
  ioerror(
      iostatus status)
    : m_status{status}
  { }

  explicit
  ioerror(
      SDL_IOStatus status)
    : ioerror{static_cast<iostatus>(status)}
  { }


  [[nodiscard]] constexpr
  iostatus
  status() const
  noexcept
  { return this->m_status; }
};


// class iostream
// {
// private:
//   SDL_IOStream *m_ios;
//   std::endian   m_endian;
//
// private:
//   iostream(
//       SDL_IOStream *ios,
//       std::endian   endian)
//     : m_ios   {ios}
//     , m_endian{endian}
//   { }
//
// public:
//   iostream &
//   read(
//       std::byte  *data,
//       std::size_t size)
// };

} // namespace sdl

#endif // SDLPP_IOSTREAM_HPP
