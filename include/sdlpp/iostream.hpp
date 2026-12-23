#ifndef SDLPP_IOSTREAM_HPP
#define SDLPP_IOSTREAM_HPP

#include <SDL3/SDL_iostream.h>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include "detail/owning_policy.hpp"
#include "data.hpp"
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

private:
  explicit
  ioerror(
      SDL_IOStatus status)
    : ioerror{static_cast<iostatus>(status)}
  { }

public:
  explicit
  ioerror(
      iostatus status)
    : m_status{status}
  { }

  explicit
  ioerror(
      SDL_IOStream *ios)
    : ioerror{SDL_GetIOStatus(ios)}
  { }


  [[nodiscard]] constexpr
  iostatus
  status() const
  noexcept
  { return this->m_status; }
};

class iorwerror
  : public ioerror
{
private:
  data::ubytes m_acc_bytes;

public:
  explicit
  iorwerror(
      iostatus     status,
      data::ubytes acc_bytes = {})
    : ioerror    {status}
    , m_acc_bytes{acc_bytes}
  { }

  explicit
  iorwerror(
      SDL_IOStream *ios,
      data::ubytes  acc_bytes = {})
    : ioerror    {ios}
    , m_acc_bytes{acc_bytes}
  { }


  [[nodiscard]] constexpr
  data::ubytes
  accessed_bytes() const
  noexcept
  { return this->m_acc_bytes; }
};


class iostream_interface;


namespace detail::surface // for friend declarations below
{
enum class basic_surface_policy : std::uint8_t;

template<
    owning_policy>
class basic_surface;

} // namespace detail::surface


class iostream
{
  template<
      detail::owning_policy>
  friend class detail::surface::basic_surface;

public:
  enum class whence
    : std::underlying_type_t<SDL_IOWhence>
  {
    set = SDL_IO_SEEK_SET,
    cur = SDL_IO_SEEK_CUR,
    end = SDL_IO_SEEK_END
  };

public:
  enum class openmode
    : unsigned char
  {
    in        = 1 << 0,
    out       = 1 << 1,
    app       = 1 << 2,
    trunc     = 1 << 3,
    binary    = 1 << 4,
    noreplace = 1 << 5
  };


  friend constexpr
  openmode
  operator|(
      openmode lhs,
      openmode rhs)
  noexcept
  { return static_cast<openmode>(std::to_underlying(lhs) | std::to_underlying(rhs)); }

  friend constexpr
  openmode
  operator&(
      openmode lhs,
      openmode rhs)
  noexcept
  { return static_cast<openmode>(std::to_underlying(lhs) & std::to_underlying(rhs)); }

  friend constexpr
  openmode
  operator^(
      openmode lhs,
      openmode rhs)
  noexcept
  { return static_cast<openmode>(std::to_underlying(lhs) ^ std::to_underlying(rhs)); }

  friend constexpr
  openmode
  operator~(
      openmode value)
  noexcept
  { return static_cast<openmode>(~std::to_underlying(value)); }

  friend constexpr
  openmode &
  operator|=(
      openmode &lhs,
      openmode  rhs)
  noexcept
  { return lhs = lhs | rhs; }

  friend constexpr
  openmode &
  operator&=(
      openmode &lhs,
      openmode  rhs)
  noexcept
  { return lhs = lhs & rhs; }

  friend constexpr
  openmode &
  operator^=(
      openmode &lhs,
      openmode  rhs)
  noexcept
  { return lhs = lhs ^ rhs; }

private:
  SDL_IOStream *m_ios;
  std::endian   m_endian;

private:
  [[nodiscard]] static constexpr
  char const *
  s_mode(
      openmode mode)
  {
    bool const bin{(mode & openmode::binary) == openmode::binary};
    switch (std::to_underlying(mode & ~openmode::binary))
    {
    case std::to_underlying(openmode::in):
      return bin ? "rb"   : "r";
    case std::to_underlying(openmode::out):
    case std::to_underlying(openmode::out | openmode::trunc):
      return bin ? "wb"   : "w";
    case std::to_underlying(openmode::app):
    case std::to_underlying(openmode::out | openmode::app):
      return bin ? "ab"   : "a";
    case std::to_underlying(openmode::in  | openmode::out):
      return bin ? "rb+"  : "r+";
    case std::to_underlying(openmode::in  | openmode::out       | openmode::trunc):
      return bin ? "wb+"  : "w+";
    case std::to_underlying(openmode::in  | openmode::app):
    case std::to_underlying(openmode::in  | openmode::out       | openmode::app):
      return bin ? "ab+"  : "a+";
    case std::to_underlying(openmode::out | openmode::noreplace):
    case std::to_underlying(openmode::out | openmode::trunc     | openmode::noreplace):
      return bin ? "wbx"  : "wx";
    case std::to_underlying(openmode::in  | openmode::out       | openmode::trunc     | openmode::noreplace):
      return bin ? "wb+x" : "w+x";
    default:
      throw std::invalid_argument{"invalid mode"};
    }
  }


  template<
      auto     LE,
      auto     BE,
      typename T>
  iostream &
  m_operator_read(
      T &value)
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    bool res;
    switch (this->m_endian)
    {
    case std::endian::little: res = LE(this->m_ios, std::addressof(value)); break;
    case std::endian::big   : res = BE(this->m_ios, std::addressof(value)); break;
    default:                  res = false;                                  break;
    }
    if (!res)
      throw ioerror{this->m_ios};

    return *this;
  }

  template<
      auto     LE,
      auto     BE,
      typename T>
  iostream &
  m_operator_write(
      T value)
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    bool res;
    switch (this->m_endian)
    {
    case std::endian::little: res = LE(this->m_ios, value); break;
    case std::endian::big   : res = BE(this->m_ios, value); break;
    default:                  res = false;                  break;
    }
    if (!res)
      throw ioerror{this->m_ios};

    return *this;
  }

public:
  explicit constexpr
  iostream(
      std::endian endian = std::endian::native)
    : m_ios   {nullptr}
    , m_endian{endian}
  {
    if (this->m_endian != std::endian::little
     && this->m_endian != std::endian::big)
      throw std::invalid_argument{"invalid endian value"};
  }

  iostream(
      iostream const &)
  = delete;

  iostream(
      iostream &&other)
  noexcept
    : iostream{}
  { this->swap(other); }


  ~iostream()
  noexcept
  {
    try
    { this->close(); }
    catch (...)
    { }
  }


  iostream &
  operator=(
      iostream const &)
  = delete;

  iostream &
  operator=(
      iostream &&other)
  {
    if (this == &other)
      return *this;

    this->close();
    this->swap(other);

    return *this;
  }


  constexpr
  void
  swap(
      iostream &other)
  noexcept
  {
    std::swap(this->m_ios   , other.m_ios);
    std::swap(this->m_endian, other.m_endian);
  }

  friend
  void
  swap(
      iostream &lhs,
      iostream &rhs)
  noexcept
  { lhs.swap(rhs); }


  [[nodiscard]] constexpr
  bool
  is_open() const
  noexcept
  { return this->m_ios != nullptr; }

  iostream &
  close()
  {
    if (!this->is_open())
      return *this;

    if (auto const ios{std::exchange(this->m_ios, nullptr)};
        !SDL_CloseIO(ios))
      throw error{};

    return *this;
  }

  iostream &
  open(
      iostream_interface &iface);

  iostream &
  open_file(
      char const *s,
      openmode    mode)
  {
    if (this->is_open())
      throw std::logic_error{"already-open stream"};

    auto const ios{SDL_IOFromFile(
        s,
        s_mode(mode))};
    if (!ios)
      throw error{};

    this->m_ios = ios;
    return *this;
  }

  template<
      typename Traits,
      typename Alloc>
  iostream &
  open_file(
      std::basic_string<char, Traits, Alloc> const &str,
      openmode                                      mode)
  { return this->open_file(str.c_str(), mode); }

  iostream &
  open_file(
      std::filesystem::path const &p,
      openmode                     mode)
  {
    auto const str{p.string<
        char8_t,
        std::char_traits<char8_t>,
        allocator       <char8_t>>()};

    return this->open_file(
        reinterpret_cast<char const *>(str.c_str()),
        mode);
  }

  iostream &
  open_bytes(
      std::span<std::byte const> bytes)
  {
    if (this->is_open())
      throw std::logic_error{"already-open stream"};

    auto const ios{SDL_IOFromConstMem(
        bytes.data(),
        bytes.size())};
    if (!ios)
      throw error{};

    this->m_ios = ios;
    return *this;
  }

  iostream &
  open_writable_bytes(
      std::span<std::byte> bytes)
  {
    if (this->is_open())
      throw std::logic_error{"already-open stream"};

    auto const ios{SDL_IOFromMem(
        bytes.data(),
        bytes.size())};
    if (!ios)
      throw error{};

    this->m_ios = ios;
    return *this;
  }

  iostream &
  open_new_bytes()
  {
    if (this->is_open())
      throw std::logic_error{"already-open stream"};

    auto const ios{SDL_IOFromDynamicMem()};
    if (!ios)
      throw error{};

    this->m_ios = ios;
    return *this;
  }


  [[nodiscard]] constexpr
  std::endian
  endian() const
  noexcept
  { return this->m_endian; }

  constexpr
  iostream &
  endian(
      std::endian endian)
  {
    if (endian != std::endian::little && endian != std::endian::big)
      throw std::invalid_argument{"invalid endian value"};

    this->m_endian = endian;
    return *this;
  }

  [[nodiscard]]
  iostatus
  status() const
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    return static_cast<iostatus>(SDL_GetIOStatus(this->m_ios));
  }


  [[nodiscard]]
  data::ubytes
  size()
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    auto const sz{SDL_GetIOSize(this->m_ios)};
    if (sz < 0)
      throw error{};

    return data::ubytes{sz};
  }

  data::ubytes
  seek(
      data::bytes bytes,
      whence      wh)
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    auto const res{SDL_SeekIO(
        this->m_ios,
        bytes.count(),
        static_cast<SDL_IOWhence>(wh))};
    if (res == -1)
      throw error{};

    return data::ubytes{res};
  }

  [[nodiscard]]
  data::ubytes
  tell() const
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    auto const res{SDL_TellIO(this->m_ios)};
    if (res == -1)
      throw error{};

    return data::ubytes{res};
  }

  iostream &
  flush()
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    if (!SDL_FlushIO(this->m_ios))
      throw ioerror{this->m_ios};

    return *this;
  }


  data::ubytes
  readsome(
      std::span<std::byte> bytes)
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    return data::ubytes{SDL_ReadIO(
        this->m_ios,
        bytes.data(),
        bytes.size())};
  }

  iostream &
  read(
      std::span<std::byte> bytes)
  {
    if (auto const read{this->readsome(bytes)};
        read != data::ubytes{bytes.size()})
      throw iorwerror{this->m_ios, read};

    return *this;
  }

  template<
      typename T>
  iostream &
  operator>>(
      T &)
  = delete;

  iostream &
  operator>>(
      std::endian endian)
  { return this->endian(endian); }

  iostream &
  operator>>(
      std::int8_t  &value)
  { return this->m_operator_read<SDL_ReadS8, SDL_ReadS8>(value); }

  iostream &
  operator>>(
      std::uint8_t &value)
  { return this->m_operator_read<SDL_ReadU8, SDL_ReadU8>(value); }

  iostream &
  operator>>(
      std::int16_t  &value)
  { return this->m_operator_read<SDL_ReadS16LE, SDL_ReadS16BE>(value); }

  iostream &
  operator>>(
      std::uint16_t &value)
  { return this->m_operator_read<SDL_ReadU16LE, SDL_ReadU16BE>(value); }

  iostream &
  operator>>(
      std::int32_t  &value)
  { return this->m_operator_read<SDL_ReadS32LE, SDL_ReadS32BE>(value); }

  iostream &
  operator>>(
      std::uint32_t &value)
  { return this->m_operator_read<SDL_ReadU32LE, SDL_ReadU32BE>(value); }

  iostream &
  operator>>(
      std::int64_t  &value)
  { return this->m_operator_read<SDL_ReadS64LE, SDL_ReadS64BE>(value); }

  iostream &
  operator>>(
      std::uint64_t &value)
  { return this->m_operator_read<SDL_ReadU64LE, SDL_ReadU64BE>(value); }


  data::ubytes
  writesome(
      std::span<std::byte const> bytes)
  {
    if (!this->is_open())
      throw std::logic_error{"closed stream"};

    return data::ubytes{SDL_WriteIO(
        this->m_ios,
        bytes.data(),
        bytes.size())};
  }

  iostream &
  write(
      std::span<std::byte const> bytes)
  {
    if (auto const wrote{this->writesome(bytes)};
        wrote != data::ubytes{bytes.size()})
      throw iorwerror{this->m_ios, wrote};

    return *this;
  }

  template<
      typename T>
  iostream &
  operator<<(
      T)
  = delete;

  iostream &
  operator<<(
      std::endian endian)
  { return this->endian(endian); }

  iostream &
  operator<<(
      std::int8_t  value)
  { return this->m_operator_write<SDL_WriteS8, SDL_WriteS8>(value); }

  iostream &
  operator<<(
      std::uint8_t value)
  { return this->m_operator_write<SDL_WriteU8, SDL_WriteU8>(value); }

  iostream &
  operator<<(
      std::int16_t  value)
  { return this->m_operator_write<SDL_WriteS16LE, SDL_WriteS16BE>(value); }

  iostream &
  operator<<(
      std::uint16_t value)
  { return this->m_operator_write<SDL_WriteU16LE, SDL_WriteU16BE>(value); }

  iostream &
  operator<<(
      std::int32_t  value)
  { return this->m_operator_write<SDL_WriteS32LE, SDL_WriteS32BE>(value); }

  iostream &
  operator<<(
      std::uint32_t value)
  { return this->m_operator_write<SDL_WriteU32LE, SDL_WriteU32BE>(value); }

  iostream &
  operator<<(
      std::int64_t  value)
  { return this->m_operator_write<SDL_WriteS64LE, SDL_WriteS64BE>(value); }

  iostream &
  operator<<(
      std::uint64_t value)
  { return this->m_operator_write<SDL_WriteU64LE, SDL_WriteU64BE>(value); }

public:
  [[nodiscard]] static
  iostream
  from(
      iostream_interface &iface)
  {
    iostream ios{};

    ios.open(iface);
    return ios;
  }

  [[nodiscard]] static
  iostream
  from_file(
      char const *s,
      openmode    mode)
  {
    iostream ios{};

    ios.open_file(s, mode);
    return ios;
  }

  template<
      typename Traits,
      typename Alloc>
  [[nodiscard]] static
  iostream
  from_file(
      std::basic_string<char, Traits, Alloc> const &str,
      openmode                                      mode)
  {
    iostream ios{};

    ios.open_file(str, mode);
    return ios;
  }

  [[nodiscard]] static
  iostream
  from_file(
      std::filesystem::path const &p,
      openmode                     mode)
  {
    iostream ios{};

    ios.open_file(p, mode);
    return ios;
  }

  [[nodiscard]] static
  iostream
  from_bytes(
      std::span<std::byte const> bytes)
  {
    iostream ios{};

    ios.open_bytes(bytes);
    return ios;
  }

  [[nodiscard]] static
  iostream
  from_writable_bytes(
      std::span<std::byte> bytes)
  {
    iostream ios{};

    ios.open_writable_bytes(bytes);
    return ios;
  }

  [[nodiscard]] static
  iostream
  from_new_bytes()
  {
    iostream ios{};

    ios.open_new_bytes();
    return ios;
  }
};


class iostream_interface
{
  friend iostream;

private:
  static
  Sint64 SDLCALL
  m_size(
      void *userdata)
  noexcept
  {
    auto const res{static_cast<iostream_interface *>(userdata)
      ->size ()
       .count()};
    if (!std::in_range<Sint64>(res))
    {
      SDL_SetError("out-of-range stream");
      return -1;
    }

    try
    { return static_cast<Sint64>(res); }
    catch (error const &e)
    {
      SDL_SetError("%s", e.what());
      return -1;
    }
    catch (...)
    { std::terminate(); }
  }

  static
  Sint64 SDLCALL
  m_seek(
      void        *userdata,
      Sint64       offset,
      SDL_IOWhence whence)
  noexcept
  {
    auto const res{static_cast<iostream_interface *>(userdata)
      ->seek(
            data::bytes{offset},
            static_cast<iostream::whence>(whence))
       .count()};
    if (!std::in_range<Sint64>(res))
    {
      SDL_SetError("out-of-range stream");
      return -1;
    }

    try
    { return static_cast<Sint64>(res); }
    catch (error const &e)
    {
      SDL_SetError("%s", e.what());
      return -1;
    }
    catch (...)
    { std::terminate(); }
  }

  static
  size_t SDLCALL
  m_read(
      void         *userdata,
      void         *ptr,
      size_t        size,
      SDL_IOStatus *status)
  noexcept
  {
    auto &self{*static_cast<iostream_interface *>(userdata)};

    try
    {
      return self.readsome(
          std::span{
              static_cast<std::byte *>(ptr),
              size})
         .count();
    }
    catch (iorwerror const &e)
    {
      *status = static_cast<SDL_IOStatus>(e.status());

      SDL_SetError("%s", e.what());
      return e.accessed_bytes().count();
    }
    catch (ioerror const &e)
    {
      *status = static_cast<SDL_IOStatus>(e.status());

      SDL_SetError("%s", e.what());
      return 0;
    }
    catch (error const &e)
    {
      *status = SDL_IO_STATUS_ERROR;

      SDL_SetError("%s", e.what());
      return 0;
    }
    catch (...)
    { std::terminate(); }
  }

  static
  std::size_t SDLCALL
  m_write(
      void         *userdata,
      void const   *ptr,
      size_t        size,
      SDL_IOStatus *status)
  noexcept
  {
    auto &self{*static_cast<iostream_interface *>(userdata)};

    try
    {
      return self.writesome(
          std::span{
              static_cast<std::byte const *>(ptr),
              size})
         .count();
    }
    catch (iorwerror const &e)
    {
      *status = static_cast<SDL_IOStatus>(e.status());

      SDL_SetError("%s", e.what());
      return e.accessed_bytes().count();
    }
    catch (ioerror const &e)
    {
      *status = static_cast<SDL_IOStatus>(e.status());

      SDL_SetError("%s", e.what());
      return 0;
    }
    catch (error const &e)
    {
      *status = SDL_IO_STATUS_ERROR;

      SDL_SetError("%s", e.what());
      return 0;
    }
    catch (...)
    { std::terminate(); }
  }

  static
  bool SDLCALL
  m_flush(
      void         *userdata,
      SDL_IOStatus *status)
  noexcept
  {
    auto &self{*static_cast<iostream_interface *>(userdata)};

    try
    {
      self.flush();
      return true;
    }
    catch (ioerror const &e)
    {
      *status = static_cast<SDL_IOStatus>(e.status());

      SDL_SetError("%s", e.what());
      return false;
    }
    catch (error const &e)
    {
      *status = SDL_IO_STATUS_ERROR;

      SDL_SetError("%s", e.what());
      return false;
    }
    catch (...)
    { std::terminate(); }
  }

  static
  bool SDLCALL
  m_close(
      void *userdata)
  noexcept
  {
    auto &self{*static_cast<iostream_interface *>(userdata)};

    try
    {
      self.close();
      return true;
    }
    catch (error const &e)
    {
      SDL_SetError("%s", e.what());
      return false;
    }
    catch (...)
    { std::terminate(); }
  }

public:
  virtual
  ~iostream_interface()
  = default;


  virtual
  data::ubytes
  size()
  {
    data::ubytes const pos{this->seek(data::bytes{0}, iostream::whence::cur)};
    data::ubytes       sz;

    if (!std::in_range<data::bytes::rep>(pos.count()))
      throw std::out_of_range{"out-of-range stream"};

    try
    { sz = this->seek(data::bytes{0}, iostream::whence::end); }
    catch (...)
    { this->seek(pos, iostream::whence::set); throw; }

    this->seek(pos, iostream::whence::set);

    return sz;
  }

  virtual
  data::ubytes
  seek(
      data::bytes,
      iostream::whence)
  {
    SDL_SetError("cannot seek within stream");
    throw error{};
  }

  virtual
  data::ubytes
  readsome(
      std::span<std::byte>)
  {
    SDL_SetError("cannot read from stream");
    throw iorwerror{iostatus::writeonly};
  }

  virtual
  data::ubytes
  writesome(
      std::span<std::byte const>)
  {
    SDL_SetError("cannot write to stream");
    throw iorwerror{iostatus::readonly};
  }

  virtual
  void
  flush()
  { }

  virtual
  void
  close()
  { this->flush(); }
};


inline
iostream &
iostream::open(
    iostream_interface &iface)
{
  if (this->is_open())
    throw std::logic_error{"already-open stream"};

  SDL_IOStreamInterface obj;

  SDL_INIT_INTERFACE(&obj);
  obj.size  = iostream_interface::m_size;
  obj.seek  = iostream_interface::m_seek;
  obj.read  = iostream_interface::m_read;
  obj.write = iostream_interface::m_write;
  obj.flush = iostream_interface::m_flush;
  obj.close = iostream_interface::m_close;

  auto const ios{SDL_OpenIO(&obj, std::addressof(iface))};
  if (!ios)
    throw error{};

  this->m_ios = ios;
  return *this;
}

} // namespace sdl

#endif // SDLPP_IOSTREAM_HPP
