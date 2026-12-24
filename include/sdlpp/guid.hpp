#ifndef SDLPP_GUID_HPP
#define SDLPP_GUID_HPP

#include <SDL3/SDL_guid.h>
#include <algorithm>
#include <array>
#include <concepts>
#include <cstdint>
#include <cstddef>
#include <format>
#include <functional>
#include <stdexcept>
#include <string_view>
#include "std/string.hpp"

namespace sdl
{
class guid
{
public:
  static guid const nil;

private:
  SDL_GUID m_id;

private:
  explicit constexpr
  guid(
      SDL_GUID id)
  noexcept
    : m_id{id}
  { }

public:
  constexpr
  guid()
  noexcept
    : m_id{}
  { }


  friend constexpr
  bool
  operator==(
      guid const &lhs,
      guid const &rhs)
  noexcept
  { return std::ranges::equal(lhs.m_id.data, rhs.m_id.data); }

  friend constexpr
  auto
  operator<=>(
      guid const &lhs,
      guid const &rhs)
  noexcept
  {
    return std::lexicographical_compare_three_way(
        lhs.cbegin(), lhs.cend(),
        rhs.cbegin(), rhs.cend());
  }


  explicit constexpr
  operator SDL_GUID() const
  noexcept
  { return this->m_id; }


  [[nodiscard]] static constexpr
  std::size_t
  size()
  noexcept
  { return sizeof(SDL_GUID::data); }

  [[nodiscard]] constexpr
  std::uint8_t *
  data()
  noexcept
  { return std::data(this->m_id.data); }

  [[nodiscard]] constexpr
  std::uint8_t const *
  data() const
  noexcept
  { return std::data(this->m_id.data); }

  [[nodiscard]] constexpr
  std::uint8_t *
  begin()
  noexcept
  { return std::begin(this->m_id.data); }

  [[nodiscard]] constexpr
  std::uint8_t const *
  begin() const
  noexcept
  { return std::begin(this->m_id.data); }

  [[nodiscard]] constexpr
  std::uint8_t const *
  cbegin() const
  noexcept
  { return this->begin(); }

  [[nodiscard]] constexpr
  std::uint8_t *
  end()
  noexcept
  { return std::end(this->m_id.data); }

  [[nodiscard]] constexpr
  std::uint8_t const *
  end() const
  noexcept
  { return std::end(this->m_id.data); }

  [[nodiscard]] constexpr
  std::uint8_t const *
  cend() const
  noexcept
  { return this->end(); }


  [[nodiscard]]
  sdl::string
  to_string() const
  {
    constexpr std::size_t guid_sz{2 * guid::size()};

    sdl::string res;

    res.resize(guid_sz);
    SDL_GUIDToString(this->m_id, res.data(), guid_sz + 1);

    return res;
  }

public:
  [[nodiscard]] static
  guid
  from_string(
      std::string_view str)
  {
    constexpr std::size_t guid_sz{2 * guid::size()};

    if (str.size() != guid_sz)
      throw std::invalid_argument{"invalid string size"};
    if (str.find_first_not_of("0123456789abcdefABCDEF") != std::string_view::npos)
      throw std::invalid_argument{"invalid hexadecimal value"};

    std::array<char, guid_sz + 1> buf;
    std::string_view        const sub{str.substr(0, guid_sz)};

    std::ranges::copy(sub, buf.begin());
    buf.back() = '\0';

    return guid{SDL_StringToGUID(buf.data())};
  }
};

inline constexpr
guid
guid::nil{};

} // namespace sdl


template<>
struct std::hash<sdl::guid>
{
public:
  [[nodiscard]]
  std::size_t
  operator()(
      sdl::guid const &val) const
  noexcept
  {
    return std::hash<std::string_view>{}(std::string_view{
        reinterpret_cast<char const *>(val.data()),
        sizeof(SDL_GUID::data)});
  }
};

template<
    typename CharT>
struct std::formatter<
    sdl::guid,
    CharT>
  : std::formatter<std::basic_string_view<CharT>, CharT>
{
private:
  using base_type
  = std::formatter<std::basic_string_view<CharT>, CharT>;

public:
  template<
      typename FormatCtx>
  auto
  format(
      sdl::guid const &val,
      FormatCtx       &ctx) const
  {
    constexpr auto digits{[]
        {
          if constexpr (std::same_as<CharT, char>)
          { return  "0123456789abcdef"; }
          else
          { return L"0123456789abcdef"; }
        }()};

    std::array<CharT, 2 * sdl::guid::size()> buf;
    auto                                     out{buf.begin()};

    for (auto const d : val)
    {
      *out++ = digits[d >> 4];
      *out++ = digits[d &  0x0F];
    }

    return base_type::format({buf.data(), buf.size()}, ctx);
  }
};

#endif // SDLPP_GUID_HPP