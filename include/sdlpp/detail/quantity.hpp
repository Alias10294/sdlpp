#ifndef SDLPP_DETAIL_QUANTITY_HPP
#define SDLPP_DETAIL_QUANTITY_HPP

#include <compare>
#include <concepts>
#include <cstdint>
#include <limits>
#include <numeric>
#include <ratio>
#include <type_traits>

namespace sdl::detail
{
template<
    typename Dimension,
    typename Rep,
    typename Ratio>
class quantity;

} // namespace sdl::detail


namespace std
{
template<
    typename Dimension,
    typename Rep1, typename Ratio1,
    typename Rep2, typename Ratio2>
requires
    requires { typename common_type_t<Rep1, Rep2>; }
struct common_type<
    sdl::detail::quantity<Dimension, Rep1, Ratio1>,
    sdl::detail::quantity<Dimension, Rep2, Ratio2>>
  : type_identity<
        sdl::detail::quantity<
            Dimension,
            common_type_t<Rep1, Rep2>,
            ratio<
                gcd(Ratio1::num, Ratio2::num),
                lcm(Ratio1::den, Ratio2::den)>>>
{ };

} // namespace std


namespace sdl::detail
{
template<
    typename ToQ,
    typename Dimension,
    typename Rp,
    typename Rt>
constexpr
ToQ
quantity_cast(
    quantity<Dimension, Rp, Rt> const &q)
{
  using to_rep   = ToQ::rep;
  using to_ratio = ToQ::ratio;
  using cf       = std::ratio_divide<Rt, to_ratio>;
  using cr       = std::common_type_t<Rp, to_rep, std::intmax_t>;

  constexpr auto cr_num{static_cast<cr>(cf::num)};
  constexpr auto cr_den{static_cast<cr>(cf::den)};

  if      constexpr (cf::num == 1 && cf::den == 1)
  { return ToQ{static_cast<to_rep>(q.count())}; }
  else if constexpr (cf::num == 1 && cf::den != 1)
  { return ToQ{static_cast<to_rep>(static_cast<cr>(q.count()) / cr_den)}; }
  else if constexpr (cf::num != 1 && cf::den == 1)
  { return ToQ{static_cast<to_rep>(static_cast<cr>(q.count()) * cr_num)}; }
  else // constexpr (cf::num != 1 && cf::den != 1)
  { return ToQ{static_cast<to_rep>(static_cast<cr>(q.count()) * cr_num / cr_den)}; }
}


template<
    typename Dimension,
    typename Rep,
    typename Ratio>
class quantity
{
private:
  using dimension_type
  = Dimension;

public:
  using rep   = Rep;
  using ratio = Ratio;

private:
  rep m_rep;

public:
  constexpr
  quantity()
    : m_rep{}
  { }

  constexpr
  quantity(
      quantity const &)
  = default;

  template<
      typename Rp>
  explicit constexpr
  quantity(
      Rp const &rp)
  requires
      std::convertible_to<Rp const &, rep>
    : m_rep{static_cast<rep>(rp)}
  { }

  template<
      typename Rp,
      typename Rt>
  constexpr
  quantity(
      quantity<dimension_type, Rp, Rt> const &q)
  requires
     (std::floating_point<rep> || (!std::floating_point<Rp> && std::ratio_divide<Rt, ratio>::den == 1))
   && std::convertible_to<Rp const &, rep>
    : m_rep{quantity_cast<quantity>(q).count()}
  { }


  ~quantity()
  = default;


  quantity &
  operator=(
      quantity const &)
  = default;


  [[nodiscard]] constexpr
  rep
  count() const
  noexcept
  { return this->m_rep; }


  constexpr
  quantity<dimension_type, std::common_type_t<rep>, ratio>
  operator+() const
  noexcept
  { return quantity<dimension_type, std::common_type_t<rep>, ratio>{+this->m_rep}; }


  constexpr
  quantity<dimension_type, std::common_type_t<rep>, ratio>
  operator-() const
  noexcept
  { return quantity<dimension_type, std::common_type_t<rep>, ratio>{-this->m_rep}; }


  quantity &
  operator++()
  noexcept
  { ++this->m_rep; return *this; }

  quantity
  operator++(int)
  noexcept
  { quantity res{*this}; ++*this; return res; }


  quantity &
  operator--()
  noexcept
  { --this->m_rep; return *this; }

  quantity
  operator--(int)
  noexcept
  { quantity res{*this}; --*this; return res; }


  quantity &
  operator+=(
      quantity const &other)
  noexcept
  { this->m_rep += other.count(); return *this; }


  quantity &
  operator-=(
      quantity const &other)
  noexcept
  { this->m_rep -= other.count(); return *this; }


  quantity &
  operator*=(
      rep const &r)
  noexcept
  { this->m_rep *= r; return *this; }


  quantity &
  operator/=(
      rep const &r)
  noexcept
  { this->m_rep /= r; return *this; }


  quantity &
  operator%=(
      quantity const &other)
  noexcept
  { this->m_rep %= other.count(); return *this; }

  quantity &
  operator%=(
      rep const &r)
  noexcept
  { this->m_rep %= r; return *this; }

public:
  [[nodiscard]] static constexpr
  quantity
  zero()
  noexcept
  { return quantity{rep{0}}; }


  [[nodiscard]] static constexpr
  quantity
  min()
  noexcept
  { return quantity{std::numeric_limits<rep>::min()}; }


  [[nodiscard]] static constexpr
  quantity
  max()
  noexcept
  { return quantity{std::numeric_limits<rep>::max()}; }
};


template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2, typename Rt2>
constexpr
std::common_type_t<
    quantity<Dimension, Rp1, Rt1>,
    quantity<Dimension, Rp2, Rt2>>
operator+(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    quantity<Dimension, Rp2, Rt2> const &rhs)
{
  using cq
  = std::common_type_t<
      quantity<Dimension, Rp1, Rt1>,
      quantity<Dimension, Rp2, Rt2>>;

  return cq{cq{lhs}.count() + cq{rhs}.count()};
}


template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2, typename Rt2>
constexpr
std::common_type_t<
    quantity<Dimension, Rp1, Rt1>,
    quantity<Dimension, Rp2, Rt2>>
operator-(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    quantity<Dimension, Rp2, Rt2> const &rhs)
{
  using cq
  = std::common_type_t<
      quantity<Dimension, Rp1, Rt1>,
      quantity<Dimension, Rp2, Rt2>>;

  return cq{cq{lhs}.count() - cq{rhs}.count()};
}


template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2>
constexpr
quantity<Dimension, std::common_type_t<Rp1, Rp2>, Rt1>
operator*(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    Rp2                           const &rhs)
{
  using cq
  = quantity<Dimension, std::common_type_t<Rp1, Rp2>, Rt1>;

  return cq{cq{lhs}.count() * rhs};
}

template<
    typename Dimension,
    typename Rp1,
    typename Rp2, typename Rt2>
constexpr
quantity<Dimension, std::common_type_t<Rp1, Rp2>, Rt2>
operator*(
    Rp1                           const &lhs,
    quantity<Dimension, Rp2, Rt2> const &rhs)
{ return rhs * lhs; }


template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2>
constexpr
quantity<Dimension, std::common_type_t<Rp1, Rp2>, Rt1>
operator/(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    Rp2                           const &rhs)
{
  using cq
  = quantity<Dimension, std::common_type_t<Rp1, Rp2>, Rt1>;

  return cq{cq{lhs}.count() / rhs};
}

template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2, typename Rt2>
constexpr
std::common_type_t<Rp1, Rp2>
operator/(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    quantity<Dimension, Rp2, Rt2> const &rhs)
{
  using cq
  = std::common_type_t<
      quantity<Dimension, Rp1, Rt1>,
      quantity<Dimension, Rp2, Rt2>>;

  return cq{lhs}.count() / cq{rhs}.count();
}


template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2>
constexpr
quantity<Dimension, std::common_type_t<Rp1, Rp2>, Rt1>
operator%(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    Rp2                           const &rhs)
{
  using cq
  = quantity<Dimension, std::common_type_t<Rp1, Rp2>, Rt1>;

  return cq{cq{lhs}.count() % rhs};
}

template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2, typename Rt2>
constexpr
std::common_type_t<
    quantity<Dimension, Rp1, Rt1>,
    quantity<Dimension, Rp2, Rt2>>
operator%(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    quantity<Dimension, Rp2, Rt2> const &rhs)
{
  using cq
  = std::common_type_t<
      quantity<Dimension, Rp1, Rt1>,
      quantity<Dimension, Rp2, Rt2>>;

  return cq{cq{lhs}.count() % cq{rhs}.count()};
}


template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2, typename Rt2>
constexpr
bool
operator==(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    quantity<Dimension, Rp2, Rt2> const &rhs)
noexcept
{
  using cq
  = std::common_type_t<
      quantity<Dimension, Rp1, Rt1>,
      quantity<Dimension, Rp2, Rt2>>;

  return cq{lhs}.count() == cq{rhs}.count();
}

template<
    typename Dimension,
    typename Rp1, typename Rt1,
    typename Rp2, typename Rt2>
constexpr
auto
operator<=>(
    quantity<Dimension, Rp1, Rt1> const &lhs,
    quantity<Dimension, Rp2, Rt2> const &rhs)
noexcept
requires
    std::three_way_comparable<std::common_type_t<Rp1, Rp2>>
{
  using cq
  = std::common_type_t<
      quantity<Dimension, Rp1, Rt1>,
      quantity<Dimension, Rp2, Rt2>>;

  return cq{lhs}.count() <=> cq{rhs}.count();
}


template<
    typename ToQ,
    typename Dimension,
    typename Rep,
    typename Ratio>
constexpr
ToQ
floor(
    quantity<Dimension, Rep, Ratio> const &q)
noexcept
{
  ToQ const res{quantity_cast<ToQ>(q)};
  if (res > q)
    return res - ToQ{1};

  return res;
}


template<
    typename ToQ,
    typename Dimension,
    typename Rep,
    typename Ratio>
constexpr
ToQ
ceil(
    quantity<Dimension, Rep, Ratio> const &q)
noexcept
{
  ToQ const res{quantity_cast<ToQ>(q)};
  if (res < q)
    return res + ToQ{1};

  return res;
}


template<
    typename ToQ,
    typename Dimension,
    typename Rep,
    typename Ratio>
constexpr
ToQ
round(
    quantity<Dimension, Rep, Ratio> const &q)
noexcept
{
  ToQ const q0{floor<ToQ>(q)};
  ToQ const q1{q0 + ToQ{1}};

  auto const diff0{q - q0};
  auto const diff1{q1 - q};

  if (diff0 == diff1)
  {
    if (q0.count() & 1)
      return q1;

    return q0;
  }
  if (diff0 < diff1)
    return q0;

  return q1;
}


template<
    typename Dimension,
    typename Rep,
    typename Ratio>
constexpr
quantity<Dimension, Rep, Ratio>
abs(
    quantity<Dimension, Rep, Ratio> q)
requires
    std::is_signed_v<Rep>
{ return q >= q.zero() ? +q : -q; }

} // namespace sdl::detail

#endif // SDLPP_DETAIL_QUANTITY_HPP
