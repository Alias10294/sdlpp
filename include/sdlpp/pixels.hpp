#ifndef SDLPP_PIXELS_HPP
#define SDLPP_PIXELS_HPP

#include <SDL3/SDL_pixels.h>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>
#include "std/vector.hpp"
#include "error.hpp"

namespace sdl
{
template<
    typename Clr>
requires
    std::same_as<Clr, SDL_Color >
 || std::same_as<Clr, SDL_FColor>
class basic_color
  : public Clr
{
  using base_type
  = Clr;

public:
  using value_type
  = decltype(base_type::r);

  static constexpr value_type min{0};
  static constexpr value_type max{std::same_as<base_type, SDL_Color> ? value_type{255} : value_type{1}};

public:
  constexpr
  basic_color()
  noexcept
    : base_type{}
  { }

  constexpr
  basic_color(
      base_type const &other)
  noexcept
    : base_type{
          .r{other.base_type::r},
          .g{other.base_type::g},
          .b{other.base_type::b},
          .a{other.base_type::a}}
  { }

  constexpr
  basic_color(
      base_type &&other)
  noexcept
    : base_type{
          .r{other.base_type::r},
          .g{other.base_type::g},
          .b{other.base_type::b},
          .a{other.base_type::a}}
  { }

  constexpr
  basic_color(
      value_type r,
      value_type g,
      value_type b,
      value_type a = max)
  noexcept
    : base_type{r, g, b, a}
  { }

  constexpr
  basic_color &
  operator=(
      base_type const &other)
  noexcept
  {
    base_type::r = other.base_type::r;
    base_type::g = other.base_type::g;
    base_type::b = other.base_type::b;
    base_type::a = other.base_type::a;

    return *this;
  }


  [[nodiscard]] constexpr
  bool
  operator==(
      base_type const &other) const
  noexcept
  {
    return base_type::r == other.base_type::r
        && base_type::g == other.base_type::g
        && base_type::b == other.base_type::b
        && base_type::a == other.base_type::a;
  }

  [[nodiscard]] constexpr
  bool
  operator==(
      basic_color const &other) const
  noexcept
  { return *this == static_cast<base_type const &>(other); }

  constexpr
  void
  swap(
      basic_color &other)
  noexcept
  {
    using std::swap;

    swap(
        static_cast<base_type &>(*this),
        static_cast<base_type &>(other));
  }

  friend constexpr
  void
  swap(
      basic_color &lhs,
      basic_color &rhs)
  noexcept
  { lhs.swap(rhs); }


  [[nodiscard]] constexpr
  value_type
  r() const
  noexcept
  { return base_type::r; }

  constexpr
  basic_color &
  r(
      value_type val)
  noexcept
  { base_type::r = val; return *this; }

  [[nodiscard]] constexpr
  value_type
  red() const
  noexcept
  { return this->r(); }

  constexpr
  basic_color &
  red(
      value_type val)
  noexcept
  { return this->r(val); }


  [[nodiscard]] constexpr
  value_type
  g() const
  noexcept
  { return base_type::g; }

  constexpr
  basic_color &
  g(
      value_type val)
  noexcept
  { base_type::g = val; return *this; }

  [[nodiscard]] constexpr
  value_type
  green() const
  noexcept
  { return this->g(); }

  constexpr
  basic_color &
  green(
      value_type val)
  noexcept
  { return this->g(val); }


  [[nodiscard]] constexpr
  value_type
  b() const
  noexcept
  { return base_type::b; }

  constexpr
  basic_color &
  b(
      value_type val)
  noexcept
  { base_type::b = val; return *this; }

  [[nodiscard]] constexpr
  value_type
  blue() const
  noexcept
  { return this->b(); }

  constexpr
  basic_color &
  blue(
      value_type val)
  noexcept
  { return this->b(val); }


  [[nodiscard]] constexpr
  value_type
  a() const
  noexcept
  { return base_type::a; }

  constexpr
  basic_color &
  a(
      value_type val)
  noexcept
  { base_type::a = val; return *this; }

  [[nodiscard]] constexpr
  value_type
  alpha() const
  noexcept
  { return this->a(); }

  constexpr
  basic_color &
  alpha(
      value_type val)
  noexcept
  { return this->a(val); }
};

using color  = basic_color<SDL_Color>;
using fcolor = basic_color<SDL_FColor>;


class color_palette;


template<
    typename Palette>
requires
    std::same_as<Palette, color_palette>
 || std::same_as<Palette, color_palette const>
class color_palette_view;


namespace detail::pixels
{
template<
    typename Palette>
requires
    std::same_as<Palette, color_palette>
 || std::same_as<Palette, color_palette const>
class palette_iterator;


template<
    typename Palette>
requires
    std::same_as<Palette, color_palette>
 || std::same_as<Palette, color_palette const>
class palette_reference
{
  friend class palette_reference<color_palette>;
  friend class palette_reference<color_palette const>;

  friend class palette_iterator<color_palette>;
  friend class palette_iterator<color_palette const>;

  friend class sdl::color_palette;

  friend class sdl::color_palette_view<color_palette>;
  friend class sdl::color_palette_view<color_palette const>;

private:
  using palette_type
  = Palette;

  static constexpr
  bool
  s_is_const{std::is_const_v<palette_type>};

  using base_palette_type
  = std::conditional_t<
      s_is_const,
      SDL_Palette const,
      SDL_Palette>;

public:
  using value_type
  = std::uint8_t;

  static constexpr value_type min{color::min};
  static constexpr value_type max{color::max};

private:
  base_palette_type *m_ptr;
  int                m_idx;

private:
  constexpr
  palette_reference(
      base_palette_type *ptr,
      int                idx)
  noexcept
    : m_ptr{ptr}
    , m_idx{idx}
  { }


  [[nodiscard]] constexpr
  SDL_Color const &
  get() const
  noexcept
  { return this->m_ptr->colors[this->m_idx]; }


  constexpr
  palette_reference
  set(
      SDL_Color clr) const
  noexcept
  requires
      (!s_is_const)
  {
    SDL_SetPaletteColors(this->m_ptr, &clr, this->m_idx, 1);
    return *this;
  }

public:
  constexpr
  palette_reference(
      palette_reference const &)
  noexcept
  = default;

  constexpr
  palette_reference(
      palette_reference<sdl::color_palette> const &other)
  noexcept
  requires
      s_is_const
    : m_ptr{other.m_ptr}
    , m_idx{other.m_idx}
  { }


  constexpr
  palette_reference
  operator=(
      palette_reference other) const
  noexcept
  requires
      (!s_is_const)
  { return set(other.get()); }

  constexpr
  palette_reference
  operator=(
      SDL_Color clr) const
  noexcept
  requires
      (!s_is_const)
  { return set(clr); }


  template<
      typename P>
  [[nodiscard]] constexpr
  bool
  operator==(
      palette_reference<P> other) const
  noexcept
  {
    return this->r() == other.r()
        && this->g() == other.g()
        && this->b() == other.b()
        && this->a() == other.a();
  }

  [[nodiscard]] constexpr
  bool
  operator==(
      SDL_Color clr) const
  noexcept
  {
    return this->r() == clr.r
        && this->g() == clr.g
        && this->b() == clr.b
        && this->a() == clr.a;
  }

  [[nodiscard]] constexpr
  bool
  operator==(
      color clr) const
  noexcept
  { return *this == static_cast<SDL_Color>(clr); }


  [[nodiscard]] constexpr
  operator color() const
  noexcept
  { return color{this->get()}; }


  constexpr
  void
  swap(
      palette_reference other) const
  noexcept
  requires
      (!s_is_const)
  { color const tmp{*this}; *this = other; other = tmp; }

  friend constexpr
  void
  swap(
      palette_reference lhs,
      palette_reference rhs)
  noexcept
  requires
      (!s_is_const)
  { lhs.swap(rhs); }


  [[nodiscard]] constexpr
  std::uint8_t
  r() const
  noexcept
  { return this->get().r; }

  constexpr
  palette_reference
  r(
      std::uint8_t val) const
  noexcept
  requires
      (!s_is_const)
  { return this->set(color{this->get()}.r(val)); }

  [[nodiscard]] constexpr
  std::uint8_t
  red() const
  noexcept
  { return this->r(); }

  constexpr
  palette_reference
  red(
      std::uint8_t val) const
  noexcept
  requires
      (!s_is_const)
  { return this->r(val); }


  [[nodiscard]] constexpr
  std::uint8_t
  g() const
  noexcept
  { return this->get().g; }

  constexpr
  palette_reference
  g(
      std::uint8_t val) const
  noexcept
  requires
      (!s_is_const)
  { return this->set(color{this->get()}.g(val)); }

  [[nodiscard]] constexpr
  std::uint8_t
  green() const
  noexcept
  { return this->g(); }

  constexpr
  palette_reference
  green(
      std::uint8_t val) const
  noexcept
  requires
      (!s_is_const)
  { return this->g(val); }


  [[nodiscard]] constexpr
  std::uint8_t
  b() const
  noexcept
  { return this->get().b; }

  constexpr
  palette_reference
  b(
      std::uint8_t val) const
  noexcept
  requires
      (!s_is_const)
  { return this->set(color{this->get()}.b(val)); }

  [[nodiscard]] constexpr
  std::uint8_t
  blue() const
  noexcept
  { return this->b(); }

  constexpr
  palette_reference
  blue(
      std::uint8_t val) const
  noexcept
  requires
      (!s_is_const)
  { return this->b(val); }


  [[nodiscard]] constexpr
  std::uint8_t
  a() const
  noexcept
  { return this->get().a; }

  constexpr
  palette_reference
  a(
      std::uint8_t val) const
  noexcept
  requires
      (!s_is_const)
  { return this->set(color{this->get()}.a(val)); }

  [[nodiscard]] constexpr
  std::uint8_t
  alpha() const
  noexcept
  { return this->a(); }

  constexpr
  palette_reference
  alpha(
      std::uint8_t val) const
  noexcept
  requires
      (!s_is_const)
  { return this->a(val); }
};


template<
    typename Palette>
requires
    std::same_as<Palette, color_palette>
 || std::same_as<Palette, color_palette const>
class palette_iterator
{
  friend class palette_iterator<color_palette>;
  friend class palette_iterator<color_palette const>;

  friend class sdl::color_palette;

  friend class sdl::color_palette_view<color_palette>;
  friend class sdl::color_palette_view<color_palette const>;

private:
  using palette_type
  = Palette;

  static constexpr
  bool
  s_is_const{std::is_const_v<palette_type>};

  using base_palette_type
  = std::conditional_t<
      s_is_const,
      SDL_Palette const,
      SDL_Palette>;

public:
  using iterator_category = std::input_iterator_tag;
  using iterator_concept  = std::random_access_iterator_tag;
  using value_type        = color;
  using difference_type   = int;
  using reference         = detail::pixels::palette_reference<palette_type>;

  class pointer
  {
  public:
    reference ref;

  public:
    constexpr
    reference const *
    operator->() const
    noexcept
    { return std::addressof(ref); }
  };

private:
  base_palette_type *m_ptr;
  difference_type    m_idx;

private:
  constexpr
  palette_iterator(
      base_palette_type *ptr,
      difference_type    idx)
  noexcept
    : m_ptr{ptr}
    , m_idx{idx}
  { }

public:
  constexpr
  palette_iterator()
  noexcept
    : m_ptr{nullptr}
    , m_idx{0}
  { }

  constexpr
  palette_iterator(
      palette_iterator const &)
  = default;

  constexpr
  palette_iterator(
      palette_iterator &&)
  = default;

  constexpr
  palette_iterator(
      palette_iterator<sdl::color_palette> const &other)
  noexcept
  requires
      s_is_const
    : palette_iterator{
          other.m_ptr,
          other.m_idx}
  { }


  constexpr palette_iterator &operator=(palette_iterator const &) = default;
  constexpr palette_iterator &operator=(palette_iterator &&)      = default;


  [[nodiscard]] friend constexpr bool operator== (palette_iterator const &, palette_iterator const &) = default;
  [[nodiscard]] friend constexpr auto operator<=>(palette_iterator const &, palette_iterator const &) = default;


  friend constexpr
  color
  iter_move(
      palette_iterator it)
  noexcept
  { return static_cast<color>(*it); }

  friend constexpr
  void
  iter_swap(
      palette_iterator lhs,
      palette_iterator rhs)
  noexcept
  requires
      (!s_is_const)
  { using std::swap; swap(*lhs, *rhs); }


  constexpr
  reference
  operator*() const
  noexcept
  { return reference{this->m_ptr, this->m_idx}; }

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
  palette_iterator &
  operator++()
  noexcept
  { ++this->m_idx; return *this; }

  constexpr
  palette_iterator
  operator++(int)
  noexcept
  { palette_iterator tmp{*this}; ++*this; return tmp; }

  constexpr
  palette_iterator &
  operator--()
  noexcept
  { --this->m_idx; return *this; }

  constexpr
  palette_iterator
  operator--(int)
  noexcept
  { palette_iterator tmp{*this}; --*this; return tmp; }

  constexpr
  palette_iterator &
  operator+=(
      difference_type n)
  noexcept
  { this->m_idx += n; return *this; }

  constexpr
  palette_iterator &
  operator-=(
      difference_type n)
  noexcept
  { this->m_idx -= n; return *this; }

  friend constexpr
  palette_iterator
  operator+(
      palette_iterator it,
      difference_type  n)
  noexcept
  { it += n; return it; }

  friend constexpr
  palette_iterator
  operator+(
      difference_type  n,
      palette_iterator it)
  noexcept
  { it += n; return it; }

  friend constexpr
  palette_iterator
  operator-(
      palette_iterator it,
      difference_type  n)
  noexcept
  { it -= n; return it; }

  friend constexpr
  difference_type
  operator-(
      palette_iterator lhs,
      palette_iterator rhs)
  noexcept
  { return lhs.m_idx - rhs.m_idx; }
};

} // namespace detail::pixels


class color_palette
{
  friend color_palette_view<color_palette>;
  friend color_palette_view<color_palette const>;

public:
  using size_type       = std::size_t;
  using value_type      = color;
  using reference       = detail::pixels::palette_reference<color_palette>;
  using const_reference = detail::pixels::palette_reference<color_palette const>;
  using iterator        = detail::pixels::palette_iterator <color_palette>;
  using const_iterator  = detail::pixels::palette_iterator <color_palette const>;

private:
  SDL_Palette *m_ptr;

public:
  constexpr
  color_palette(
      color_palette const &)
  = delete;

  constexpr
  color_palette(
      color_palette &&other)
  noexcept
    : m_ptr{std::exchange(other.m_ptr, nullptr)}
  { }

  explicit
  color_palette(
      int ncolors)
    : m_ptr{SDL_CreatePalette(ncolors)}
  {
    if (!this->m_ptr)
      throw sdl::error{};
  }

  template<
      typename ...Clrs>
  color_palette(
      Clrs &&...clrs)
  requires
      (sizeof...(Clrs) >  0)
   && (std::in_range<int>(sizeof...(Clrs)))
   && (... && std::convertible_to<Clrs, SDL_Color>)
    : color_palette{static_cast<int>(sizeof...(Clrs))}
  {
    constexpr std::size_t     sz {sizeof...(Clrs)};
    std::array<SDL_Color, sz> arr{std::forward<Clrs>(clrs)...};

    SDL_SetPaletteColors(this->m_ptr, arr.data(), 0, static_cast<int>(sz));
  }

  ~color_palette()
  noexcept
  { SDL_DestroyPalette(this->m_ptr); }


  constexpr
  color_palette &
  operator=(
      color_palette const &)
  = delete;

  constexpr
  color_palette &
  operator=(
      color_palette &&other)
  noexcept
  {
    if (this == &other)
      return *this;

    SDL_DestroyPalette(this->m_ptr);
    this->m_ptr = std::exchange(other.m_ptr, nullptr);

    return *this;
  }

  constexpr
  void
  swap(
      color_palette &other)
  noexcept
  { using std::swap; swap(this->m_ptr, other.m_ptr); }

  friend constexpr
  void
  swap(
      color_palette &lhs,
      color_palette &rhs)
  noexcept
  { lhs.swap(rhs); }


  [[nodiscard]] constexpr
  size_type
  size() const
  noexcept
  { return this->m_ptr ? this->m_ptr->ncolors : 0; }

  [[nodiscard]] constexpr
  bool
  empty() const
  noexcept
  { return this->m_ptr == nullptr; }


  [[nodiscard]] constexpr iterator       begin () noexcept       { return iterator      {this->m_ptr, 0}; }
  [[nodiscard]] constexpr const_iterator begin () const noexcept { return const_iterator{this->m_ptr, 0}; }
  [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return this->begin(); }

  [[nodiscard]] constexpr iterator       end () noexcept       { return iterator      {this->m_ptr, static_cast<int>(this->size())}; }
  [[nodiscard]] constexpr const_iterator end () const noexcept { return const_iterator{this->m_ptr, static_cast<int>(this->size())}; }
  [[nodiscard]] constexpr const_iterator cend() const noexcept { return this->end(); }


  [[nodiscard]] constexpr reference       operator[](size_type idx) noexcept       { return reference      {this->m_ptr, static_cast<int>(idx)}; }
  [[nodiscard]] constexpr const_reference operator[](size_type idx) const noexcept { return const_reference{this->m_ptr, static_cast<int>(idx)}; }

  [[nodiscard]] constexpr reference       front() noexcept       { return (*this)[0]; }
  [[nodiscard]] constexpr const_reference front() const noexcept { return (*this)[0]; }

  [[nodiscard]] constexpr reference       back() noexcept       { return (*this)[this->size() - 1]; }
  [[nodiscard]] constexpr const_reference back() const noexcept { return (*this)[this->size() - 1]; }

  [[nodiscard]] constexpr
  reference
  at(
      size_type idx)
  {
    if (idx >= this->size())
      throw std::out_of_range{"at"};

    return operator[](idx);
  }

  [[nodiscard]] constexpr
  const_reference
  at(
      size_type idx) const
  {
    if (idx >= this->size())
      throw std::out_of_range{"at"};

    return operator[](idx);
  }


  // TODO: fill (or copy ?)
};


template<
    typename Palette>
requires
    std::same_as<Palette, color_palette>
 || std::same_as<Palette, color_palette const>
class color_palette_view
{
  friend class color_palette_view<color_palette>;
  friend class color_palette_view<color_palette const>;

  using palette_type
  = Palette;

  static constexpr
  bool
  s_is_const{std::is_const_v<palette_type>};

  using base_palette_type
  = std::conditional_t<
      s_is_const,
      SDL_Palette const,
      SDL_Palette>;

public:
  using size_type       = std::size_t;
  using value_type      = color;
  using reference       = detail::pixels::palette_reference<palette_type>;
  using const_reference = detail::pixels::palette_reference<palette_type const>;
  using iterator        = detail::pixels::palette_iterator <palette_type>;
  using const_iterator  = detail::pixels::palette_iterator <palette_type const>;

private:
  base_palette_type *m_ptr;

private:
  constexpr explicit
  color_palette_view(
      base_palette_type *ptr)
  noexcept
    : m_ptr{ptr}
  { }

public:
  constexpr color_palette_view(color_palette_view const &)  = default;
  constexpr color_palette_view(color_palette_view &&)       = default;
  constexpr color_palette_view(color_palette_view const &&) = delete;

  constexpr explicit
  color_palette_view(
      color_palette_view<color_palette> const &other)
  noexcept
  requires
      s_is_const
    : color_palette_view{other.m_ptr}
  { }

  constexpr explicit
  color_palette_view(
      palette_type &palette)
  noexcept
    : color_palette_view{palette.m_ptr}
  {
    if (!this->m_ptr)
      throw std::invalid_argument{"palette"};
  }


  constexpr color_palette_view &operator=(color_palette_view const &) = default;
  constexpr color_palette_view &operator=(color_palette_view &&)      = default;

  constexpr
  void
  swap(
      color_palette_view &other)
  noexcept
  { using std::swap; swap(this->m_ptr, other.m_ptr); }

  friend constexpr
  void
  swap(
      color_palette_view &lhs,
      color_palette_view &rhs)
  noexcept
  { lhs.swap(rhs); }


  [[nodiscard]] constexpr
  size_type
  size() const
  noexcept
  { return this->m_ptr->ncolors; }

  [[nodiscard]] constexpr
  bool
  empty() const
  noexcept
  { return this->size() == 0; }


  [[nodiscard]] constexpr iterator       begin () const noexcept { return iterator      {this->m_ptr, 0}; }
  [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return const_iterator{this->m_ptr, 0}; }

  [[nodiscard]] constexpr iterator       end () const noexcept { return iterator      {this->m_ptr, this->m_ptr->ncolors}; }
  [[nodiscard]] constexpr const_iterator cend() const noexcept { return const_iterator{this->m_ptr, this->m_ptr->ncolors}; }


  [[nodiscard]] constexpr
  reference
  operator[](
      size_type idx) const
  noexcept
  { return reference{this->m_ptr, static_cast<int>(idx)}; }

  [[nodiscard]] constexpr
  reference
  front() const
  noexcept
  { return (*this)[0]; }

  [[nodiscard]] constexpr
  reference
  back() const
  noexcept
  { return (*this)[this->size() - 1]; }

  [[nodiscard]] constexpr
  reference
  at(
      size_type idx) const
  {
    if (idx >= this->size())
      throw std::out_of_range{"at"};

    return (*this)[idx];
  }


  // TODO: fill (or copy ?)
};


class pixel_format
{
public:
  enum class type
    : std::underlying_type_t<SDL_PixelType>
  {
    index1   = SDL_PIXELTYPE_INDEX1,
    index4   = SDL_PIXELTYPE_INDEX4,
    index8   = SDL_PIXELTYPE_INDEX8,
    packed8  = SDL_PIXELTYPE_PACKED8,
    packed16 = SDL_PIXELTYPE_PACKED16,
    packed32 = SDL_PIXELTYPE_PACKED32,
    arrayu8  = SDL_PIXELTYPE_ARRAYU8,
    arrayu16 = SDL_PIXELTYPE_ARRAYU16,
    arrayu32 = SDL_PIXELTYPE_ARRAYU32,
    arrayf16 = SDL_PIXELTYPE_ARRAYF16,
    arrayf32 = SDL_PIXELTYPE_ARRAYF32,
    index2   = SDL_PIXELTYPE_INDEX2
  };

  enum class value
    : std::underlying_type_t<SDL_PixelFormat>
  {
    index1lsb    = SDL_PIXELFORMAT_INDEX1LSB,
    index1msb    = SDL_PIXELFORMAT_INDEX1MSB,
    index2lsb    = SDL_PIXELFORMAT_INDEX2LSB,
    index2msb    = SDL_PIXELFORMAT_INDEX2MSB,
    index4lsb    = SDL_PIXELFORMAT_INDEX4LSB,
    index4msb    = SDL_PIXELFORMAT_INDEX4MSB,
    index8       = SDL_PIXELFORMAT_INDEX8,
    rgb332       = SDL_PIXELFORMAT_RGB332,
    xrgb4444     = SDL_PIXELFORMAT_XRGB4444,
    xbgr4444     = SDL_PIXELFORMAT_XBGR4444,
    xrgb1555     = SDL_PIXELFORMAT_XRGB1555,
    xbgr1555     = SDL_PIXELFORMAT_XBGR1555,
    argb4444     = SDL_PIXELFORMAT_ARGB4444,
    rgba4444     = SDL_PIXELFORMAT_RGBA4444,
    abgr4444     = SDL_PIXELFORMAT_ABGR4444,
    bgra4444     = SDL_PIXELFORMAT_BGRA4444,
    argb1555     = SDL_PIXELFORMAT_ARGB1555,
    rgba5551     = SDL_PIXELFORMAT_RGBA5551,
    abgr1555     = SDL_PIXELFORMAT_ABGR1555,
    bgra5551     = SDL_PIXELFORMAT_BGRA5551,
    rgb565       = SDL_PIXELFORMAT_RGB565,
    bgr565       = SDL_PIXELFORMAT_BGR565,
    rgb24        = SDL_PIXELFORMAT_RGB24,
    bgr24        = SDL_PIXELFORMAT_BGR24,
    xrgb8888     = SDL_PIXELFORMAT_XRGB8888,
    rgbx8888     = SDL_PIXELFORMAT_RGBX8888,
    xbgr8888     = SDL_PIXELFORMAT_XBGR8888,
    bgrx8888     = SDL_PIXELFORMAT_BGRX8888,
    argb8888     = SDL_PIXELFORMAT_ARGB8888,
    rgba8888     = SDL_PIXELFORMAT_RGBA8888,
    abgr8888     = SDL_PIXELFORMAT_ABGR8888,
    bgra8888     = SDL_PIXELFORMAT_BGRA8888,
    xrgb2101010  = SDL_PIXELFORMAT_XRGB2101010,
    xbgr2101010  = SDL_PIXELFORMAT_XBGR2101010,
    argb2101010  = SDL_PIXELFORMAT_ARGB2101010,
    abgr2101010  = SDL_PIXELFORMAT_ABGR2101010,
    rgb48        = SDL_PIXELFORMAT_RGB48,
    bgr48        = SDL_PIXELFORMAT_BGR48,
    rgba64       = SDL_PIXELFORMAT_RGBA64,
    argb64       = SDL_PIXELFORMAT_ARGB64,
    bgra64       = SDL_PIXELFORMAT_BGRA64,
    abgr64       = SDL_PIXELFORMAT_ABGR64,
    rgb48f       = SDL_PIXELFORMAT_RGB48_FLOAT,
    bgr48f       = SDL_PIXELFORMAT_BGR48_FLOAT,
    rgba64f      = SDL_PIXELFORMAT_RGBA64_FLOAT,
    argb64f      = SDL_PIXELFORMAT_ARGB64_FLOAT,
    bgra64f      = SDL_PIXELFORMAT_BGRA64_FLOAT,
    abgr64f      = SDL_PIXELFORMAT_ABGR64_FLOAT,
    rgb96f       = SDL_PIXELFORMAT_RGB96_FLOAT,
    bgr96f       = SDL_PIXELFORMAT_BGR96_FLOAT,
    rgba128f     = SDL_PIXELFORMAT_RGBA128_FLOAT,
    argb128f     = SDL_PIXELFORMAT_ARGB128_FLOAT,
    bgra128f     = SDL_PIXELFORMAT_BGRA128_FLOAT,
    abgr128f     = SDL_PIXELFORMAT_ABGR128_FLOAT,
    yv12         = SDL_PIXELFORMAT_YV12,
    iyuv         = SDL_PIXELFORMAT_IYUV,
    yuy2         = SDL_PIXELFORMAT_YUY2,
    uyvy         = SDL_PIXELFORMAT_UYVY,
    yvyu         = SDL_PIXELFORMAT_YVYU,
    nv12         = SDL_PIXELFORMAT_NV12,
    nv21         = SDL_PIXELFORMAT_NV21,
    p010         = SDL_PIXELFORMAT_P010,
    external_oes = SDL_PIXELFORMAT_EXTERNAL_OES,
    mjpg         = SDL_PIXELFORMAT_MJPG,
    rgba32       = SDL_PIXELFORMAT_RGBA32,
    argb32       = SDL_PIXELFORMAT_ARGB32,
    bgra32       = SDL_PIXELFORMAT_BGRA32,
    abgr32       = SDL_PIXELFORMAT_ABGR32,
    rgbx32       = SDL_PIXELFORMAT_RGBX32,
    xrgb32       = SDL_PIXELFORMAT_XRGB32,
    bgrx32       = SDL_PIXELFORMAT_BGRX32,
    xbgr32       = SDL_PIXELFORMAT_XBGR32
  };

  enum class array_order
    : std::underlying_type_t<SDL_ArrayOrder>
  {
    rgb  = SDL_ARRAYORDER_RGB,
    rgba = SDL_ARRAYORDER_RGBA,
    argb = SDL_ARRAYORDER_ARGB,
    bgr  = SDL_ARRAYORDER_BGR,
    bgra = SDL_ARRAYORDER_BGRA,
    abgr = SDL_ARRAYORDER_ABGR
  };

  enum class bitmap_order
    : std::underlying_type_t<SDL_BitmapOrder>
  {
    lsb = SDL_BITMAPORDER_4321,
    msb = SDL_BITMAPORDER_1234
  };

  enum class packed_layout
    : std::underlying_type_t<SDL_PackedLayout>
  {
    _332     = SDL_PACKEDLAYOUT_332,
    _4444    = SDL_PACKEDLAYOUT_4444,
    _1555    = SDL_PACKEDLAYOUT_1555,
    _5551    = SDL_PACKEDLAYOUT_5551,
    _565     = SDL_PACKEDLAYOUT_565,
    _8888    = SDL_PACKEDLAYOUT_8888,
    _2101010 = SDL_PACKEDLAYOUT_2101010,
    _1010102 = SDL_PACKEDLAYOUT_1010102
  };

  enum class packed_order
    : std::underlying_type_t<SDL_PackedOrder>
  {
    xrgb = SDL_PACKEDORDER_XRGB,
    rgbx = SDL_PACKEDORDER_RGBX,
    argb = SDL_PACKEDORDER_ARGB,
    rgba = SDL_PACKEDORDER_RGBA,
    xbgr = SDL_PACKEDORDER_XBGR,
    bgrx = SDL_PACKEDORDER_BGRX,
    abgr = SDL_PACKEDORDER_ABGR,
    bgra = SDL_PACKEDORDER_BGRA
  };

  class details
  {
    friend pixel_format;

  private:
    class component_details
    {
      friend details;

    private:
      std::uint32_t m_mask;
      std::uint8_t  m_bits;
      std::uint8_t  m_shift;

    private:
      constexpr
      component_details(
          std::uint32_t mask,
          std::uint8_t  bits,
          std::uint8_t  shift)
      noexcept
        : m_mask {mask}
        , m_bits {bits}
        , m_shift{shift}
      { }

    public:
      [[nodiscard]] constexpr auto mask () const noexcept { return this->m_mask; }
      [[nodiscard]] constexpr auto bits () const noexcept { return this->m_bits; }
      [[nodiscard]] constexpr auto shift() const noexcept { return this->m_shift; }
    };

  private:
    SDL_PixelFormatDetails const *m_ptr;

  private:
    constexpr
    details(
        SDL_PixelFormatDetails const *ptr)
    noexcept
      : m_ptr{ptr}
    { }

  public:
    [[nodiscard]] constexpr
    auto
    red() const
    noexcept
    { return component_details{this->m_ptr->Rmask, this->m_ptr->Rbits, this->m_ptr->Rshift}; }

    [[nodiscard]] constexpr
    auto
    green() const
    noexcept
    { return component_details{this->m_ptr->Gmask, this->m_ptr->Gbits, this->m_ptr->Gshift}; }

    [[nodiscard]] constexpr
    auto
    blue() const
    noexcept
    { return component_details{this->m_ptr->Bmask, this->m_ptr->Bbits, this->m_ptr->Bshift}; }

    [[nodiscard]] constexpr
    auto
    alpha() const
    noexcept
    { return component_details{this->m_ptr->Amask, this->m_ptr->Abits, this->m_ptr->Ashift}; }
  };


  static pixel_format const index1lsb;
  static pixel_format const index1msb;
  static pixel_format const index2lsb;
  static pixel_format const index2msb;
  static pixel_format const index4lsb;
  static pixel_format const index4msb;
  static pixel_format const index8;
  static pixel_format const rgb332;
  static pixel_format const xrgb4444;
  static pixel_format const xbgr4444;
  static pixel_format const xrgb1555;
  static pixel_format const xbgr1555;
  static pixel_format const argb4444;
  static pixel_format const rgba4444;
  static pixel_format const abgr4444;
  static pixel_format const bgra4444;
  static pixel_format const argb1555;
  static pixel_format const rgba5551;
  static pixel_format const abgr1555;
  static pixel_format const bgra5551;
  static pixel_format const rgb565;
  static pixel_format const bgr565;
  static pixel_format const rgb24;
  static pixel_format const bgr24;
  static pixel_format const xrgb8888;
  static pixel_format const rgbx8888;
  static pixel_format const xbgr8888;
  static pixel_format const bgrx8888;
  static pixel_format const argb8888;
  static pixel_format const rgba8888;
  static pixel_format const abgr8888;
  static pixel_format const bgra8888;
  static pixel_format const xrgb2101010;
  static pixel_format const xbgr2101010;
  static pixel_format const argb2101010;
  static pixel_format const abgr2101010;
  static pixel_format const rgb48;
  static pixel_format const bgr48;
  static pixel_format const rgba64;
  static pixel_format const argb64;
  static pixel_format const bgra64;
  static pixel_format const abgr64;
  static pixel_format const rgb48f;
  static pixel_format const bgr48f;
  static pixel_format const rgba64f;
  static pixel_format const argb64f;
  static pixel_format const bgra64f;
  static pixel_format const abgr64f;
  static pixel_format const rgb96f;
  static pixel_format const bgr96f;
  static pixel_format const rgba128f;
  static pixel_format const argb128f;
  static pixel_format const bgra128f;
  static pixel_format const abgr128f;
  static pixel_format const yv12;
  static pixel_format const iyuv;
  static pixel_format const yuy2;
  static pixel_format const uyvy;
  static pixel_format const yvyu;
  static pixel_format const nv12;
  static pixel_format const nv21;
  static pixel_format const p010;
  static pixel_format const external_oes;
  static pixel_format const mjpg;
  static pixel_format const rgba32;
  static pixel_format const argb32;
  static pixel_format const bgra32;
  static pixel_format const abgr32;
  static pixel_format const rgbx32;
  static pixel_format const xrgb32;
  static pixel_format const bgrx32;
  static pixel_format const xbgr32;

private:
  value m_val;

private:
  [[nodiscard]] constexpr
  SDL_PixelFormat
  m_base() const
  noexcept
  { return static_cast<SDL_PixelFormat>(this->m_val); }

public:
  constexpr
  pixel_format(
      value val)
  noexcept
    : m_val{val}
  { }

  [[nodiscard]] constexpr
  bool
  operator==(
      pixel_format const &) const
  noexcept
  = default;


  [[nodiscard]]
  std::string_view
  get_name() const
  noexcept
  { return std::string_view{SDL_GetPixelFormatName(this->m_base())}; }

  [[nodiscard]] constexpr
  value
  get_value() const
  noexcept
  { return this->m_val; }

  [[nodiscard]]
  details
  get_details() const
  {
    auto const res{SDL_GetPixelFormatDetails(this->m_base())};
    if (!res)
      throw sdl::error{};

    return res;
  }


  [[nodiscard]] constexpr
  bool
  is_10bit() const
  noexcept
  { return SDL_ISPIXELFORMAT_10BIT(this->m_base()); }

  [[nodiscard]] constexpr
  bool
  has_alpha() const
  noexcept
  { return SDL_ISPIXELFORMAT_ALPHA(this->m_base()); }

  [[nodiscard]] constexpr
  bool
  is_array() const
  noexcept
  { return SDL_ISPIXELFORMAT_ARRAY(this->m_base()); }

  [[nodiscard]] constexpr
  bool
  is_float() const
  noexcept
  { return SDL_ISPIXELFORMAT_FLOAT(this->m_base()); }

  [[nodiscard]] constexpr
  bool
  is_fourcc() const
  noexcept
  { return SDL_ISPIXELFORMAT_FOURCC(this->m_base()); }

  [[nodiscard]] constexpr
  bool
  is_indexed() const
  noexcept
  { return SDL_ISPIXELFORMAT_INDEXED(this->m_base()); }

  [[nodiscard]] constexpr
  bool
  is_packed() const
  noexcept
  { return SDL_ISPIXELFORMAT_PACKED(this->m_base()); }


  [[nodiscard]] constexpr
  std::optional<std::size_t>
  get_bits_per_pixel() const
  noexcept
  {
    if (this->is_fourcc())
      return std::nullopt;

    return SDL_BITSPERPIXEL(this->m_base());
  }

  [[nodiscard]] constexpr
  std::optional<std::size_t>
  get_bytes_per_pixel() const
  noexcept
  {
    if (this->is_fourcc())
      return std::nullopt;

    auto const res{SDL_BYTESPERPIXEL(this->m_base())};
    if (!res)
      return std::nullopt;

    return res;
  }

  [[nodiscard]] constexpr
  std::optional<type>
  get_type() const
  noexcept
  {
    if (this->is_fourcc())
      return std::nullopt;

    auto const t{SDL_PIXELTYPE(this->m_base())};
    if (t == SDL_PIXELTYPE_UNKNOWN)
      return std::nullopt;

    return static_cast<type>(t);
  }

  [[nodiscard]] constexpr
  std::optional<array_order>
  get_array_order() const
  noexcept
  {
    if (!this->is_array())
      return std::nullopt;

    return static_cast<array_order>(SDL_PIXELORDER(this->m_base()));
  }

  [[nodiscard]] constexpr
  std::optional<bitmap_order>
  get_bitmap_order() const
  noexcept
  {
    if (!this->is_indexed())
      return std::nullopt;

    auto const order{SDL_PIXELORDER(this->m_base())};
    if (order == SDL_BITMAPORDER_NONE)
      return std::nullopt;

    return static_cast<bitmap_order>(order);
  }

  [[nodiscard]] constexpr
  std::optional<packed_order>
  get_packed_order() const
  noexcept
  {
    if (!this->is_packed())
      return std::nullopt;

    return static_cast<packed_order>(SDL_PIXELORDER(this->m_base()));
  }

  [[nodiscard]] constexpr
  std::optional<packed_layout>
  get_packed_layout() const
  noexcept
  {
    if (!this->is_packed())
      return std::nullopt;

    return static_cast<packed_layout>(SDL_PIXELLAYOUT(this->m_base()));
  }

public:
  [[nodiscard]] static
  std::optional<pixel_format>
  for_masks(
      int           bpp,
      std::uint32_t rmask,
      std::uint32_t gmask,
      std::uint32_t bmask,
      std::uint32_t amask = 0)
  noexcept
  {
    auto const res{SDL_GetPixelFormatForMasks(
        bpp,
        rmask, gmask, bmask, amask)};
    if (res == SDL_PIXELFORMAT_UNKNOWN)
      return std::nullopt;

    return static_cast<value>(res);
  }
};

inline constexpr pixel_format pixel_format::index1lsb   {value::index1lsb};
inline constexpr pixel_format pixel_format::index1msb   {value::index1msb};
inline constexpr pixel_format pixel_format::index2lsb   {value::index2lsb};
inline constexpr pixel_format pixel_format::index2msb   {value::index2msb};
inline constexpr pixel_format pixel_format::index4lsb   {value::index4lsb};
inline constexpr pixel_format pixel_format::index4msb   {value::index4msb};
inline constexpr pixel_format pixel_format::index8      {value::index8};
inline constexpr pixel_format pixel_format::rgb332      {value::rgb332};
inline constexpr pixel_format pixel_format::xrgb4444    {value::xrgb4444};
inline constexpr pixel_format pixel_format::xbgr4444    {value::xbgr4444};
inline constexpr pixel_format pixel_format::xrgb1555    {value::xrgb1555};
inline constexpr pixel_format pixel_format::xbgr1555    {value::xbgr1555};
inline constexpr pixel_format pixel_format::argb4444    {value::argb4444};
inline constexpr pixel_format pixel_format::rgba4444    {value::rgba4444};
inline constexpr pixel_format pixel_format::abgr4444    {value::abgr4444};
inline constexpr pixel_format pixel_format::bgra4444    {value::bgra4444};
inline constexpr pixel_format pixel_format::argb1555    {value::argb1555};
inline constexpr pixel_format pixel_format::rgba5551    {value::rgba5551};
inline constexpr pixel_format pixel_format::abgr1555    {value::abgr1555};
inline constexpr pixel_format pixel_format::bgra5551    {value::bgra5551};
inline constexpr pixel_format pixel_format::rgb565      {value::rgb565};
inline constexpr pixel_format pixel_format::bgr565      {value::bgr565};
inline constexpr pixel_format pixel_format::rgb24       {value::rgb24};
inline constexpr pixel_format pixel_format::bgr24       {value::bgr24};
inline constexpr pixel_format pixel_format::xrgb8888    {value::xrgb8888};
inline constexpr pixel_format pixel_format::rgbx8888    {value::rgbx8888};
inline constexpr pixel_format pixel_format::xbgr8888    {value::xbgr8888};
inline constexpr pixel_format pixel_format::bgrx8888    {value::bgrx8888};
inline constexpr pixel_format pixel_format::argb8888    {value::argb8888};
inline constexpr pixel_format pixel_format::rgba8888    {value::rgba8888};
inline constexpr pixel_format pixel_format::abgr8888    {value::abgr8888};
inline constexpr pixel_format pixel_format::bgra8888    {value::bgra8888};
inline constexpr pixel_format pixel_format::xrgb2101010 {value::xrgb2101010};
inline constexpr pixel_format pixel_format::xbgr2101010 {value::xbgr2101010};
inline constexpr pixel_format pixel_format::argb2101010 {value::argb2101010};
inline constexpr pixel_format pixel_format::abgr2101010 {value::abgr2101010};
inline constexpr pixel_format pixel_format::rgb48       {value::rgb48};
inline constexpr pixel_format pixel_format::bgr48       {value::bgr48};
inline constexpr pixel_format pixel_format::rgba64      {value::rgba64};
inline constexpr pixel_format pixel_format::argb64      {value::argb64};
inline constexpr pixel_format pixel_format::bgra64      {value::bgra64};
inline constexpr pixel_format pixel_format::abgr64      {value::abgr64};
inline constexpr pixel_format pixel_format::rgb48f      {value::rgb48f};
inline constexpr pixel_format pixel_format::bgr48f      {value::bgr48f};
inline constexpr pixel_format pixel_format::rgba64f     {value::rgba64f};
inline constexpr pixel_format pixel_format::argb64f     {value::argb64f};
inline constexpr pixel_format pixel_format::bgra64f     {value::bgra64f};
inline constexpr pixel_format pixel_format::abgr64f     {value::abgr64f};
inline constexpr pixel_format pixel_format::rgb96f      {value::rgb96f};
inline constexpr pixel_format pixel_format::bgr96f      {value::bgr96f};
inline constexpr pixel_format pixel_format::rgba128f    {value::rgba128f};
inline constexpr pixel_format pixel_format::argb128f    {value::argb128f};
inline constexpr pixel_format pixel_format::bgra128f    {value::bgra128f};
inline constexpr pixel_format pixel_format::abgr128f    {value::abgr128f};
inline constexpr pixel_format pixel_format::yv12        {value::yv12};
inline constexpr pixel_format pixel_format::iyuv        {value::iyuv};
inline constexpr pixel_format pixel_format::yuy2        {value::yuy2};
inline constexpr pixel_format pixel_format::uyvy        {value::uyvy};
inline constexpr pixel_format pixel_format::yvyu        {value::yvyu};
inline constexpr pixel_format pixel_format::nv12        {value::nv12};
inline constexpr pixel_format pixel_format::nv21        {value::nv21};
inline constexpr pixel_format pixel_format::p010        {value::p010};
inline constexpr pixel_format pixel_format::external_oes{value::external_oes};
inline constexpr pixel_format pixel_format::mjpg        {value::mjpg};
inline constexpr pixel_format pixel_format::rgba32      {value::rgba32};
inline constexpr pixel_format pixel_format::argb32      {value::argb32};
inline constexpr pixel_format pixel_format::bgra32      {value::bgra32};
inline constexpr pixel_format pixel_format::abgr32      {value::abgr32};
inline constexpr pixel_format pixel_format::rgbx32      {value::rgbx32};
inline constexpr pixel_format pixel_format::xrgb32      {value::xrgb32};
inline constexpr pixel_format pixel_format::bgrx32      {value::bgrx32};
inline constexpr pixel_format pixel_format::xbgr32      {value::xbgr32};

} // namespace sdl


namespace std
{
namespace ranges
{
template<
    typename Palette>
inline constexpr
bool
enable_view<sdl::color_palette_view<Palette>>
= true;

template<
    typename Palette>
inline constexpr
bool
enable_borrowed_range<sdl::color_palette_view<Palette>>
= true;

} // namespace ranges


template<>
struct hash<sdl::pixel_format>
{
public:
  [[nodiscard]]
  size_t
  operator()(
      sdl::pixel_format val) const
  noexcept
  { return hash<sdl::pixel_format::value>{}(val.get_value()); }
};

template<>
struct formatter<sdl::pixel_format>
  : formatter<string_view>
{
public:
  auto
  format(
      sdl::pixel_format val,
      format_context   &ctx) const
  { return formatter<string_view>::format(val.get_name(), ctx); }
};

} // namespace std

#endif // SDLPP_PIXELS_HPP
