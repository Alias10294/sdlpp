#ifndef SDLPP_IOSTREAM_HPP
#define SDLPP_IOSTREAM_HPP

#include <SDL3/SDL_iostream.h>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <ios>
#include <limits>
#include <memory>
#include <span>
#include <streambuf>
#include <string>
#include <type_traits>
#include <utility>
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


template<
    typename CharT,
    typename Traits = std::char_traits<CharT>>
class basic_streambuf
  : public std::basic_streambuf<CharT, Traits>
{
  using base_type
  = std::basic_streambuf<CharT, Traits>;

public:
  using typename base_type::char_type;
  using typename base_type::traits_type;
  using typename base_type::int_type;
  using typename base_type::pos_type;
  using typename base_type::off_type;

private:
  enum class access
    : unsigned char
  { none, reading, writing };


  using alloc_type
  = sdl::allocator<char_type>;


  static constexpr
  std::size_t
  s_char_width{sizeof(char_type)};

private:
  SDL_IOStream           *m_ios;
  char_type              *m_buf;
  unsigned int            m_buf_sz;
  std::ios_base::openmode m_mode;
  bool                    m_owns_buf;
  access                  m_cur_acc;
  unsigned char           m_debt_bytes; // when SDL partially accesses a character, its already-accessed bytes are counted here
  bool                    m_valid_pos;  // whether this buffer and SDL's position in their buffer are consistent

private:
  [[nodiscard]] constexpr
  bool
  m_has_buf() const
  noexcept
  { return this->m_buf != nullptr; }

  [[nodiscard]] constexpr
  std::size_t
  m_r_buf_sz() const
  noexcept
  { return this->m_buf_sz; }

  [[nodiscard]] constexpr
  std::size_t
  m_w_buf_sz() const
  noexcept
  { return this->m_buf_sz - 1; }

  void
  m_create_buf(std::streamsize n)
  {
    this->m_buf      = alloc_type{}.allocate(n);
    this->m_buf_sz   = n;
    this->m_owns_buf = true;
  }

  void
  m_destroy_buf()
  noexcept
  {
    if (this->m_owns_buf)
      alloc_type{}.deallocate(this->m_buf, this->m_buf_sz);

    this->m_buf      = nullptr;
    this->m_owns_buf = false;
  }


  [[nodiscard]] static constexpr
  bool
  s_is_valid_off(
      off_type off)
  noexcept
  {
    static constexpr
    auto
    width{static_cast<Sint64>(s_char_width)};

    return std::in_range<Sint64>(off)
        && off >= std::numeric_limits<Sint64>::min() / width
        && off <= std::numeric_limits<Sint64>::max() / width;
  }

  [[nodiscard]] static constexpr
  bool
  s_is_valid_buf_sz(
      std::streamsize n)
  noexcept
  {
    return n > 1
        && std::in_range<int           >(n)
        && std::in_range<std::size_t   >(n)
        && n <= std::numeric_limits<std::size_t>::max() / s_char_width
        && std::in_range<off_type      >(n)
        && s_is_valid_off(static_cast<off_type>(n))
        && std::in_range<std::ptrdiff_t>(n);
  }


  void
  m_invalidate_position()
  noexcept
  {
    this->setg(nullptr, nullptr, nullptr);
    this->setp(nullptr, nullptr);

    this->m_cur_acc    = access::none;
    this->m_debt_bytes = 0;
    this->m_valid_pos  = false;
  }

  Sint64
  m_tell()
  {
    auto const pos{SDL_TellIO(this->m_ios)};
    if (pos < 0)
    {
      this->m_invalidate_position();
      throw sdl::error{};
    }

    return pos;
  }

  bool
  m_restore_position(
      Sint64 pos)
  noexcept
  {
    if (pos >= 0
     && SDL_SeekIO(this->m_ios, pos, SDL_IO_SEEK_SET) == pos)
      return true;

    this->m_invalidate_position();
    return false;
  }

  void
  m_exact_seek(
      Sint64 previous,
      Sint64 expected)
  {
    auto const res{SDL_SeekIO(
        this->m_ios,
        expected,
        SDL_IO_SEEK_SET)};
    if (res == expected)
      return;

    try
    {
      if (res < 0)
        throw sdl::error{};

      throw std::ios_base::failure{"inexact seek"};
    }
    catch (...)
    {
      this->m_restore_position(previous);
      throw;
    }
  }

  [[nodiscard]] constexpr
  bool
  m_is_bidir() const
  noexcept
  {
    constexpr auto mode{std::ios_base::in | std::ios_base::out};

    return (this->m_mode & mode) == mode;
  }

  void
  m_r_unread_remaining()
  {
    auto const remaining{static_cast<Sint64>(this->egptr() - this->gptr())};
    auto const bytes    {remaining * static_cast<Sint64>(s_char_width) + static_cast<Sint64>(this->m_debt_bytes)};
    if (bytes == 0 && !this->m_is_bidir())
      return;

    auto const prev{m_tell()};
    if (prev < bytes)
    {
      this->m_invalidate_position();
      throw std::ios_base::failure{"invalid stream position"};
    }

    this->m_exact_seek(prev, prev - bytes);
  }

  int_type
  m_w_write_remaining(
      int_type ch = traits_type::eof())
  {
    if (!traits_type::eq_int_type(ch, traits_type::eof()))
    {
      if (this->pptr() - this->pbase() == this->m_buf_sz)
        this->m_w_write_remaining();
      // we overclock the buffer (i.e. write ch in the reserved slot to then write everything as one block)
      if (this->pptr() == this->epptr())
      {
        auto const pending{static_cast<int>(this->pptr() - this->pbase())};

        this->setp(
            this->m_buf,
            this->m_buf + this->m_buf_sz);
        this->pbump(pending);
      }

      *this->pptr() = traits_type::to_char_type(ch);
      this->pbump(1);
    }

    auto const remaining{static_cast<std::size_t>(this->pptr() - this->pbase())};
    if (remaining == 0)
      return traits_type::not_eof(ch);

    auto const data {
        std::as_bytes(std::span{this->pbase(), remaining})};
    auto const bytes{
        data.size() - this->m_debt_bytes};
    auto const wrote{SDL_WriteIO(
        this->m_ios,
        data.data() + this->m_debt_bytes,
        bytes)};

    auto const total   {static_cast<std::size_t>(this->m_debt_bytes) + wrote};
    auto const consumed{total / s_char_width};
    auto const pending {remaining - consumed};

    this->m_debt_bytes = static_cast<unsigned char>(total % s_char_width);

    if (consumed != 0 && pending != 0)
      std::memmove(this->pbase(), this->pbase() + consumed, pending * s_char_width);

    // in case the buffer is still overclocked
    this->setp(
        this->m_buf,
        this->m_buf + (pending > this->m_w_buf_sz() ? this->m_buf_sz : this->m_w_buf_sz()));
    this->pbump(static_cast<int>(pending));

    if (wrote != bytes)
      throw sdl::ioerror{SDL_GetIOStatus(this->m_ios)};

    return traits_type::not_eof(ch);
  }

  void
  m_r_stop()
  {
    this->m_r_unread_remaining();

    this->setg(nullptr, nullptr, nullptr);
    this->m_cur_acc    = access::none;
    this->m_debt_bytes = 0;
  }

  void
  m_w_stop()
  {
    this->m_w_write_remaining();

    if (this->m_is_bidir())
    {
      auto const pos{m_tell()};
      this->m_exact_seek(pos, pos);
    }

    this->setp(nullptr, nullptr);
    this->m_cur_acc    = access::none;
    this->m_debt_bytes = 0;
  }

  void
  m_stop()
  {
    switch (this->m_cur_acc)
    {
    case access::none:    break;
    case access::reading: this->m_r_stop(); break;
    case access::writing: this->m_w_stop(); break;
    }
  }


  void
  m_r_start()
  {
    this->setg(this->m_buf, this->m_buf, this->m_buf);
    this->m_cur_acc = access::reading;
  }

  void
  m_w_start()
  {
    this->setp(this->m_buf, this->m_buf + this->m_w_buf_sz());
    this->m_cur_acc = access::writing;
  }


  int_type
  m_r_refill_buf()
  {
    std::memmove(
        this->eback(),
        this->egptr(),
        this->m_debt_bytes);

    auto const data{std::as_writable_bytes(std::span{
        this->m_buf,
        this->m_r_buf_sz()})};

    for (;;) // try to at least get one complete character in the buffer
    {
      auto const bytes {
          data.size() - this->m_debt_bytes};
      auto const read  {SDL_ReadIO(
          this->m_ios,
          data.data() + this->m_debt_bytes,
          bytes)};
      auto const status{SDL_GetIOStatus(
          this->m_ios)};

      auto const total   {static_cast<std::size_t>(this->m_debt_bytes) + read};
      auto const consumed{total / s_char_width};

      this->setg(
          this->m_buf,
          this->m_buf,
          this->m_buf + consumed);
      this->m_debt_bytes = static_cast<unsigned char>(total % s_char_width);

      if (status == SDL_IO_STATUS_EOF)
      {
        if (consumed != 0)
          return traits_type::to_int_type(*this->gptr());
        if (this->m_debt_bytes != 0)
          throw std::ios_base::failure{"incomplete trailing character"};

        return traits_type::eof();
      }
      if      (status == SDL_IO_STATUS_NOT_READY)
      {
        if (consumed == 0)
          throw sdl::ioerror{status};
      }
      else if (status != SDL_IO_STATUS_READY)
        throw sdl::ioerror{status};

      if (consumed != 0)
        return traits_type::to_int_type(*this->gptr());
      if (read == 0)
        throw std::ios_base::failure{"inconclusive reading"};
    }
  }

protected:
  base_type *
  setbuf(
      char_type      *s,
      std::streamsize n)
  noexcept
  override
  {
    if (this->is_open())
      return this;

    if (s == nullptr)
      return nullptr;
    if (!s_is_valid_buf_sz(n))
      return nullptr;

    this->m_destroy_buf();
    this->m_buf    = s;
    this->m_buf_sz = static_cast<unsigned int>(n);
    return this;
  }

  pos_type
  seekoff(
      off_type                off,
      std::ios_base::seekdir  dir,
      std::ios_base::openmode     = std::ios_base::in | std::ios_base::out)
  override
  {
    pos_type const failure{off_type{-1}};

    if (!this->is_open())
      return failure;
    if (!this->m_valid_pos && dir != std::ios_base::beg)
      return failure;

    if (!s_is_valid_off(off))
      return failure;
    if (dir == std::ios_base::beg && off < 0)
      return failure;

    this->m_stop();

    Sint64 const previous{this->m_valid_pos ? this->m_tell() : Sint64{-1}};
    Sint64       base;
    switch (dir)
    {
    case std::ios_base::beg:
      base = 0;
      break;
    case std::ios_base::cur:
      base = previous;
      break;
    case std::ios_base::end:
      base = SDL_SeekIO(this->m_ios, 0, SDL_IO_SEEK_END);
      if (base < 0)
      {
        try
        { throw sdl::error{}; }
        catch (...)
        { this->m_restore_position(previous); throw; }
      }
      break;
    default:
      return failure;
    }

    auto const fail
    = [dir, this, previous, failure]
        {
          if (dir == std::ios_base::end)
          {
            if (!this->m_restore_position(previous))
              throw std::ios_base::failure{"position restoration failed"};
          }
          return failure;
        };

    auto const bytes{static_cast<Sint64>(off) * static_cast<Sint64>(s_char_width)};
    if (bytes < 0 - base)
      return fail();
    if (bytes > std::numeric_limits<Sint64>::max() - base)
      return fail();

    auto const expected{base + bytes};
    if (!std::in_range<off_type>(expected))
      return fail();
    if (expected % static_cast<Sint64>(s_char_width) != 0)
      return fail();

    this->m_exact_seek(previous, expected);
    this->m_valid_pos = true;

    return pos_type{static_cast<off_type>(expected)};
  }

  pos_type
  seekpos(
      pos_type                pos,
      std::ios_base::openmode     = std::ios_base::in | std::ios_base::out)
  override
  {
    auto const off  {static_cast<off_type>(pos)};
    auto const width{static_cast<off_type>(s_char_width)};

    if (off < 0 || off % width != 0)
      return pos_type{off_type{-1}};

    return this->seekoff(
        off / width,
        std::ios_base::beg);
  }

  int
  sync()
  override
  {
    if (!this->is_open())
      return -1;
    if (!this->m_valid_pos)
      throw std::ios_base::failure{"invalid stream position"};

    if (this->m_cur_acc == access::reading)
      return 0;
    if (this->m_cur_acc == access::writing)
      this->m_w_write_remaining();

    if (this->m_mode & std::ios_base::out)
    {
      if (!SDL_FlushIO(this->m_ios))
        throw sdl::error{};
    }

    return 0;
  }

  int_type
  underflow()
  override
  {
    if (!this->is_open())
      return traits_type::eof();
    if (!this->m_valid_pos)
      throw std::ios_base::failure{"invalid stream position"};
    if (!(this->m_mode & std::ios_base::in))
      return traits_type::eof();

    if (this->m_cur_acc == access::writing)
      this->m_w_stop();
    if (this->m_cur_acc == access::none)
      this->m_r_start();

    if (this->gptr() != this->egptr())
      return traits_type::to_int_type(*this->gptr());

    return this->m_r_refill_buf();
  }

  // std::streamsize
  // xsgetn(
  //     char_type      *s,
  //     std::streamsize count)
  // override;

  int_type
  overflow(
      int_type ch = traits_type::eof())
  override
  {
    if (!this->is_open())
      return traits_type::eof();
    if (!this->m_valid_pos)
      throw std::ios_base::failure{"invalid stream position"};
    if (!(this->m_mode & std::ios_base::out))
      return traits_type::eof();

    if (this->m_cur_acc == access::reading)
      this->m_r_stop();
    if (this->m_cur_acc == access::none)
      this->m_w_start();

    return this->m_w_write_remaining(ch);
  }

  // std::streamsize
  // xsputn(
  //     char_type const *s,
  //     std::streamsize  count)
  // override;

  // int_type
  // pbackfail(
  //     int_type ch = traits_type::eof())
  // override;

public:
  basic_streambuf()
    : m_ios       {nullptr}
    , m_buf       {nullptr}
    , m_buf_sz    {0}
    , m_mode      {}
    , m_owns_buf  {false}
    , m_cur_acc   {access::none}
    , m_debt_bytes{0}
    , m_valid_pos {false}
  { }

  basic_streambuf(
      basic_streambuf const &)
  = delete;

  basic_streambuf(
      basic_streambuf &&other)
    : basic_streambuf{}
  { this->swap(other); }


  ~basic_streambuf()
  override
  {
    try
    { this->close(); }
    catch (...)
    { }
  }


  basic_streambuf &
  operator=(
      basic_streambuf const &)
  = delete;

  basic_streambuf &
  operator=(
      basic_streambuf &&other)
  {
    this->close();
    this->swap(other);
    return *this;
  }


  void
  swap(
      basic_streambuf &other)
  {
    using std::swap;

    base_type::swap(other);
    swap(this->m_ios       , other.m_ios);
    swap(this->m_buf       , other.m_buf);
    swap(this->m_buf_sz    , other.m_buf_sz);
    swap(this->m_mode      , other.m_mode);
    swap(this->m_owns_buf  , other.m_owns_buf);
    swap(this->m_cur_acc   , other.m_cur_acc);
    swap(this->m_debt_bytes, other.m_debt_bytes);
    swap(this->m_valid_pos , other.m_valid_pos);
  }

  friend
  void
  swap(
      basic_streambuf &lhs,
      basic_streambuf &rhs)
  { lhs.swap(rhs); }


  [[nodiscard]] constexpr
  bool
  is_open() const
  noexcept
  { return this->m_ios != nullptr; }


  basic_streambuf *
  open(
      char             const *s,
      std::ios_base::openmode mode);

  template<
      typename Trts,
      typename Alloc>
  basic_streambuf *
  open(
      std::basic_string<char, Trts, Alloc> const &str,
      std::ios_base::openmode                     mode)
  { return this->open(str.c_str(), mode); }

  basic_streambuf *
  open(
      std::filesystem::path::value_type const *s,
      std::ios_base::openmode                  mode)
  requires
      (!std::same_as<std::filesystem::path::value_type, char>);

  basic_streambuf *
  open(
      std::filesystem::path const &p,
      std::ios_base::openmode      mode)
  { return this->open(p.c_str(), mode); }


  basic_streambuf *
  close();
};

using streambuf  = basic_streambuf<char>;
using wstreambuf = basic_streambuf<wchar_t>;

} // namespace sdl

#endif // SDLPP_IOSTREAM_HPP
