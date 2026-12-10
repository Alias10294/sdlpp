#ifndef SDLPP_IOSTREAM_HPP
#define SDLPP_IOSTREAM_HPP

#include <SDL3/SDL_iostream.h>
#include <span>
#include <stdexcept>
#include <streambuf>
#include <type_traits>
#include <utility>
#include "std/vector.hpp"
#include "error.hpp"
#include "memory.hpp"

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
  ioerror(
      iostatus status)
    : m_status{status}
  { }

  ioerror(
      SDL_IOStatus status)
    : ioerror{static_cast<iostatus>(status)}
  { }


  iostatus
  status() const
  noexcept
  { return this->m_status; }
};


class streambuf
  : public std::streambuf
{
  using base_type
  = std::streambuf;

public:
  using base_type::char_type;
  using base_type::traits_type;
  using base_type::int_type;
  using base_type::pos_type;
  using base_type::off_type;

private:
  using alloc_type
  = sdl::allocator<char_type>;

private:
  SDL_IOStream        *m_stream;
  std::span<char_type> m_buf;
  bool                 m_owns_buf;

private:
  void
  m_reset(
      std::span<char_type> buf = {})
  noexcept
  {
    this->setg(nullptr, nullptr, nullptr);
    this->setp(nullptr, nullptr);

    if (this->m_owns_buf)
      alloc_type{}.deallocate(this->m_buf.data(), this->m_buf.size());

    this->m_buf      = buf;
    this->m_owns_buf = false;
  }


  void
  m_sync_in()
  {
    if (this->eback() == nullptr)
      return;

    if (auto const remaining{this->egptr() - this->gptr()};
        remaining                                                  != 0
     && SDL_SeekIO(this->m_stream, 0 - remaining, SDL_IO_SEEK_CUR)  < 0)
      throw sdl::error{};

    this->setg(nullptr, nullptr, nullptr);
  }

  void
  m_sync_out()
  {
    if (this->pbase() == nullptr)
      return;

    if (auto const size{static_cast<std::size_t>(this->pptr() - this->pbase())};
        size != 0)
    {
      if (auto const count{SDL_WriteIO(this->m_stream, this->pbase(), size)};
          count != size)
      { // fail from SDL
        traits_type::move(
            this->pbase(),
            this->pbase() + count,
            size - count);

        this->pbump(-static_cast<int>(count));

        throw sdl::ioerror{SDL_GetIOStatus(this->m_stream)};
      }
    }

    this->setp(nullptr, nullptr);
  }

  void
  m_sync()
  {
    if (this->eback())
      this->m_sync_in ();
    else
      this->m_sync_out();
  }

protected:
  base_type *
  setbuf(
      char_type      *s,
      std::streamsize n) override
  {
    if (!s)
      throw std::invalid_argument{"invalid buffer pointer"};

    if (n <= 0 || !std::in_range<int>(n))
      throw std::invalid_argument{"invalid buffer size"};

    this->m_sync ();
    this->m_reset(std::span{std::ranges::subrange{s, s + n}});
    return this;
  }

  pos_type
  seekoff(
      off_type                off,
      std::ios_base::seekdir  dir,
      std::ios_base::openmode which = std::ios_base::in | std::ios_base::out) override
  {
    if (!(which & (std::ios_base::in | std::ios_base::out)))
      return pos_type{off_type{-1}};

    SDL_IOWhence whence;
    switch (dir)
    {
    case std::ios_base::beg: whence = SDL_IO_SEEK_SET; break;
    case std::ios_base::cur: whence = SDL_IO_SEEK_CUR; break;
    case std::ios_base::end: whence = SDL_IO_SEEK_END; break;
    default:                 return pos_type{off_type{-1}};
    }

    this->m_sync();

    auto const pos{SDL_SeekIO(this->m_stream, off, whence)};
    if (pos < 0)
      throw sdl::error{};

    return pos_type{static_cast<off_type>(pos)};
  }

  pos_type
  seekpos(
      pos_type                pos,
      std::ios_base::openmode which = std::ios_base::in | std::ios_base::out) override
  { return this->seekoff(pos, std::ios_base::beg, which); }

  int
  sync() override
  {
    this->m_sync();

    if (!SDL_FlushIO(this->m_stream))
      throw sdl::error{};

    return 0;
  }

  int_type
  underflow() override
  {
    if (this->gptr() != this->egptr())
      return traits_type::to_int_type(*this->gptr());

    this->m_sync_out();
    this->setg(nullptr, nullptr, nullptr);

    auto const count{SDL_ReadIO(
        this->m_stream,
        this->m_buf.data(),
        this->m_buf.size())};
    if (count == 0)
    {
      if (auto const status{SDL_GetIOStatus(this->m_stream)};
          status != SDL_IO_STATUS_EOF)
        throw sdl::ioerror{status};

      return traits_type::eof();
    }

    this->setg(
        this->m_buf.data(),
        this->m_buf.data(),
        this->m_buf.data() + count);
    return traits_type::to_int_type(*this->gptr());
  }

  int_type
  overflow(
      int_type c = traits_type::eof()) override
  {
    if (traits_type::eq_int_type(c, traits_type::eof()))
    {
      this->m_sync_out();
      return traits_type::not_eof(c);
    }

    this->m_sync();
    this->setp(
        this->m_buf.data(),
        this->m_buf.data() + this->m_buf.size());

    *this->pptr() = traits_type::to_char_type(c);
    this->pbump(1);

    return c;
  }

public:
  streambuf(
      SDL_IOStream *stream,
      std::size_t   n)
    : m_stream  {stream}
    , m_owns_buf{false}
  {
    if (this->m_stream == nullptr)
      throw std::invalid_argument{"invalid stream pointer"};

    if (n == 0 || !std::in_range<int>(n))
      throw std::invalid_argument{"invalid buffer size"};

    this->m_buf      = std::span{alloc_type{}.allocate(n), n};
    this->m_owns_buf = true;
  }

  streambuf(
      streambuf const &)
  = delete;

  streambuf(
      streambuf &&other)
  noexcept
    : m_stream  {nullptr}
    , m_owns_buf{false}
  { this->swap(other); }


  streambuf &
  operator=(
      streambuf const &)
  = delete;

  streambuf &
  operator=(
      streambuf &&other)
  {
    if (this == std::addressof(other))
      return *this;

    this->m_sync ();
    this->m_reset();

    this->m_stream = nullptr;
    this->swap(other);

    return *this;
  }


  ~streambuf() override
  {
    try
    { this->m_sync(); }
    // avoid any throw in the destructor
    catch (...)
    { }

    this->m_reset();
  }


  void
  swap(
      streambuf &other)
  noexcept
  {
    using std::swap;

    base_type::swap(other);
    swap(this->m_stream  , other.m_stream);
    swap(this->m_buf     , other.m_buf);
    swap(this->m_owns_buf, other.m_owns_buf);
  }

  friend
  void
  swap(
      streambuf &lhs,
      streambuf &rhs)
  noexcept
  { lhs.swap(rhs); }
};

} // namespace sdl

#endif // SDLPP_IOSTREAM_HPP
