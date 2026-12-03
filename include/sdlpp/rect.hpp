#ifndef SDLPP_RECT_HPP
#define SDLPP_RECT_HPP

#include <SDL3/SDL_rect.h>
#include <cmath>
#include <concepts>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "error.hpp"

namespace sdl
{
template<
    typename Rect>
requires
    std::same_as<Rect, SDL_Rect >
 || std::same_as<Rect, SDL_FRect>
class basic_rect;


template<
    typename Pt>
requires
    std::same_as<Pt, SDL_Point >
 || std::same_as<Pt, SDL_FPoint>
class basic_point
  : public Pt
{
  using base_type
  = Pt;

private:
  using base_rect_type
  = std::conditional_t<
      std::same_as<base_type, SDL_Point>,
      SDL_Rect,
      SDL_FRect>;

public:
  using rect_type  = basic_rect<base_rect_type>;
  using value_type = decltype(base_type::x);

public:
  using base_type::x;
  using base_type::y;

public:
  constexpr
  basic_point()
  noexcept
    : base_type{}
  { }

  constexpr
  basic_point(
      value_type x,
      value_type y)
  noexcept
    : base_type{x, y}
  { }

  constexpr
  basic_point(
      base_type const &other)
  noexcept
    : base_type{other}
  { }


  [[nodiscard]] constexpr
  bool
  operator==(
      base_type const &other) const
  noexcept
  {
    return this->x == other.x
        && this->y == other.y;
  }
};

using point  = basic_point<SDL_Point >;
using fpoint = basic_point<SDL_FPoint>;


template<
    typename Rect>
requires
    std::same_as<Rect, SDL_Rect >
 || std::same_as<Rect, SDL_FRect>
class basic_rect
  : public Rect
{
  using base_type
  = Rect;

private:
  using base_point_type
  = std::conditional_t<
      std::same_as<base_type, SDL_Rect>,
      SDL_Point,
      SDL_FPoint>;

public:
  using point_type = basic_point<base_point_type>;
  using value_type = decltype(base_type::x);

public:
  using base_type::x; using base_type::y;
  using base_type::w; using base_type::h;

private:
  template<
      typename PtIt,
      typename PtSen>
  static
  bool
  s_enclosing(
      base_type const *rect,
      PtIt             first,
      PtSen            last,
      base_type       &rrect)
  requires
      std::contiguous_iterator<PtIt>
   && std::sized_sentinel_for <PtSen, PtIt>
   && std::same_as       <std::iter_value_t    <PtIt>, base_point_type>
   && std::convertible_to<std::iter_reference_t<PtIt>, base_point_type const &>
  {
    if (first == last)
      throw std::domain_error{"no point to enclose"};

    auto const count{std::ranges::distance(first, last)};
    if (!std::in_range<int>(count))
      throw std::length_error{"too many points"};

    if constexpr (std::same_as<base_type, SDL_Rect>)
    { return SDL_GetRectEnclosingPoints     (std::to_address(first), static_cast<int>(count), rect, &rrect); }
    else
    { return SDL_GetRectEnclosingPointsFloat(std::to_address(first), static_cast<int>(count), rect, &rrect); }
  }

public:
  [[nodiscard]] static
  bool
  approximately_equal(
      base_type const &rect1,
      base_type const &rect2,
      value_type       epsilon = std::numeric_limits<value_type>::epsilon())
  noexcept
  {
    if constexpr (std::same_as<base_type, SDL_Rect>)
    {
      auto verify{[epsilon]
          (value_type a, value_type b)
          {
            using unsigned_type
            = std::make_unsigned_t<value_type>;

            auto const abs{
                a < b
              ? static_cast<unsigned_type>(b) - static_cast<unsigned_type>(a)
              : static_cast<unsigned_type>(a) - static_cast<unsigned_type>(b)};
            return abs <= static_cast<unsigned_type>(epsilon);
          }};

      return verify(rect1.x, rect2.x) && verify(rect1.y, rect2.y)
          && verify(rect1.w, rect2.w) && verify(rect1.h, rect2.h);
    }
    else
    { return SDL_RectsEqualEpsilon(&rect1, &rect2, epsilon); }
  }


  static
  void
  bounding(
      base_type const &rect1,
      base_type const &rect2,
      base_type       &rrect)
  {
    bool ok;

    if constexpr (std::same_as<base_type, SDL_Rect >)
    { ok = SDL_GetRectUnion     (&rect1, &rect2, &rrect); }
    else
    { ok = SDL_GetRectUnionFloat(&rect1, &rect2, &rrect); }

    if (!ok)
      throw sdl::error{};
  }

  [[nodiscard]] static
  basic_rect
  bounding(
      base_type const &rect1,
      base_type const &rect2)
  {
    basic_rect res{};

    bounding(rect1, rect2, res);
    return res;
  }


  template<
      typename PtIt,
      typename PtSen>
  static
  void
  enclosing(
      PtIt       first,
      PtSen      last,
      base_type &rrect)
  requires
      std::contiguous_iterator<PtIt>
   && std::sized_sentinel_for <PtSen, PtIt>
   && std::same_as       <std::iter_value_t    <PtIt>, base_point_type>
   && std::convertible_to<std::iter_reference_t<PtIt>, base_point_type const &>
  { s_enclosing(nullptr, first, last, rrect); }

  template<
      typename PtIt,
      typename PtSen>
  [[nodiscard]] static
  basic_rect
  enclosing(
      PtIt  firstpt,
      PtSen lastpt)
  requires
      std::contiguous_iterator<PtIt>
   && std::sized_sentinel_for <PtSen, PtIt>
   && std::same_as       <std::iter_value_t    <PtIt>, base_point_type>
   && std::convertible_to<std::iter_reference_t<PtIt>, base_point_type const &>
  {
    basic_rect res{};

    enclosing(firstpt, lastpt, res);
    return res;
  }

  template<
      typename PtRange>
  static
  void
  enclosing(
      PtRange  &&pts,
      base_type &rrect)
  requires
      std::ranges::contiguous_range<PtRange>
   && std::sized_sentinel_for<std::ranges::sentinel_t<PtRange>, std::ranges::iterator_t<PtRange>>
   && std::same_as       <std::ranges::range_value_t    <PtRange>, base_point_type>
   && std::convertible_to<std::ranges::range_reference_t<PtRange>, base_point_type const &>
  { enclosing(std::ranges::begin(pts), std::ranges::end(pts), rrect); }

  template<
      typename PtRange>
  [[nodiscard]] static
  basic_rect
  enclosing(
      PtRange &&pts)
  requires
      std::ranges::contiguous_range<PtRange>
   && std::sized_sentinel_for<std::ranges::sentinel_t<PtRange>, std::ranges::iterator_t<PtRange>>
   && std::same_as       <std::ranges::range_value_t    <PtRange>, base_point_type>
   && std::convertible_to<std::ranges::range_reference_t<PtRange>, base_point_type const &>
  {
    basic_rect res{};

    enclosing(std::forward<PtRange>(pts), res);
    return res;
  }

  template<
      typename PtIt,
      typename PtSen>
  [[nodiscard]] static
  bool
  enclosing(
      base_type const &rect,
      PtIt             first,
      PtSen            last,
      base_type       &rrect)
  requires
      std::contiguous_iterator<PtIt>
   && std::sized_sentinel_for <PtSen, PtIt>
   && std::same_as       <std::iter_value_t    <PtIt>, base_point_type>
   && std::convertible_to<std::iter_reference_t<PtIt>, base_point_type const &>
  { return s_enclosing(&rect, first, last, rrect); }

  template<
      typename PtIt,
      typename PtSen>
  [[nodiscard]] static
  std::optional<basic_rect>
  enclosing(
      base_type const &rect,
      PtIt             firstpt,
      PtSen            lastpt)
  requires
      std::contiguous_iterator<PtIt>
   && std::sized_sentinel_for <PtSen, PtIt>
   && std::same_as       <std::iter_value_t    <PtIt>, base_point_type>
   && std::convertible_to<std::iter_reference_t<PtIt>, base_point_type const &>
  {
    std::optional<basic_rect> res{std::in_place};

    if (!enclosing(rect, firstpt, lastpt, *res))
      res.reset();

    return res;
  }

  template<
      typename PtRange>
  [[nodiscard]] static
  bool
  enclosing(
      base_type const &rect,
      PtRange        &&pts,
      base_type       &rrect)
  requires
      std::ranges::contiguous_range<PtRange>
   && std::sized_sentinel_for<std::ranges::sentinel_t<PtRange>, std::ranges::iterator_t<PtRange>>
   && std::same_as       <std::ranges::range_value_t    <PtRange>, base_point_type>
   && std::convertible_to<std::ranges::range_reference_t<PtRange>, base_point_type const &>
  { return enclosing(rect, std::ranges::begin(pts), std::ranges::end(pts), rrect); }

  template<
      typename PtRange>
  [[nodiscard]] static
  std::optional<basic_rect>
  enclosing(
      base_type const &rect,
      PtRange        &&pts)
  requires
      std::ranges::contiguous_range<PtRange>
   && std::sized_sentinel_for<std::ranges::sentinel_t<PtRange>, std::ranges::iterator_t<PtRange>>
   && std::same_as       <std::ranges::range_value_t    <PtRange>, base_point_type>
   && std::convertible_to<std::ranges::range_reference_t<PtRange>, base_point_type const &>
  {
    std::optional<basic_rect> res{std::in_place};

    if (!enclosing(rect, std::forward<PtRange>(pts), *res))
      res.reset();

    return res;
  }


  [[nodiscard]] static
  bool
  intersects(
      base_type const &rect1,
      base_type const &rect2)
  noexcept
  {
    if constexpr (std::same_as<base_type, SDL_Rect >)
    { return SDL_HasRectIntersection     (&rect1, &rect2); }
    else
    { return SDL_HasRectIntersectionFloat(&rect1, &rect2); }
  }


  [[nodiscard]] static
  bool
  intersection(
      base_type const &rect1,
      base_type const &rect2,
      base_type       &rrect)
  {
    basic_rect tmp{0, 0, 1, 1};
    bool       ok;

    if constexpr (std::same_as<base_type, SDL_Rect >)
    { ok = SDL_GetRectIntersection     (&rect1, &rect2, &tmp); }
    else
    { ok = SDL_GetRectIntersectionFloat(&rect1, &rect2, &tmp); }

    if (ok)
    {
      rrect = tmp;
      return true;
    }

    if (!tmp.empty())
      throw sdl::error{};

    return false;
  }

  [[nodiscard]] static
  std::optional<basic_rect>
  intersection(
      base_type const &rect1,
      base_type const &rect2)
  {
    std::optional<basic_rect> res{std::in_place};

    if (!intersection(rect1, rect2, *res))
      res.reset();

    return res;
  }


  [[nodiscard]] static
  bool
  clip_segment(
      base_type const &rect,
      base_point_type &pt1,
      base_point_type &pt2)
  noexcept
  {
    if constexpr (std::same_as<base_type, SDL_Rect >)
    { return SDL_GetRectAndLineIntersection     (&rect, &pt1.x, &pt1.y, &pt2.x, &pt2.y); }
    else
    { return SDL_GetRectAndLineIntersectionFloat(&rect, &pt1.x, &pt1.y, &pt2.x, &pt2.y); }
  }


  [[nodiscard]] static
  bool
  intersection_segment(
      base_type const &rect,
      base_point_type  pt1,
      base_point_type  pt2,
      base_point_type &rpt1,
      base_point_type &rpt2)
  noexcept
  {
    if (!clip_segment(rect, pt1, pt2))
      return false;

    rpt1 = pt1;
    rpt2 = pt2;
    return true;
  }

  [[nodiscard]] static
  std::optional<std::pair<point_type, point_type>>
  intersection_segment(
      base_type const &rect,
      base_point_type  pt1,
      base_point_type  pt2)
  noexcept
  {
    std::optional<std::pair<point_type, point_type>> res{std::in_place};

    if (!intersection_segment(
        rect,
        pt1       , pt2,
        res->first, res->second))
      res.reset();

    return res;
  }


  [[nodiscard]] static
  bool
  intersects_segment(
      base_type const &rect,
      base_point_type  pt1,
      base_point_type  pt2)
  noexcept
  { return clip_segment(rect, pt1, pt2); }

public:
  constexpr
  basic_rect()
  noexcept
    : base_type{}
  { }

  constexpr
  basic_rect(
      value_type x, value_type y,
      value_type w, value_type h)
  noexcept
    : base_type{x, y, w, h}
  { }

  constexpr
  basic_rect(
      base_type const &other)
  noexcept
    : base_type{other}
  { }

  constexpr
  basic_rect(
      base_point_type topl,
      value_type      w,
      value_type      h)
  noexcept
    : base_type{
          topl.x, topl.y,
          w     , h}
  { }

  constexpr
  basic_rect(
      base_point_type topl,
      base_point_type botr)
  noexcept
    : base_type{
          topl.x         , topl.y,
          botr.x - topl.x, botr.y - topl.y}
  { }

  constexpr
  basic_rect &
  operator=(
      base_type const &other)
  noexcept
  {
    this->x = other.x; this->y = other.y;
    this->w = other.w; this->h = other.h;

    return *this;
  }


  [[nodiscard]] constexpr
  bool
  operator==(
      base_type const &other) const
  noexcept
  {
    return this->x == other.x && this->y == other.y
        && this->w == other.w && this->h == other.h;
  }


  [[nodiscard]]
  bool
  approximately_equal(
      base_type const &other)
  noexcept
  { return approximately_equal(*this, other); }


  [[nodiscard]]
  bool
  empty() const
  noexcept
  {
    if constexpr (std::same_as<base_type, SDL_Rect >)
    { return SDL_RectEmpty     (this); }
    else
    { return SDL_RectEmptyFloat(this); }
  }


  [[nodiscard]]
  bool
  contains(
      base_point_type pt) const
  noexcept
  {
    if constexpr (std::same_as<base_type, SDL_Rect >)
    { return SDL_PointInRect     (&pt, this); }
    else
    { return SDL_PointInRectFloat(&pt, this); }
  }


  [[nodiscard]]
  bool
  intersects(
      base_type const &other) const
  noexcept
  { return intersects(*this, other); }


  [[nodiscard]]
  bool
  intersects_segment(
      base_point_type pt1,
      base_point_type pt2) const
  noexcept
  { return intersects_segment(*this, pt1, pt2); }
};

using rect  = basic_rect<SDL_Rect >;
using frect = basic_rect<SDL_FRect>;

} // namespace sdl

#endif // SDLPP_RECT_HPP
