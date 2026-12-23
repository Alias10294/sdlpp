#ifndef SDLPP_SURFACE_HPP
#define SDLPP_SURFACE_HPP

#include <SDL3/SDL_surface.h>
#include <array>
#include <charconv>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include "detail/owning_policy.hpp"
#include "blendmode.hpp"
#include "error.hpp"
#include "iostream.hpp"
#include "pixels.hpp"
#include "memory.hpp"
#include "rect.hpp"

namespace sdl
{
namespace detail::surface
{
enum class flip_mode
  : std::underlying_type_t<SDL_FlipMode>
{
  none       = SDL_FLIP_NONE,
  horizontal = SDL_FLIP_HORIZONTAL,
  vertical   = SDL_FLIP_VERTICAL
};

constexpr
flip_mode
operator|(
    flip_mode lhs,
    flip_mode rhs)
noexcept
{ return static_cast<flip_mode>(std::to_underlying(lhs) | std::to_underlying(rhs)); }


enum class scale_mode
  : std::underlying_type_t<SDL_ScaleMode>
{
  nearest   = SDL_SCALEMODE_NEAREST,
  linear    = SDL_SCALEMODE_LINEAR,
  pixel_art = SDL_SCALEMODE_PIXELART
};


template<
    owning_policy Policy>
class basic_surface;

} // namespace detail::surface

using surface
= detail::surface::basic_surface<detail::owning_policy::owner>;

template<
    typename Surface = surface>
requires
    std::same_as<Surface, surface>
 || std::same_as<Surface, surface const>
using surface_ref
= std::conditional_t<
    std::is_const_v<Surface>,
    detail::surface::basic_surface<detail::owning_policy::const_reference>,
    detail::surface::basic_surface<detail::owning_policy::reference>>;


namespace detail::surface
{
template<
    owning_policy Policy>
class basic_properties;

} // namespace detail::surface

using surface_properties
= detail::surface::basic_properties<detail::owning_policy::owner>;

template<
    typename Surface = surface>
requires
    std::same_as<Surface, surface>
 || std::same_as<Surface, surface const>
using surface_properties_ref
= std::conditional_t<
    std::is_const_v<Surface>,
    detail::surface::basic_properties<detail::owning_policy::const_reference>,
    detail::surface::basic_properties<detail::owning_policy::reference>>;


class tone_mapping
{
  template<
      detail::owning_policy>
  friend class detail::surface::basic_properties;

private:
  enum class mode
    : std::uint8_t
  { none, chrome, scale };


  static constexpr
  std::size_t
  s_char_buffer_size{128};

public:
  static tone_mapping const none;
  static tone_mapping const chrome;

private:
  mode  m_mode;
  float m_factor;

private:
  constexpr
  tone_mapping(
      mode preset)
  noexcept
    : m_mode  {preset}
    , m_factor{0.f}
  { }

private:
  [[nodiscard]] static
  tone_mapping
  s_from_string(
      char const *val)
  {
    if (SDL_strcasecmp(val, "none"  ) == 0)
      return none;

    if (SDL_strcasecmp(val, "chrome") == 0)
      return chrome;

    std::string_view str{val};

    if (!str.starts_with("*="))
      throw std::domain_error{"invalid tone mapping operator"};

    str.remove_prefix(2);

    float      factor{};
    auto const res   {std::from_chars(
        str.data(),
        str.data() + str.size(),
        factor)};

    if (res.ec  != std::errc{}
     || res.ptr != str.data() + str.size())
      throw std::domain_error{"invalid tone mapping factor"};

    return tone_mapping{factor};
  }

  [[nodiscard]]
  char const *
  m_transfer_str(
      std::span<char, s_char_buffer_size> buf) const
  {
    switch (this->m_mode)
    {
    case mode::none:
      return "none";

    case mode::chrome:
      return "chrome";

    case mode::scale:
    {
      buf[0] = '*';
      buf[1] = '=';

      auto const res{std::to_chars(
          buf.data() + 2,
          buf.data() + buf.size() - 1,
          this->m_factor,
          std::chars_format::fixed)};

      if (res.ec != std::errc{})
        throw std::length_error{"too-long factor"};

      *res.ptr = '\0';
      return buf.data();
    }
    default:
      std::unreachable();
    }
  }

public:
  constexpr
  tone_mapping()
  noexcept
    : tone_mapping{mode::none}
  { }

  constexpr
  tone_mapping(
      float factor)
    : m_mode  {mode::scale}
    , m_factor{factor}
  {
    if (!std::isfinite(factor) || factor < 0.f)
      throw std::domain_error{"invalid tone mapping factor"};
  }


  [[nodiscard]] constexpr
  std::optional<float>
  factor() const
  noexcept
  {
    if (this->m_mode != mode::scale)
      return std::nullopt;

    return this->m_factor;
  }


  friend constexpr
  bool
  operator==(
      tone_mapping const &,
      tone_mapping const &)
  noexcept
  = default;
};

inline constexpr tone_mapping tone_mapping::none  {mode::none};
inline constexpr tone_mapping tone_mapping::chrome{mode::chrome};


namespace detail::surface
{
template<
    owning_policy Policy>
class basic_properties
{
  friend class basic_properties<owning_policy::owner>;
  friend class basic_properties<owning_policy::reference>;
  friend class basic_properties<owning_policy::const_reference>;

  template<
      owning_policy>
  friend class detail::surface::basic_surface;

private:
  static constexpr
  bool
  s_is_owner{
    Policy == owning_policy::owner};

  static constexpr
  bool
  s_not_const{
      Policy == owning_policy::owner
   || Policy == owning_policy::reference};

private:
  SDL_PropertiesID m_gid;

private:
  basic_properties(
      SDL_PropertiesID gid)
  noexcept
    : m_gid{gid}
  { }

public:
  basic_properties()
  requires
      s_is_owner
    : m_gid{SDL_CreateProperties()}
  {
    if (!this->m_gid)
      throw error{};
  }

  constexpr
  basic_properties(
      basic_properties const &)
  requires
      (!s_is_owner)
  = default;

  constexpr
  basic_properties(
      basic_properties &&other)
  noexcept
  requires
      s_is_owner
    : m_gid{std::exchange(other.m_gid, 0)}
  { }

  constexpr
  basic_properties(
      basic_properties &&)
  noexcept
  requires
      (!s_is_owner)
  = default;

  ~basic_properties()
  noexcept
  requires
      s_is_owner
  { SDL_DestroyProperties(this->m_gid); }

  ~basic_properties()
  noexcept
  requires
      (!s_is_owner)
  = default;


  constexpr
  basic_properties &
  operator=(
      basic_properties const &)
  requires
      (!s_is_owner)
  = default;

  constexpr
  basic_properties &
  operator=(
      basic_properties &&other)
  noexcept
  requires
      s_is_owner
  {
    if (this == std::addressof(other))
      return *this;

    SDL_DestroyProperties(this->m_gid);

    this->m_gid = std::exchange(other.m_gid, 0);
    return *this;
  }

  basic_properties &
  operator=(
      basic_properties &&)
  requires
      (!s_is_owner)
  = default;

  constexpr
  void
  swap(
      basic_properties &other)
  noexcept
  { std::swap(this->m_gid, other.m_gid); }

  friend constexpr
  void
  swap(
      basic_properties &lhs,
      basic_properties &rhs)
  noexcept
  { lhs.swap(rhs); }


  explicit constexpr
  operator SDL_PropertiesID() const
  noexcept
  { return this->m_gid; }


  [[nodiscard]] constexpr
  basic_properties<owning_policy::reference>
  ref() &
  noexcept
  requires
      s_not_const
  { return this->m_gid; }

  [[nodiscard]] constexpr
  basic_properties<owning_policy::const_reference>
  ref() const &
  noexcept
  { return this->m_gid; }

  decltype(auto)
  ref() const &&
  = delete;

  [[nodiscard]] constexpr
  basic_properties<owning_policy::const_reference>
  cref() const &
  noexcept
  { return this->ref(); }

  decltype(auto)
  cref() const &&
  = delete;


  [[nodiscard]]
  std::optional<float>
  sdr_white_point() const
  noexcept
  {
    if (SDL_GetPropertyType(this->m_gid, SDL_PROP_SURFACE_SDR_WHITE_POINT_FLOAT) != SDL_PROPERTY_TYPE_FLOAT)
      return std::nullopt;

    return SDL_GetFloatProperty(
        this->m_gid,
        SDL_PROP_SURFACE_SDR_WHITE_POINT_FLOAT,
        0.f);
  }

  basic_properties &
  sdr_white_point(
      float val)
  requires
      s_not_const
  {
    if (!SDL_SetFloatProperty(this->m_gid, SDL_PROP_SURFACE_SDR_WHITE_POINT_FLOAT, val))
      throw error{};

    return *this;
  }

  basic_properties &
  sdr_white_point(
      std::nullopt_t)
  requires
      s_not_const
  {
    if (!SDL_ClearProperty(this->m_gid, SDL_PROP_SURFACE_SDR_WHITE_POINT_FLOAT))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  std::optional<float>
  hdr_headroom() const
  noexcept
  {
    if (SDL_GetPropertyType(this->m_gid, SDL_PROP_SURFACE_HDR_HEADROOM_FLOAT) != SDL_PROPERTY_TYPE_FLOAT)
      return std::nullopt;

    return SDL_GetFloatProperty(
        this->m_gid,
        SDL_PROP_SURFACE_HDR_HEADROOM_FLOAT, 0.f);
  }

  basic_properties &
  hdr_headroom(
      float val)
  requires
      s_not_const
  {
    if (!SDL_SetFloatProperty(this->m_gid, SDL_PROP_SURFACE_HDR_HEADROOM_FLOAT, val))
      throw error{};

    return *this;
  }

  basic_properties &
  hdr_headroom(
      std::nullopt_t)
  requires
      s_not_const
  {
    if (!SDL_ClearProperty(this->m_gid, SDL_PROP_SURFACE_HDR_HEADROOM_FLOAT))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  std::optional<tone_mapping>
  tonemap_operator() const
  {
    auto const res{SDL_GetStringProperty(
        this->m_gid,
        SDL_PROP_SURFACE_TONEMAP_OPERATOR_STRING,
        nullptr)};

    if (!res)
      return std::nullopt;

    return tone_mapping::s_from_string(res);
  }


  basic_properties &
  tonemap_operator(
      tone_mapping val)
  requires
      s_not_const
  {
    using buffer_type
    = std::array<char, tone_mapping::s_char_buffer_size>;

    buffer_type buf;

    if (!SDL_SetStringProperty(
        this->m_gid,
        SDL_PROP_SURFACE_TONEMAP_OPERATOR_STRING,
        val.m_transfer_str(buf)))
      throw error{};

    return *this;
  }


  basic_properties &
  tonemap_operator(
      std::nullopt_t)
  requires
      s_not_const
  {
    if (!SDL_ClearProperty(
        this->m_gid,
        SDL_PROP_SURFACE_TONEMAP_OPERATOR_STRING))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  std::optional<std::int64_t>
  hotspot_x() const
  noexcept
  {
    if (SDL_GetPropertyType(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_X_NUMBER) != SDL_PROPERTY_TYPE_NUMBER)
      return std::nullopt;

    return SDL_GetNumberProperty(
        this->m_gid,
        SDL_PROP_SURFACE_HOTSPOT_X_NUMBER, 0);
  }

  basic_properties &
  hotspot_x(
      std::int64_t val)
  requires
      s_not_const
  {
    if (!SDL_SetNumberProperty(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_X_NUMBER, val))
      throw error{};

    return *this;
  }

  basic_properties &
  hotspot_x(
      std::nullopt_t)
  requires
      s_not_const
  {
    if (!SDL_ClearProperty(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_X_NUMBER))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  std::optional<std::int64_t>
  hotspot_y() const
  noexcept
  {
    if (SDL_GetPropertyType(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_Y_NUMBER) != SDL_PROPERTY_TYPE_NUMBER)
      return std::nullopt;

    return SDL_GetNumberProperty(
        this->m_gid,
        SDL_PROP_SURFACE_HOTSPOT_Y_NUMBER, 0);
  }

  basic_properties &
  hotspot_y(
      std::int64_t val)
  requires
      s_not_const
  {
    if (!SDL_SetNumberProperty(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_Y_NUMBER, val))
      throw error{};

    return *this;
  }

  basic_properties &
  hotspot_y(
      std::nullopt_t)
  requires
      s_not_const
  {
    if (!SDL_ClearProperty(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_Y_NUMBER))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  std::optional<sdl::point>
  hotspot() const
  {
    if (SDL_GetPropertyType(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_X_NUMBER) != SDL_PROPERTY_TYPE_NUMBER)
      return std::nullopt;
    if (SDL_GetPropertyType(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_Y_NUMBER) != SDL_PROPERTY_TYPE_NUMBER)
      return std::nullopt;

    auto const x{SDL_GetNumberProperty(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_X_NUMBER, 0)};
    if (!std::in_range<sdl::point::value_type>(x)) [[unlikely]] // hotspot point does not usually go beyond the thousands lol
      throw std::overflow_error{"hotspot x too large"};

    auto const y{SDL_GetNumberProperty(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_Y_NUMBER, 0)};
    if (!std::in_range<sdl::point::value_type>(y)) [[unlikely]] // hotspot point does not usually go beyond the thousands lol
      throw std::overflow_error{"hotspot y too large"};

    return sdl::point{
        static_cast<sdl::point::value_type>(x),
        static_cast<sdl::point::value_type>(y)};
  }

  basic_properties &
  hotspot(
      sdl::point val)
  requires
      s_not_const
  {
    this->hotspot_x(val.x);
    this->hotspot_y(val.y);
    return *this;
  }

  basic_properties &
  hotspot(
      std::nullopt_t)
  requires
      s_not_const
  {
    this->hotspot_x(std::nullopt);
    this->hotspot_y(std::nullopt);
    return *this;
  }

  [[nodiscard]]
  std::optional<float>
  rotation() const
  noexcept
  {
    if (SDL_GetPropertyType(this->m_gid, SDL_PROP_SURFACE_ROTATION_FLOAT) != SDL_PROPERTY_TYPE_FLOAT)
      return std::nullopt;

    return SDL_GetFloatProperty(
        this->m_gid,
        SDL_PROP_SURFACE_ROTATION_FLOAT, 0.f);
  }

  basic_properties &
  rotation(
      float val)
  requires
      s_not_const
  {
    if (!SDL_SetFloatProperty(this->m_gid, SDL_PROP_SURFACE_ROTATION_FLOAT, val))
      throw error{};

    return *this;
  }

  basic_properties &
  rotation(
      std::nullopt_t)
  requires
      s_not_const
  {
    if (!SDL_ClearProperty(this->m_gid, SDL_PROP_SURFACE_ROTATION_FLOAT))
      throw error{};

    return *this;
  }
};


template<
    typename Surface>
requires
    std::same_as<Surface, sdl::surface>
 || std::same_as<Surface, sdl::surface const>
class alt_view;


[[nodiscard]] inline
std::size_t
s_calc_pixels_size(
    SDL_PixelFormat fmt,
    int             h,
    int             pitch)
{
  auto const mul
  = [](
          std::size_t a,
          std::size_t b)
  {
    std::size_t res;
    if (!SDL_size_mul_check_overflow(a, b, &res))
      throw std::overflow_error{"surface size overflow"};

    return res;
  };
  auto const add
  = [](
          std::size_t a,
          std::size_t b)
  {
    std::size_t res;
    if (!SDL_size_add_check_overflow(a, b, &res))
      throw std::overflow_error{"surface size overflow"};

    return res;
  };

  if (!SDL_ISPIXELFORMAT_FOURCC(fmt))
    return mul(pitch, h);

  switch (static_cast<pixel_format::value>(fmt))
  { using enum pixel_format::value;
  case mjpg:
    return pitch;
  case yuy2:
  case uyvy:
  case yvyu:
    return mul(pitch, h);
  case iyuv:
  case yv12:
  case nv12:
  case nv21:
    {
      auto const cp{pitch / 2 + pitch % 2};
      auto const ch{h     / 2 + h     % 2};

      return add(
          mul(pitch, h),
          mul(2    , mul(cp, ch)));
    }
  default:
    throw std::domain_error{"unsupported pixel format"};
  }
}

template<
    typename Surface>
requires
    std::same_as<Surface, sdl::surface>
 || std::same_as<Surface, sdl::surface const>
class px_view
  : public std::ranges::view_interface<px_view<Surface>>
{
  template<
      owning_policy>
  friend class detail::surface::basic_surface;

  using surface_type
  = Surface;

private:
  static constexpr
  bool
  s_not_const{!std::is_const_v<surface_type>};

private:
  SDL_Surface *m_ptr;
  std::size_t  m_size;
  bool         m_locked;

private:
  void
  m_unlock()
  noexcept
  {
    if (this->m_locked)
      SDL_UnlockSurface(this->m_ptr);
  }


  px_view(
      SDL_Surface *ptr)
    : m_ptr   {ptr}
    , m_size  {0}
    , m_locked{false}
  {
    if (SDL_MUSTLOCK(ptr))
    {
      if (!SDL_LockSurface(ptr))
        throw error{};

      this->m_locked = true;
    }

    try
    {
      if (ptr->pixels)
        this->m_size = s_calc_pixels_size(ptr->format, ptr->h, ptr->pitch);
    }
    catch (...)
    { this->m_unlock(); throw; }
  }

public:
  px_view(
      px_view const &)
  = delete;

  constexpr
  px_view(
      px_view &&other)
  noexcept
    : m_ptr   {std::exchange(other.m_ptr   , nullptr)}
    , m_size  {std::exchange(other.m_size  , 0)}
    , m_locked{std::exchange(other.m_locked, false)}
  { }

  ~px_view()
  noexcept
  { this->m_unlock(); }

  px_view &
  operator=(
      px_view const &)
  = delete;

  px_view &
  operator=(
      px_view &&other)
  noexcept
  {
    if (this == &other)
      return *this;

    this->m_unlock();

    this->m_ptr    = std::exchange(other.m_ptr   , nullptr);
    this->m_size   = std::exchange(other.m_size  , 0);
    this->m_locked = std::exchange(other.m_locked, false);
    return *this;
  }


  [[nodiscard]] constexpr
  std::size_t
  size() const
  noexcept
  { return this->m_size; }

  [[nodiscard]] constexpr
  std::byte *
  begin()
  noexcept
  requires
      s_not_const
  { return this->m_ptr ? static_cast<std::byte       *>(this->m_ptr->pixels) : nullptr; }

  [[nodiscard]] constexpr
  std::byte const *
  begin() const
  noexcept
  { return this->m_ptr ? static_cast<std::byte const *>(this->m_ptr->pixels) : nullptr; }

  [[nodiscard]] constexpr
  std::byte const *
  cbegin() const
  noexcept
  { return this->begin(); }

  [[nodiscard]] constexpr
  std::byte *
  end()
  noexcept
  requires
      s_not_const
  { return this->begin() + this->m_size; }

  [[nodiscard]] constexpr
  std::byte const *
  end() const
  noexcept
  { return this->begin() + this->m_size; }

  [[nodiscard]] constexpr
  std::byte const *
  cend() const
  noexcept
  { return this->end(); }


  [[nodiscard]] constexpr std::size_t       get_width       () const noexcept { return this->m_ptr->w; }
  [[nodiscard]] constexpr std::size_t       get_height      () const noexcept { return this->m_ptr->h; }
  [[nodiscard]] constexpr sdl::pixel_format get_pixel_format() const noexcept { return static_cast<sdl::pixel_format::value>(this->m_ptr->format); }
  [[nodiscard]] constexpr std::size_t       get_pitch       () const noexcept { return this->m_ptr->pitch; }
};

} // namespace detail::surface


namespace detail::surface
{
template<
    owning_policy Policy>
class basic_surface
{
  friend basic_surface<owning_policy::owner>;
  friend basic_surface<owning_policy::reference>;
  friend basic_surface<owning_policy::const_reference>;

  template<
      typename Surface>
  requires
      std::same_as<Surface, sdl::surface>
   || std::same_as<Surface, sdl::surface const>
  friend class alt_view_iterator;

private:
  static constexpr
  bool
  s_is_owner{
      Policy == owning_policy::owner};

  static constexpr
  bool
  s_not_const{
      Policy == owning_policy::owner
   || Policy == owning_policy::reference};

public:
  using flipping = detail::surface::flip_mode;
  using scaling  = detail::surface::scale_mode;

  template<typename Surface> using alternatives_view = detail::surface::alt_view<Surface>;
  template<typename Surface> using pixels_view       = detail::surface::px_view <Surface>;

private:
  SDL_Surface *m_ptr;

private:
  basic_surface(
      SDL_Surface *ptr)
  noexcept
    : m_ptr{ptr}
  { }

private:
  [[nodiscard]] static
  SDL_Surface *
  s_create(
      std::size_t  w,
      std::size_t  h,
      pixel_format fmt)
  {
    if (!std::in_range<int>(w))
      throw std::domain_error{"width is too large"};
    if (!std::in_range<int>(h))
      throw std::domain_error{"height is too large"};

    auto const res{SDL_CreateSurface(
        static_cast<int>(w),
        static_cast<int>(h),
        static_cast<SDL_PixelFormat>(fmt))};
    if (!res)
      throw error{};

    return res;
  }

  [[nodiscard]] static
  SDL_Surface *
  s_create_from(
      std::size_t          w,
      std::size_t          h,
      pixel_format         fmt,
      std::span<std::byte> pixels,
      std::size_t          pitch)
  {
    if (!std::in_range<int>(w))
      throw std::domain_error{"width is too large"};
    if (!std::in_range<int>(h))
      throw std::domain_error{"height is too large"};
    if (!std::in_range<int>(pitch))
      throw std::domain_error{"pitch is too large"};

    if (w != 0 && h != 0 && pitch == 0)
      throw std::domain_error{"invalid pitch"};

    if (pixels.size() < s_calc_pixels_size(static_cast<SDL_PixelFormat>(fmt), h, pitch))
      throw std::length_error{"pixel buffer is too small"};

    auto const res{SDL_CreateSurfaceFrom(
        static_cast<int>(w),
        static_cast<int>(h),
        static_cast<SDL_PixelFormat>(fmt),
        pixels.data(),
        static_cast<int>(pitch))};
    if (!res)
      throw error{};

    return res;
  }

  [[nodiscard]] static
  SDL_Surface *
  s_duplicate(
      SDL_Surface *other)
  {
    auto const res{SDL_DuplicateSurface(other)};
    if (!res)
      throw error{};

    return res;
  }

public:
  basic_surface(
      basic_surface const &other)
  requires
      s_is_owner
    : m_ptr{s_duplicate(other.m_ptr)}
  { }

  basic_surface(
      basic_surface const &)
  requires
      (!s_is_owner)
  = default;

  constexpr
  basic_surface(
      basic_surface &&other)
  noexcept
  requires
      s_is_owner
    : m_ptr{std::exchange(other.m_ptr, nullptr)}
  { }

  basic_surface(
      basic_surface &&)
  requires
      (!s_is_owner)
  = default;

  basic_surface(
      std::size_t  w,
      std::size_t  h,
      pixel_format fmt)
  requires
      s_is_owner
    : m_ptr{s_create(w, h, fmt)}
  { }

  basic_surface(
      std::size_t          w,
      std::size_t          h,
      pixel_format         fmt,
      std::span<std::byte> pixels,
      std::size_t          pitch)
  requires
      s_is_owner
    : m_ptr{s_create_from(w, h, fmt, pixels, pitch)}
  {}

  constexpr
  basic_surface(
      basic_surface<owning_policy::owner> &other)
  noexcept
  requires
      (Policy == owning_policy::reference)
    : m_ptr{other.m_ptr}
  { }

  constexpr
  basic_surface(
      basic_surface<owning_policy::owner> const &other)
  noexcept
  requires
      (Policy == owning_policy::const_reference)
    : m_ptr{other.m_ptr}
  { }

  constexpr
  basic_surface(
      basic_surface<owning_policy::reference> const &other)
  noexcept
  requires
      (Policy == owning_policy::const_reference)
    : m_ptr{other.m_ptr}
  { }

  basic_surface(
      basic_surface<owning_policy::owner> const &&)
  requires
      (!s_is_owner)
  = delete;

  ~basic_surface()
  noexcept
  requires
      s_is_owner
  { SDL_DestroySurface(this->m_ptr); }

  ~basic_surface()
  noexcept
  requires
      (!s_is_owner)
  = default;


  basic_surface &
  operator=(
      basic_surface const &other)
  requires
      s_is_owner
  {
    if (this == &other)
      return *this;

    basic_surface tmp{other};
    this->swap(tmp);

    return *this;
  }

  basic_surface &
  operator=(
      basic_surface const &)
  requires
      (!s_is_owner)
  = default;

  basic_surface &
  operator=(
      basic_surface &&other)
  noexcept
  requires
      s_is_owner
  {
    if (this == &other)
      return *this;

    SDL_DestroySurface(this->m_ptr);
    this->m_ptr = std::exchange(other.m_ptr, nullptr);

    return *this;
  }

  basic_surface &
  operator=(
      basic_surface &&)
  requires
      (!s_is_owner)
  = default;

  constexpr
  void
  swap(
      basic_surface &other)
  noexcept
  { std::swap(this->m_ptr, other.m_ptr); }

  friend constexpr
  void
  swap(
      basic_surface &lhs,
      basic_surface &rhs)
  noexcept
  { lhs.swap(rhs); }


  [[nodiscard]] constexpr std::size_t       get_width       () const noexcept { return this->m_ptr->w; }
  [[nodiscard]] constexpr std::size_t       get_height      () const noexcept { return this->m_ptr->h; }
  [[nodiscard]] constexpr sdl::pixel_format get_pixel_format() const noexcept { return static_cast<sdl::pixel_format::value>(this->m_ptr->format); }
  [[nodiscard]] constexpr std::size_t       get_pitch       () const noexcept { return this->m_ptr->pitch; }

  [[nodiscard]]
  std::optional<pixel_format::mapping>
  get_mapping() const &
  {
    auto const fmt{this->get_pixel_format()};
    if (!fmt.is_indexed())
      return fmt.get_mapping();

    auto const pal{this->palette()};
    if (!pal)
      return std::nullopt;

    return fmt.get_mapping(*pal);
  }

  decltype(auto)
  get_mapping() const &&
  = delete;


  [[nodiscard]] constexpr
  surface_ref<sdl::surface>
  ref() &
  noexcept
  requires
      s_not_const
  { return this->m_ptr; }

  [[nodiscard]] constexpr
  surface_ref<sdl::surface const>
  ref() const &
  noexcept
  { return this->m_ptr; }

  decltype(auto)
  ref() const &&
  = delete;

  [[nodiscard]] constexpr
  surface_ref<sdl::surface const>
  cref() const &
  noexcept
  { return this->ref(); }

  decltype(auto)
  cref() const &&
  = delete;


  [[nodiscard]]
  surface_properties_ref<sdl::surface>
  properties() &
  requires
      s_not_const
  {
    auto const res{SDL_GetSurfaceProperties(this->m_ptr)};
    if (res == 0)
      throw error{};

    return res;
  }

  [[nodiscard]]
  surface_properties_ref<sdl::surface const>
  properties() const &
  {
    auto const res{SDL_GetSurfaceProperties(this->m_ptr)};
    if (res == 0)
      throw error{};

    return res;
  }

  decltype(auto)
  properties() const &&
  = delete;


  [[nodiscard]]
  bool
  has_alternatives() const
  noexcept
  { return SDL_SurfaceHasAlternateImages(this->m_ptr); }

  [[nodiscard]]
  alternatives_view<sdl::surface>
  images() &
  requires
      s_not_const;

  [[nodiscard]]
  alternatives_view<sdl::surface const>
  images() const &;

  decltype(auto)
  images() const &&
  = delete;

  [[nodiscard]]
  alternatives_view<sdl::surface>
  alternatives() &
  requires
      s_not_const;

  [[nodiscard]]
  alternatives_view<sdl::surface const>
  alternatives() const &;

  decltype(auto)
  alternatives() const &&
  = delete;

  surface_ref<sdl::surface>
  add_alternative(
      sdl::surface &&alt) &
  requires
      s_not_const
  {
    if (this->m_ptr == alt.m_ptr)
      throw std::logic_error{"cycle detected"};

    SDL_Surface *image{alt.m_ptr};

    if (!SDL_AddSurfaceAlternateImage(this->m_ptr, image))
      throw error{};

    sdl::surface const res{std::move(alt)}; // actually move the alternative image
    return image;
  }

  void
  clear_alternatives()
  noexcept
  requires
      s_not_const
  { SDL_RemoveSurfaceAlternateImages(this->m_ptr); }


  [[nodiscard]]
  pixels_view<sdl::surface>
  pixels() &
  requires
      s_not_const
  { return this->m_ptr; }

  [[nodiscard]]
  pixels_view<sdl::surface const>
  pixels() const &
  { return this->m_ptr; }

  decltype(auto)
  pixels() const &&
  = delete;


  [[nodiscard]]
  sdl::blend_mode
  blend_mode() const
  {
    SDL_BlendMode res;
    if (!SDL_GetSurfaceBlendMode(this->m_ptr, &res))
      throw error{};

    return static_cast<sdl::blend_mode::value>(res);
  }

  basic_surface &
  blend_mode(
      sdl::blend_mode val)
  requires
      s_not_const
  {
    if (!SDL_SetSurfaceBlendMode(this->m_ptr, static_cast<SDL_BlendMode>(val)))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  rect
  clip_rect() const
  {
    SDL_Rect res;
    if (!SDL_GetSurfaceClipRect(this->m_ptr, &res))
      throw error{};

    return res;
  }

  basic_surface &
  clip_rect(
      std::optional<rect> const &val)
  requires
      s_not_const
  {
    SDL_SetSurfaceClipRect(
        this->m_ptr,
        val ? &*val : nullptr);

    return *this;
  }

  [[nodiscard]]
  std::optional<pixel>
  color_key() const
  {
    if (!SDL_SurfaceHasColorKey(this->m_ptr))
      return std::nullopt;

    std::uint32_t res;
    if (!SDL_GetSurfaceColorKey(this->m_ptr, &res))
      throw error{};

    return static_cast<pixel>(res);
  }

  basic_surface &
  color_key(
      std::optional<pixel> val)
  requires
      s_not_const
  {
    if (bool const has{val};
       !SDL_SetSurfaceColorKey(
         this->m_ptr,
         has,
         has ? std::to_underlying(*val) : 0))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  color
  color_modifier() const
  {
    SDL_Color res;
    if (!SDL_GetSurfaceColorMod(this->m_ptr, &res.r, &res.g, &res.b))
      throw error{};
    if (!SDL_GetSurfaceAlphaMod(this->m_ptr, &res.a))
      throw error{};

    return res;
  }

  basic_surface &
  color_modifier(
      color val)
  requires
      s_not_const
  {
    if (!SDL_SetSurfaceColorMod(this->m_ptr, val.r(), val.g(), val.b()))
      throw error{};
    if (!SDL_SetSurfaceAlphaMod(this->m_ptr, val.a()))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  sdl::color_space
  color_space() const
  { return sdl::color_space{static_cast<sdl::color_space::value>(SDL_GetSurfaceColorspace(this->m_ptr))}; }

  basic_surface &
  color_space(
      sdl::color_space val)
  requires
      s_not_const
  {
    if (!SDL_SetSurfaceColorspace(this->m_ptr, static_cast<SDL_Colorspace>(val)))
      throw error{};

    return *this;
  }


  [[nodiscard]]
  std::optional<palette_ref<sdl::palette>>
  palette() &
  requires
      s_not_const
  {
    auto const res{SDL_GetSurfacePalette(this->m_ptr)};
    if (!res)
      return std::nullopt;

    return palette_ref<sdl::palette>{res};
  }

  [[nodiscard]]
  std::optional<palette_ref<sdl::palette const>>
  palette() const &
  {
    auto const res{SDL_GetSurfacePalette(this->m_ptr)};
    if (!res)
      return std::nullopt;

    return palette_ref<sdl::palette const>{res};
  }

  basic_surface &
  palette(
      std::optional<palette_ref<sdl::palette>> val)
  requires
      s_not_const
  {
    if (!SDL_SetSurfacePalette(
        this->m_ptr,
        val ? val->m_ptr : nullptr))
      throw error{};

    return *this;
  }

  void
  palette() const &&
  = delete;

  [[nodiscard]]
  bool
  rle() const
  { return SDL_SurfaceHasRLE(this->m_ptr); }

  basic_surface &
  rle(
      bool val)
  requires
      s_not_const
  {
    if (!SDL_SetSurfaceRLE(this->m_ptr, val))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  color
  color_at(
      point pt) const
  {
    SDL_Color clr;
    if (!SDL_ReadSurfacePixel(
        this->m_ptr,
        pt.x, pt.y,
        &clr.r, &clr.g, &clr.b, &clr.a))
      throw error{};

    return clr;
  }

  basic_surface &
  color_at(
      point pt,
      color clr)
  requires
      s_not_const
  {
    if (!SDL_WriteSurfacePixel(
        this->m_ptr,
        pt.x, pt.y,
        clr.r(), clr.g(), clr.b(), clr.a()))
      throw error{};

    return *this;
  }

  [[nodiscard]]
  fcolor
  fcolor_at(
      point pt) const
  {
    SDL_FColor clr;
    if (!SDL_ReadSurfacePixelFloat(
        this->m_ptr,
        pt.x, pt.y,
        &clr.r, &clr.g, &clr.b, &clr.a))
      throw error{};

    return clr;
  }

  basic_surface &
  fcolor_at(
      point  pt,
      fcolor clr)
  requires
      s_not_const
  {
    if (!SDL_WriteSurfacePixelFloat(
        this->m_ptr,
        pt.x, pt.y,
        clr.r(), clr.g(), clr.b(), clr.a()))
      throw error{};

    return *this;
  }


  palette_ref<sdl::palette>
  recreate_palette() &
  requires
      s_not_const
  {
    auto const res{SDL_CreateSurfacePalette(this->m_ptr)};
    if (!res)
      throw error{};

    return palette_ref<sdl::palette>{res};
  }


  void
  save_bmp(
      char const *file) const
  {
    if (!SDL_SaveBMP(this->m_ptr, file))
      throw error{};
  }

  template<
      typename Traits,
      typename Alloc>
  void
  save_bmp(
      std::basic_string<char, Traits, Alloc> const &str) const
  { this->save_bmp(str.c_str()); }

  void
  save_bmp(
      std::filesystem::path const &p) const
  {
    this->save_bmp(
        reinterpret_cast<char const *>(p.string<
            char8_t,
            std::char_traits<char8_t>,
            allocator       <char8_t>>()
           .c_str()));
  }

  void
  save_bmp(
      iostream &ios) const
  {
    if (!SDL_SaveBMP_IO(this->m_ptr, ios.m_ios, false))
      throw error{};
  }

  void
  save_png(
      char const *file) const
  {
    if (!SDL_SavePNG(this->m_ptr, file))
      throw error{};
  }

  template<
      typename Traits,
      typename Alloc>
  void
  save_png(
      std::basic_string<char, Traits, Alloc> const &str) const
  { this->save_png(str.c_str()); }

  void
  save_png(
      std::filesystem::path const &p) const
  {
    this->save_png(
        reinterpret_cast<char const *>(p.string<
            char8_t,
            std::char_traits<char8_t>,
            allocator       <char8_t>>()
           .c_str()));
  }

  void
  save_png(
      iostream &ios) const
  {
    if (!SDL_SavePNG_IO(this->m_ptr, ios.m_ios, false))
      throw error{};
  }


  void
  flip(
      flipping mode)
  requires
      s_not_const
  {
    if (mode == flipping::none)
      return;

    if (!SDL_FlipSurface(this->m_ptr, static_cast<SDL_FlipMode>(mode)))
      throw error{};
  }

  void
  clear(
      fcolor clr)
  requires
      s_not_const
  {
    if (!SDL_ClearSurface(
        this->m_ptr,
        clr.r(), clr.g(), clr.b(), clr.a()))
      throw error{};
  }

  void
  fill(
      pixel px)
  requires
      s_not_const
  {
    if (!SDL_FillSurfaceRect(
        this->m_ptr,
        nullptr,
        std::to_underlying(px)))
      throw error{};
  }

  void
  fill(
      color clr)
  requires
      s_not_const
  {
    auto const map{this->get_mapping()};
    if (!map)
      throw std::logic_error{"surface cannot map color to pixels"};

    this->fill(map->color_to_pixel(clr));
  }

  template<
      typename RIt,
      typename RSen>
  void
  fill(
      RIt   first,
      RSen  last,
      pixel px)
  requires
      s_not_const
   && std::contiguous_iterator<RIt>
   && std::sized_sentinel_for <RSen, RIt>
   && std::same_as       <std::iter_value_t    <RIt>, SDL_Rect>
   && std::convertible_to<std::iter_reference_t<RIt>, SDL_Rect const &>
  {
    auto const sz{std::ranges::distance(first, last)};
    if (sz == 0)
      return;
    if (sz < 0 || !std::in_range<int>(sz))
      throw std::length_error{"invalid range size"};

    if (!SDL_FillSurfaceRects(
        this->m_ptr,
        std::to_address(first), static_cast<int>(sz),
        std::to_underlying(px)))
      throw error{};
  }

  template<
      typename RIt,
      typename RSen>
  void
  fill(
      RIt   first,
      RSen  last,
      color clr)
  requires
      s_not_const
   && std::contiguous_iterator<RIt>
   && std::sized_sentinel_for <RSen, RIt>
   && std::same_as       <std::iter_value_t    <RIt>, SDL_Rect>
   && std::convertible_to<std::iter_reference_t<RIt>, SDL_Rect const &>
  {
    auto const map{this->get_mapping()};
    if (!map)
      throw std::logic_error{"surface cannot map color to pixels"};

    this->fill(
        first, last,
        map->color_to_pixel(clr));
  }

  template<
      typename RRange>
  void
  fill(
      RRange &&rects,
      pixel    px)
  requires
      s_not_const
   && std::ranges::contiguous_range<RRange>
   && std::sized_sentinel_for<std::ranges::sentinel_t<RRange>, std::ranges::iterator_t<RRange>>
   && std::same_as       <std::ranges::range_value_t    <RRange>, SDL_Rect>
   && std::convertible_to<std::ranges::range_reference_t<RRange>, SDL_Rect const &>
  { this->fill(std::ranges::begin(rects), std::ranges::end(rects), px); }

  template<
      typename RRange>
  void
  fill(
      RRange &&rects,
      color    clr)
  requires
      s_not_const
   && std::ranges::contiguous_range<RRange>
   && std::sized_sentinel_for<std::ranges::sentinel_t<RRange>, std::ranges::iterator_t<RRange>>
   && std::same_as       <std::ranges::range_value_t    <RRange>, SDL_Rect>
   && std::convertible_to<std::ranges::range_reference_t<RRange>, SDL_Rect const &>
  { this->fill(std::ranges::begin(rects), std::ranges::end(rects), clr); }

  void
  fill(
      SDL_Rect const &rect,
      pixel           px)
  requires
      s_not_const
  { this->fill(std::views::single(rect), px); }

  void
  fill(
      SDL_Rect const &rect,
      color           clr)
  requires
      s_not_const
  { this->fill(std::views::single(rect), clr); }

  void
  blit(
      surface_ref<sdl::surface const> src,
      std::optional<rect>      const &src_rect = std::nullopt,
      point                    const &topl     = {0, 0})
  requires
      s_not_const
  {
    if (SDL_Rect const dst_rect{topl.x, topl.y, 0, 0};
       !SDL_BlitSurface(
         src  .m_ptr, src_rect ? &*src_rect : nullptr,
         this->m_ptr, &dst_rect))
      throw error{};
  }

  void
  unchecked_blit(
      surface_ref<sdl::surface const> src,
      rect                     const &src_rect,
      rect                     const &rect)
  requires
      s_not_const
  {
    if (!SDL_BlitSurfaceUnchecked(
        src  .m_ptr, &src_rect,
        this->m_ptr, &rect))
      throw error{};
  }

  void
  scaled_blit(
      surface_ref<sdl::surface const> src,
      scaling                         mode,
      std::optional<rect>      const &src_rect = std::nullopt,
      std::optional<rect>      const &rect     = std::nullopt)
  requires
      s_not_const
  {
    if (!SDL_BlitSurfaceScaled(
        src  .m_ptr, src_rect ? &*src_rect : nullptr,
        this->m_ptr, rect     ? &*rect     : nullptr,
        static_cast<SDL_ScaleMode>(mode)))
      throw error{};
  }

  void
  unchecked_scaled_blit(
      surface_ref<sdl::surface const> src,
      scaling                         mode,
      rect                     const &src_rect,
      rect                     const &rect)
  requires
      s_not_const
  {
    if (!SDL_BlitSurfaceUncheckedScaled(
        src  .m_ptr, &src_rect,
        this->m_ptr, &rect,
        static_cast<SDL_ScaleMode>(mode)))
      throw error{};
  }

  void
  tiled_blit(
      surface_ref<sdl::surface const> src,
      std::optional<rect>      const &src_rect = std::nullopt,
      std::optional<rect>      const &rect = std::nullopt)
  requires
      s_not_const
  {
    if (!SDL_BlitSurfaceTiled(
        src  .m_ptr, src_rect ? &*src_rect : nullptr,
        this->m_ptr, rect     ? &*rect     : nullptr))
      throw error{};
  }

  void
  scaled_tiled_blit(
      surface_ref<sdl::surface const> src,
      scaling                         mode,
      float                           scale,
      std::optional<rect>      const &src_rect = std::nullopt,
      std::optional<rect>      const &rect     = std::nullopt)
  requires
      s_not_const
  {
    if (!SDL_BlitSurfaceTiledWithScale(
        src  .m_ptr, src_rect ? &*src_rect : nullptr,
        scale, static_cast<SDL_ScaleMode>(mode),
        this->m_ptr, rect     ? &*rect     : nullptr))
      throw error{};
  }

  void
  nine_grid_blit(
      surface_ref<sdl::surface const> src,
      std::size_t                     lw,
      std::size_t                     rw,
      std::size_t                     toph,
      std::size_t                     both,
      scaling                         mode,
      float                           scale    = 0.f,
      std::optional<rect>      const &src_rect = std::nullopt,
      std::optional<rect>      const &rect     = std::nullopt)
  requires
      s_not_const
  {
    if (!std::in_range<int>(lw))
      throw std::domain_error{"left-corner width too large"};
    if (!std::in_range<int>(rw))
      throw std::domain_error{"right-corner width too large"};
    if (!std::in_range<int>(toph))
      throw std::domain_error{"top-corner height too large"};
    if (!std::in_range<int>(both))
      throw std::domain_error{"bot-corner height too large"};

    if (!SDL_BlitSurface9Grid(
        src  .m_ptr, src_rect ? &*src_rect : nullptr,
        static_cast<int>(lw  ), static_cast<int>(rw  ),
        static_cast<int>(toph), static_cast<int>(both),
        scale, static_cast<SDL_ScaleMode>(mode),
        this->m_ptr, rect     ? &*rect     : nullptr))
      throw error{};
  }

  void
  stretch(
      surface_ref<sdl::surface const> src,
      scaling                         mode,
      std::optional<rect>      const &src_rect = std::nullopt,
      std::optional<rect>      const &dst_rect = std::nullopt)
  requires
      s_not_const
  {
    if (!SDL_StretchSurface(
        src  .m_ptr, src_rect ? &*src_rect : nullptr,
        this->m_ptr, dst_rect ? &*dst_rect : nullptr,
        static_cast<SDL_ScaleMode>(mode)))
      throw error{};
  }


  [[nodiscard]]
  sdl::surface
  rotated(
      float angle) const
  {
    auto const res{SDL_RotateSurface(this->m_ptr, angle)};
    if (!res)
      throw error{};

    return res;
  }

  [[nodiscard]]
  sdl::surface
  scaled(
      std::size_t w,
      std::size_t h,
      scaling     mode) const
  {
    if (!std::in_range<int>(w) || !std::in_range<int>(h))
      throw std::domain_error{"size is too large"};

    auto const res{SDL_ScaleSurface(
        this->m_ptr,
        static_cast<int>(w),
        static_cast<int>(h),
        static_cast<SDL_ScaleMode>(mode))};
    if (!res)
      throw error{};

    return res;
  }

  [[nodiscard]]
  sdl::surface
  converted(
      pixel_format fmt) const
  {
    SDL_Surface *res{SDL_ConvertSurface(
        this->m_ptr,
        static_cast<SDL_PixelFormat>(fmt))};
    if (!res)
      throw error{};

    return res;
  }

  [[nodiscard]]
  sdl::surface
  converted(
      pixel_format                                              fmt,
      sdl::color_space                                          cspace,
      std::optional<palette_ref<sdl::palette>>                  palette = std::nullopt,
      std::optional<surface_properties_ref<sdl::surface const>> props   = std::nullopt) const
  {
    SDL_Surface *res{SDL_ConvertSurfaceAndColorspace(
        this->m_ptr,
        static_cast<SDL_PixelFormat>(fmt),
        palette ? palette->m_ptr : nullptr,
        static_cast<SDL_Colorspace>(cspace),
        props   ? props  ->m_gid : 0)};
    if (!res)
      throw error{};

    return res;
  }


  basic_surface &
  premultiply_alpha(
      bool linear)
  requires
      s_not_const
  {
    if (!SDL_PremultiplySurfaceAlpha(this->m_ptr, linear))
      throw error{};

    return *this;
  }

public:
  [[nodiscard]] static
  basic_surface
  from_file(
      char const *s)
  requires
      s_is_owner
  {
    auto const res{SDL_LoadSurface(s)};
    if (!res)
      throw error{};

    return res;
  }

  template<
      typename Traits,
      typename Alloc>
  [[nodiscard]] static
  basic_surface
  from_file(
      std::basic_string<char, Traits, Alloc> const &str)
  requires
      s_is_owner
  { return from_file(str.c_str()); }

  [[nodiscard]] static
  basic_surface
  from_file(
      std::filesystem::path const &p)
  requires
      s_is_owner
  {
    return from_file(
        reinterpret_cast<char const *>(p.string<
            char8_t,
            std::char_traits<char8_t>,
            allocator       <char8_t>>()
           .c_str()));
  }

  [[nodiscard]] static
  basic_surface
  from_bmp(
      char const *s)
  requires
      s_is_owner
  {
    auto const res{SDL_LoadBMP(s)};
    if (!res)
      throw error{};

    return res;
  }

  template<
      typename Traits,
      typename Alloc>
  [[nodiscard]] static
  basic_surface
  from_bmp(
      std::basic_string<char, Traits, Alloc> const &str)
  requires
      s_is_owner
  { return from_bmp(str.c_str()); }

  [[nodiscard]] static
  basic_surface
  from_bmp(
      std::filesystem::path const &p)
  requires
      s_is_owner
  {
    return from_bmp(
        reinterpret_cast<char const *>(p.string<
            char8_t,
            std::char_traits<char8_t>,
            allocator       <char8_t>>()
           .c_str()));
  }

  [[nodiscard]] static
  basic_surface
  from_bmp(
      iostream &ios)
  requires
      s_is_owner
  {
    auto const res{SDL_LoadBMP_IO(ios.m_ios, false)};
    if (!res)
      throw error{};

    return res;
  }

  [[nodiscard]] static
  basic_surface
  from_png(
      char const *s)
  requires
      s_is_owner
  {
    auto const res{SDL_LoadPNG(s)};
    if (!res)
      throw error{};

    return res;
  }

  template<
      typename Traits,
      typename Alloc>
  [[nodiscard]] static
  basic_surface
  from_png(
      std::basic_string<char, Traits, Alloc> const &str)
  requires
      s_is_owner
  { return from_png(str.c_str()); }

  [[nodiscard]] static
  basic_surface
  from_png(
      std::filesystem::path const &p)
  requires
      s_is_owner
  {
    return from_png(
        reinterpret_cast<char const *>(p.string<
            char8_t,
            std::char_traits<char8_t>,
            allocator       <char8_t>>()
           .c_str()));
  }

  [[nodiscard]] static
  basic_surface
  from_png(
      iostream &ios)
  requires
      s_is_owner
  {
    auto const res{SDL_LoadPNG_IO(ios.m_ios, false)};
    if (!res)
      throw error{};

    return res;
  }

  [[nodiscard]] static
  basic_surface
  from_iostream(
      iostream &ios)
  requires
      s_is_owner
  {
    auto const res{SDL_LoadSurface_IO(ios.m_ios, false)};
    if (!res)
      throw error{};

    return res;
  }
};


template<
    typename Surface>
requires
    std::same_as<Surface, sdl::surface>
 || std::same_as<Surface, sdl::surface const>
class alt_view_iterator
{
  friend class alt_view_iterator<sdl::surface const>;

  friend class sdl::detail::surface::alt_view<sdl::surface>;
  friend class sdl::detail::surface::alt_view<sdl::surface const>;

  using surface_type
  = Surface;

private:
  static constexpr
  bool
  s_not_const{!std::is_const_v<surface_type>};

public:
  using iterator_category = std::input_iterator_tag;
  using iterator_concept  = std::random_access_iterator_tag;
  using difference_type   = std::ptrdiff_t;
  using reference         = surface_ref<surface_type>;
  using value_type        = reference;

  class pointer
  {
  public:
    reference ref;

  public:
    constexpr
    reference *
    operator->()
    noexcept
    { return std::addressof(ref); }
  };

private:
  SDL_Surface **m_ptr;

private:
  constexpr
  alt_view_iterator(
      SDL_Surface **ptr)
  noexcept
    : m_ptr{ptr}
  { }

public:
  constexpr
  alt_view_iterator()
  noexcept
    : alt_view_iterator{nullptr}
  { }

  constexpr alt_view_iterator(alt_view_iterator const &) = default;
  constexpr alt_view_iterator(alt_view_iterator &&)      = default;

  constexpr
  alt_view_iterator(
      alt_view_iterator<sdl::surface> const &other)
  noexcept
  requires
      (!s_not_const)
    : alt_view_iterator{other.m_ptr}
  { }

  constexpr alt_view_iterator &operator=(alt_view_iterator const &) = default;
  constexpr alt_view_iterator &operator=(alt_view_iterator &&)      = default;


  [[nodiscard]] friend constexpr bool operator== (alt_view_iterator const &, alt_view_iterator const &) = default;
  [[nodiscard]] friend constexpr auto operator<=>(alt_view_iterator const &, alt_view_iterator const &) = default;

  friend constexpr
  value_type
  iter_move(
      alt_view_iterator it)
  noexcept
  { return std::move(*it); }


  constexpr
  reference
  operator*() const
  noexcept
  { return reference{*this->m_ptr}; }

  constexpr
  pointer
  operator->() const
  noexcept
  { return pointer{**this}; }

  constexpr
  reference
  operator[](
      difference_type n) const
  noexcept
  { return *(*this + n); }


  constexpr
  alt_view_iterator &
  operator++()
  noexcept
  { ++this->m_ptr; return *this; }

  constexpr
  alt_view_iterator
  operator++(int)
  noexcept
  { alt_view_iterator tmp{*this}; ++*this; return tmp; }

  constexpr
  alt_view_iterator &
  operator--()
  noexcept
  { --this->m_ptr; return *this; }

  constexpr
  alt_view_iterator
  operator--(int)
  noexcept
  { alt_view_iterator tmp{*this}; --*this; return tmp; }

  constexpr
  alt_view_iterator &
  operator+=(
      difference_type n)
  noexcept
  { this->m_ptr += n; return *this; }

  constexpr
  alt_view_iterator &
  operator-=(
      difference_type n)
  noexcept
  { this->m_ptr -= n; return *this; }

  friend constexpr
  alt_view_iterator
  operator+(
      alt_view_iterator it,
      difference_type   n)
  noexcept
  { it += n; return it; }

  friend constexpr
  alt_view_iterator
  operator+(
      difference_type   n,
      alt_view_iterator it)
  noexcept
  { it += n; return it; }

  friend constexpr
  alt_view_iterator
  operator-(
      alt_view_iterator it,
      difference_type   n)
  noexcept
  { it -= n; return it; }

  friend constexpr
  difference_type
  operator-(
      alt_view_iterator lhs,
      alt_view_iterator rhs)
  noexcept
  { return lhs.m_ptr - rhs.m_ptr; }
};


template<
    typename Surface>
requires
    std::same_as<Surface, sdl::surface>
 || std::same_as<Surface, sdl::surface const>
class alt_view
  : public std::ranges::view_interface<alt_view<Surface>>
{
  template<
      detail::owning_policy>
  friend class detail::surface::basic_surface;

  using surface_type
  = Surface;

private:
  static constexpr
  bool
  s_not_const{!std::is_const_v<surface_type>};

public:
  using size_type       = std::size_t;
  using reference       = surface_ref<surface_type>;
  using const_reference = surface_ref<surface_type const>;
  using iterator        = detail::surface::alt_view_iterator<surface_type>;
  using const_iterator  = detail::surface::alt_view_iterator<surface_type const>;
  using value_type      = reference;

private:
  SDL_Surface **m_ptr;
  std::size_t   m_size;
  std::uint8_t  m_skip;

private:
  alt_view(
      SDL_Surface *origin,
      bool         only_alts,
      int          sz        = {})
    : m_ptr {SDL_GetSurfaceImages(origin, &sz)}
    , m_size{static_cast<std::size_t >(sz)}
    , m_skip{static_cast<std::uint8_t>(only_alts)}
  {
    if (!this->m_ptr)
      throw error{};
  }

public:
  alt_view(
      alt_view const &)
  = delete;

  constexpr
  alt_view(
      alt_view &&other)
  noexcept
    : m_ptr {}
    , m_size{}
    , m_skip{}
  { this->swap(other); }

  ~alt_view()
  noexcept
  { SDL_free(this->m_ptr); }

  alt_view &
  operator=(
      alt_view const &)
  = delete;

  alt_view &
  operator=(
      alt_view &&other)
  noexcept
  {
    if (this == &other)
      return *this;

    SDL_free(this->m_ptr);
    this->m_ptr  = nullptr;
    this->m_size = {};
    this->m_skip = false;

    this->swap(other);
    return *this;
  }

  constexpr
  void
  swap(
      alt_view &other)
  noexcept
  {
    std::swap(this->m_ptr , other.m_ptr);
    std::swap(this->m_size, other.m_size);
    std::swap(this->m_skip, other.m_skip);
  }

  friend constexpr
  void
  swap(
      alt_view &lhs,
      alt_view &rhs)
  noexcept
  { lhs.swap(rhs); }


  [[nodiscard]] constexpr
  std::size_t
  size() const
  noexcept
  { return this->m_size - this->m_skip; }

  [[nodiscard]] constexpr
  iterator
  begin()
  noexcept
  requires
      s_not_const
  { return iterator{this->m_ptr + this->m_skip}; }

  [[nodiscard]] constexpr
  const_iterator
  begin() const
  noexcept
  { return const_iterator{this->m_ptr + this->m_skip}; }

  [[nodiscard]] constexpr
  const_iterator
  cbegin() const
  noexcept
  { return this->begin(); }

  [[nodiscard]] constexpr
  iterator
  end()
  noexcept
  requires
      s_not_const
  { return iterator{this->m_ptr + this->m_size}; }

  [[nodiscard]] constexpr
  const_iterator
  end() const
  noexcept
  { return const_iterator{this->m_ptr + this->m_size}; }

  [[nodiscard]] constexpr
  const_iterator
  cend() const
  noexcept
  { return this->end(); }
};

} // namespace detail::surface


namespace detail::surface
{
template<
    owning_policy Policy>
[[nodiscard]]
basic_surface<Policy>
  ::template alternatives_view<sdl::surface>
basic_surface<Policy>
  ::images() &
requires
    s_not_const
{ return alternatives_view<sdl::surface>{this->m_ptr, false}; }

template<
    owning_policy Policy>
[[nodiscard]]
basic_surface<Policy>
  ::template alternatives_view<sdl::surface const>
basic_surface<Policy>
  ::images() const &
{ return alternatives_view<sdl::surface const>{this->m_ptr, false}; }

template<
    owning_policy Policy>
[[nodiscard]]
basic_surface<Policy>
  ::template alternatives_view<sdl::surface>
basic_surface<Policy>
  ::alternatives() &
requires
    s_not_const
{ return alternatives_view<sdl::surface>{this->m_ptr, true}; }

template<
    owning_policy Policy>
[[nodiscard]]
basic_surface<Policy>
  ::template alternatives_view<sdl::surface const>
basic_surface<Policy>
  ::alternatives() const &
{ return alternatives_view<sdl::surface const>{this->m_ptr, true}; }

} // namespace detail::surface


inline
void
convert_pixels(
    std::size_t      w,
    std::size_t      h,
    pixel_format     src_fmt,
    std::byte const *src_buf,
    std::size_t      src_pitch,
    pixel_format     dst_fmt,
    std::byte       *dst_buf,
    std::size_t      dst_pitch)
{
  if (!std::in_range<int>(w))
    throw std::domain_error{"width is too large"};
  if (!std::in_range<int>(h))
    throw std::domain_error{"height is too large"};
  if (!std::in_range<int>(src_pitch))
    throw std::domain_error{"source pitch is too large"};
  if (!std::in_range<int>(dst_pitch))
    throw std::domain_error{"destination pitch is too large"};

  if (!SDL_ConvertPixels(
      static_cast<int>(w),
      static_cast<int>(h),
      static_cast<SDL_PixelFormat>(src_fmt),
      src_buf,
      static_cast<int>(src_pitch),
      static_cast<SDL_PixelFormat>(dst_fmt),
      dst_buf,
      static_cast<int>(dst_pitch)))
    throw error{};
}

inline
void
convert_pixels(
    std::size_t                                               w,
    std::size_t                                               h,
    pixel_format                                              src_fmt,
    color_space                                               src_cspace,
    std::byte                                          const *src_buf,
    std::size_t                                               src_pitch,
    pixel_format                                              dst_fmt,
    color_space                                               dst_cspace,
    std::byte                                                *dst_buf,
    std::size_t                                               dst_pitch,
    std::optional<surface_properties_ref<sdl::surface const>> src_props = std::nullopt,
    std::optional<surface_properties_ref<sdl::surface const>> dst_props = std::nullopt)
{
  if (!std::in_range<int>(w))
    throw std::domain_error{"width is too large"};
  if (!std::in_range<int>(h))
    throw std::domain_error{"height is too large"};
  if (!std::in_range<int>(src_pitch))
    throw std::domain_error{"source pitch is too large"};
  if (!std::in_range<int>(dst_pitch))
    throw std::domain_error{"destination pitch is too large"};

  if (!SDL_ConvertPixelsAndColorspace(
      static_cast<int>(w),
      static_cast<int>(h),
      static_cast<SDL_PixelFormat>(src_fmt),
      static_cast<SDL_Colorspace >(src_cspace),
      src_props ? static_cast<SDL_PropertiesID>(*src_props) : 0,
      src_buf,
      static_cast<int>(src_pitch),
      static_cast<SDL_PixelFormat>(dst_fmt),
      static_cast<SDL_Colorspace >(dst_cspace),
      dst_props ? static_cast<SDL_PropertiesID>(*dst_props) : 0,
      dst_buf,
      static_cast<int>(dst_pitch)))
    throw error{};
}

inline
void
premultiply_alpha(
    std::size_t      w,
    std::size_t      h,
    pixel_format     src_fmt,
    std::byte const *src_buf,
    std::size_t      src_pitch,
    pixel_format     dst_fmt,
    std::byte       *dst_buf,
    std::size_t      dst_pitch,
    bool             linear)
{
  if (!std::in_range<int>(w))
    throw std::domain_error{"width is too large"};
  if (!std::in_range<int>(h))
    throw std::domain_error{"height is too large"};
  if (!std::in_range<int>(src_pitch))
    throw std::domain_error{"source pitch is too large"};
  if (!std::in_range<int>(dst_pitch))
    throw std::domain_error{"destination pitch is too large"};

  if (!SDL_PremultiplyAlpha(
      static_cast<int>(w),
      static_cast<int>(h),
      static_cast<SDL_PixelFormat>(src_fmt),
      src_buf,
      static_cast<int>(src_pitch),
      static_cast<SDL_PixelFormat>(dst_fmt),
      dst_buf,
      static_cast<int>(dst_pitch),
      linear))
    throw error{};
}

} // namespace sdl

#endif // SDLPP_SURFACE_HPP
