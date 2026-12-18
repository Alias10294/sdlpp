#ifndef SDLPP_SURFACE_HPP
#define SDLPP_SURFACE_HPP

#include <SDL3/SDL_surface.h>
#include <concepts>
#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include "blendmode.hpp"
#include "error.hpp"
#include "iostream.hpp"
#include "pixels.hpp"
#include "memory.hpp"

namespace sdl
{
namespace detail::surface
{
enum class basic_surface_policy
  : std::uint8_t
{ owner, reference, const_reference };

template<
    basic_surface_policy Policy>
class basic_surface;

} // namespace detail::surface

using surface
= detail::surface::basic_surface<detail::surface::basic_surface_policy::owner>;

template<
    typename Surface = surface>
requires
    std::same_as<Surface, surface>
 || std::same_as<Surface, surface const>
using surface_reference
= std::conditional_t<
    std::is_const_v<Surface>,
    detail::surface::basic_surface<detail::surface::basic_surface_policy::const_reference>,
    detail::surface::basic_surface<detail::surface::basic_surface_policy::reference>>;


template<
    typename Surface = surface>
requires
    std::same_as<Surface, surface>
 || std::same_as<Surface, surface const>
class surface_properties
{
  template<
      detail::surface::basic_surface_policy Policy>
  friend class detail::surface::basic_surface;

private:
  static constexpr
  bool
  s_not_const{!std::is_const_v<Surface>};

private:
  SDL_PropertiesID m_gid;

private:
  surface_properties(
      SDL_PropertiesID gid)
  noexcept
    : m_gid{gid}
  { }

public:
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

  surface_properties &
  sdr_white_point(
      float val)
  requires
      s_not_const
  {
    if (!SDL_SetFloatProperty(this->m_gid, SDL_PROP_SURFACE_SDR_WHITE_POINT_FLOAT, val))
      throw error{};

    return *this;
  }

  surface_properties &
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

  surface_properties &
  hdr_headroom(
      float val)
  requires
      s_not_const
  {
    if (!SDL_SetFloatProperty(this->m_gid, SDL_PROP_SURFACE_HDR_HEADROOM_FLOAT, val))
      throw error{};

    return *this;
  }

  surface_properties &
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
  std::optional<std::string_view>
  tonemap_operator() const
  noexcept
  {
    if (SDL_GetPropertyType(this->m_gid, SDL_PROP_SURFACE_TONEMAP_OPERATOR_STRING) != SDL_PROPERTY_TYPE_STRING)
      return std::nullopt;

    return SDL_GetStringProperty(
        this->m_gid,
        SDL_PROP_SURFACE_TONEMAP_OPERATOR_STRING, "");
  }

  surface_properties &
  tonemap_operator(
      char const *val)
  requires
      s_not_const
  {
    if (!SDL_SetStringProperty(this->m_gid, SDL_PROP_SURFACE_TONEMAP_OPERATOR_STRING, val))
      throw error{};

    return *this;
  }

  template<
      typename Traits,
      typename Alloc>
  surface_properties &
  tonemap_operator(
      std::basic_string<char, Traits, Alloc> const &str)
  requires
      s_not_const
  { return this->tonemap_operator(str.c_str()); }

  surface_properties &
  tonemap_operator(
      std::nullopt_t)
  requires
      s_not_const
  {
    if (!SDL_ClearProperty(this->m_gid, SDL_PROP_SURFACE_TONEMAP_OPERATOR_STRING))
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

  surface_properties &
  hotspot_x(
      std::int64_t val)
  requires
      s_not_const
  {
    if (!SDL_SetNumberProperty(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_X_NUMBER, val))
      throw error{};

    return *this;
  }

  surface_properties &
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

  surface_properties &
  hotspot_y(
      std::int64_t val)
  requires
      s_not_const
  {
    if (!SDL_SetNumberProperty(this->m_gid, SDL_PROP_SURFACE_HOTSPOT_Y_NUMBER, val))
      throw error{};

    return *this;
  }

  surface_properties &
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

  surface_properties &
  rotation(
      float val)
  requires
      s_not_const
  {
    if (!SDL_SetFloatProperty(this->m_gid, SDL_PROP_SURFACE_ROTATION_FLOAT, val))
      throw error{};

    return *this;
  }

  surface_properties &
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
    std::same_as<Surface, surface>
 || std::same_as<Surface, surface const>
class surface_view;


namespace detail::surface
{
template<
    typename Surface>
requires
    std::same_as<Surface, sdl::surface>
 || std::same_as<Surface, sdl::surface const>
class surface_view_iterator;


template<
    basic_surface_policy Policy>
class basic_surface
{
  friend basic_surface<basic_surface_policy::owner>;
  friend basic_surface<basic_surface_policy::reference>;
  friend basic_surface<basic_surface_policy::const_reference>;

  template<
      typename Surface>
  requires
      std::same_as<Surface, sdl::surface>
   || std::same_as<Surface, sdl::surface const>
  friend class surface_view_iterator;

private:
  static constexpr
  bool
  s_is_owner{
      Policy == basic_surface_policy::owner};

  static constexpr
  bool
  s_not_const{
      Policy == basic_surface_policy::owner
   || Policy == basic_surface_policy::reference};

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
    if (!std::in_range<int>(w) || !std::in_range<int>(h))
      throw std::domain_error{"size is too large"};

    auto const res{SDL_CreateSurface(
        static_cast<int            >(w),
        static_cast<int            >(h),
        static_cast<SDL_PixelFormat>(fmt))};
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
  surface_properties<>
  properties()
  requires
      s_not_const
  {
    auto const res{SDL_GetSurfaceProperties(this->m_ptr)};
    if (res == 0)
      throw error{};

    return res;
  }

  [[nodiscard]]
  surface_properties<sdl::surface const>
  properties() const
  {
    auto const res{SDL_GetSurfaceProperties(this->m_ptr)};
    if (res == 0)
      throw error{};

    return res;
  }


  [[nodiscard]] surface_view<sdl::surface>       images()       requires s_not_const;
  [[nodiscard]] surface_view<sdl::surface const> images() const;

  [[nodiscard]] surface_view<sdl::surface>       alternatives()       requires s_not_const;
  [[nodiscard]] surface_view<sdl::surface const> alternatives() const;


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
    if (!SDL_SetSurfaceBlendMode(this->m_ptr, val))
      throw error{};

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
    bool const has{val};
    if (!SDL_SetSurfaceColorKey(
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
  std::optional<color_palette_view<sdl::color_palette>>
  color_palette()
  requires
      s_not_const
  {
    auto const res{SDL_GetSurfacePalette(this->m_ptr)};
    if (!res)
      return std::nullopt;

    return color_palette_view<sdl::color_palette>{res};
  }

  [[nodiscard]]
  std::optional<color_palette_view<sdl::color_palette const>>
  color_palette() const
  {
    auto const res{SDL_GetSurfacePalette(this->m_ptr)};
    if (!res)
      return std::nullopt;

    return color_palette_view<sdl::color_palette const>{res};
  }

  basic_surface &
  color_palette(
      sdl::color_palette &&val)
  requires
      s_not_const
  {
    if (!SDL_SetSurfacePalette(this->m_ptr, val.m_ptr))
      throw error{};

    sdl::color_palette tmp{std::move(val)}; // actually move the palette
    return *this;
  }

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

  color_palette_view<sdl::color_palette>
  recreate_color_palette()
  requires
      s_not_const
  {
    auto const res{SDL_CreateSurfacePalette(this->m_ptr)};
    if (!res)
      throw error{};

    return color_palette_view<sdl::color_palette>{res};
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
};


template<
    typename Surface>
requires
    std::same_as<Surface, sdl::surface>
 || std::same_as<Surface, sdl::surface const>
class surface_view_iterator
{
  friend class surface_view_iterator<sdl::surface const>;

  friend class sdl::surface_view<sdl::surface>;
  friend class sdl::surface_view<sdl::surface const>;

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
  using reference         = surface_reference<surface_type>;
  using value_type        = reference;

  class pointer
  {
  public:
    reference ref;

  public:
    constexpr
    reference *
    operator->() const
    noexcept
    { return std::addressof(ref); }
  };

private:
  SDL_Surface **m_ptr;

private:
  constexpr
  surface_view_iterator(
      SDL_Surface **ptr)
  noexcept
    : m_ptr{ptr}
  { }

public:
  constexpr
  surface_view_iterator()
  noexcept
    : surface_view_iterator{nullptr}
  { }

  constexpr surface_view_iterator(surface_view_iterator const &) = default;
  constexpr surface_view_iterator(surface_view_iterator &&)      = default;

  constexpr
  surface_view_iterator(
      surface_view_iterator<sdl::surface> const &other)
  noexcept
  requires
      (!s_not_const)
    : surface_view_iterator{other.m_ptr}
  { }

  constexpr surface_view_iterator &operator=(surface_view_iterator const &) = default;
  constexpr surface_view_iterator &operator=(surface_view_iterator &&)      = default;


  [[nodiscard]] friend constexpr bool operator== (surface_view_iterator const &, surface_view_iterator const &) = default;
  [[nodiscard]] friend constexpr auto operator<=>(surface_view_iterator const &, surface_view_iterator const &) = default;

  friend constexpr
  value_type
  iter_move(
      surface_view_iterator it)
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
  surface_view_iterator &
  operator++()
  noexcept
  { ++this->m_ptr; return *this; }

  constexpr
  surface_view_iterator
  operator++(int)
  noexcept
  { surface_view_iterator tmp{*this}; ++*this; return tmp; }

  constexpr
  surface_view_iterator &
  operator--()
  noexcept
  { --this->m_ptr; return *this; }

  constexpr
  surface_view_iterator
  operator--(int)
  noexcept
  { surface_view_iterator tmp{*this}; --*this; return tmp; }

  constexpr
  surface_view_iterator &
  operator+=(
      difference_type n)
  noexcept
  { this->m_ptr += n; return *this; }

  constexpr
  surface_view_iterator &
  operator-=(
      difference_type n)
  noexcept
  { this->m_ptr -= n; return *this; }

  friend constexpr
  surface_view_iterator
  operator+(
      surface_view_iterator it,
      difference_type       n)
  noexcept
  { it += n; return it; }

  friend constexpr
  surface_view_iterator
  operator+(
      difference_type       n,
      surface_view_iterator it)
  noexcept
  { it += n; return it; }

  friend constexpr
  surface_view_iterator
  operator-(
      surface_view_iterator it,
      difference_type       n)
  noexcept
  { it -= n; return it; }

  friend constexpr
  difference_type
  operator-(
      surface_view_iterator lhs,
      surface_view_iterator rhs)
  noexcept
  { return lhs.m_ptr - rhs.m_ptr; }
};

} // namespace detail::surface


template<
    typename Surface = surface>
requires
    std::same_as<Surface, surface>
 || std::same_as<Surface, surface const>
class surface_view
  : public std::ranges::view_interface<surface_view<Surface>>
{
  template<
      detail::surface::basic_surface_policy>
  friend class detail::surface::basic_surface;

  using surface_type
  = Surface;

private:
  static constexpr
  bool
  s_not_const{!std::is_const_v<surface_type>};

public:
  using size_type       = std::size_t;
  using reference       = surface_reference<surface_type>;
  using const_reference = surface_reference<surface_type const>;
  using iterator        = detail::surface::surface_view_iterator<surface_type>;
  using const_iterator  = detail::surface::surface_view_iterator<surface_type const>;
  using value_type      = reference;

private:
  SDL_Surface **m_ptr;
  std::size_t   m_size;
  std::uint8_t  m_skip;

private:
  surface_view(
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
  surface_view(
      surface_view const &)
  = delete;

  constexpr
  surface_view(
      surface_view &&other)
  noexcept
    : m_ptr {}
    , m_size{}
    , m_skip{}
  { this->swap(other); }

  ~surface_view()
  noexcept
  { SDL_free(this->m_ptr); }

  surface_view &
  operator=(
      surface_view const &)
  = delete;

  surface_view &
  operator=(
      surface_view &&other)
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
      surface_view &other)
  noexcept
  {
    std::swap(this->m_ptr , other.m_ptr);
    std::swap(this->m_size, other.m_size);
    std::swap(this->m_skip, other.m_skip);
  }

  friend constexpr
  void
  swap(
      surface_view &lhs,
      surface_view &rhs)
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


namespace detail::surface
{
template<
    basic_surface_policy Policy>
[[nodiscard]]
sdl::surface_view<>
basic_surface<Policy>
  ::images()
requires
    basic_surface::s_not_const
{ return sdl::surface_view<>{this->m_ptr, false}; }

template<
    basic_surface_policy Policy>
[[nodiscard]]
sdl::surface_view<sdl::surface const>
basic_surface<Policy>
  ::images() const
{ return sdl::surface_view<sdl::surface const>{this->m_ptr, false}; }

template<
    basic_surface_policy Policy>
[[nodiscard]]
sdl::surface_view<>
basic_surface<Policy>
  ::alternatives()
requires
    basic_surface::s_not_const
{ return sdl::surface_view<>{this->m_ptr, true}; }

template<
    basic_surface_policy Policy>
[[nodiscard]]
sdl::surface_view<sdl::surface const>
basic_surface<Policy>
  ::alternatives() const
{ return sdl::surface_view<sdl::surface const>{this->m_ptr, true}; }


} // namespace detail::surface
} // namespace sdl

#endif // SDLPP_SURFACE_HPP
