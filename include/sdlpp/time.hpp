#ifndef SDLPP_TIME_HPP
#define SDLPP_TIME_HPP

#include <SDL3/SDL_timer.h>
#include <array>
#include <chrono>
#include <concepts>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <mutex>
#include <ratio>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "error.hpp"

namespace sdl
{
class approximate_clock
{
public:
  using rep        = std::int64_t;
  using period     = std::milli;
  using duration   = std::chrono::duration<rep, period>;
  using time_point = std::chrono::time_point<approximate_clock>;

  static constexpr bool is_steady{true};

public:
  [[nodiscard]] static
  time_point
  now()
  noexcept
  { return time_point{duration{static_cast<rep>(SDL_GetTicks())}}; }
};


class clock
{
public:
  using rep        = std::int64_t;
  using period     = std::nano;
  using duration   = std::chrono::duration<rep, period>;
  using time_point = std::chrono::time_point<clock>;

  static constexpr bool is_steady{true};

public:
  [[nodiscard]] static
  time_point
  now()
  noexcept
  { return time_point{duration{static_cast<rep>(SDL_GetTicksNS())}}; }
};


namespace this_thread
{
template<
    typename Rep,
    typename Period>
void
sleep_for_approximately(
    std::chrono::duration<Rep, Period> const &interval)
{
  using duration
  = std::chrono::duration<std::uint32_t, std::milli>;

  if (interval <= interval.zero())
    return;

  SDL_Delay(std::chrono::ceil<duration>(interval).count());
}

template<
    typename Rep,
    typename Period>
void
sleep_for(
    std::chrono::duration<Rep, Period> const &interval)
{
  using duration
  = std::chrono::duration<std::uint64_t, std::nano>;

  if (interval <= interval.zero())
    return;

  SDL_DelayNS(std::chrono::ceil<duration>(interval).count());
}

template<
    typename Rep,
    typename Period>
void
sleep_for_precisely(
    std::chrono::duration<Rep, Period> const &interval)
{
  using duration
  = std::chrono::duration<std::uint64_t, std::nano>;

  if (interval <= interval.zero())
    return;

  SDL_DelayPrecise(std::chrono::ceil<duration>(interval).count());
}


template<
    typename Clock,
    typename Duration>
void
sleep_until_approximately(
    std::chrono::time_point<Clock, Duration> const &time)
requires
    Clock::is_steady
{
  auto const now{Clock::now()};
  if (time <= now)
    return;

  sleep_for_approximately(time - now);
}

template<
    typename Clock,
    typename Duration>
void
sleep_until(
    std::chrono::time_point<Clock, Duration> const &time)
requires
    Clock::is_steady
{
  auto const now{Clock::now()};
  if (time <= now)
    return;

  sleep_for(time - now);
}

template<
    typename Clock,
    typename Duration>
void
sleep_until_precisely(
    std::chrono::time_point<Clock, Duration> const &time)
requires
    Clock::is_steady
{
  auto const now{Clock::now()};
  if (time <= now)
    return;

  sleep_for_precisely(time - now);
}

} // namespace this_thread


namespace detail::time
{
struct node
{
  node         **prev;
  node          *next;
  std::uintptr_t key;
  std::size_t    acquisitions;

  node()
  noexcept
    : prev        {}
    , next        {}
    , key         {}
    , acquisitions{}
  { }

  node(node const &) = delete;
  node(node &&)      = delete;

  node &operator=(node const &) = delete;
  node &operator=(node &&)      = delete;
};

template<
    typename Fn>
struct node_with_callable
  : node
{
  [[no_unique_address]] Fn fn;

  template<
      typename F>
  explicit
  node_with_callable(
      F &&f)
  requires
      std::constructible_from<
          Fn,
          F &&>
    : fn{std::forward<F>(f)}
  { }
};


inline std::mutex              mtx {};
inline std::condition_variable cond{};

inline constexpr std::size_t nb_buckets{256};

inline std::array<node *, nb_buckets> nodes   {};
inline std::uintptr_t                 next_key{};


[[nodiscard]] inline
std::size_t
key_idx(
    std::uintptr_t key)
noexcept
{ return key % nb_buckets; }


inline
void
insert_node(
    node &n)
{
  std::lock_guard lock{mtx};

  if (next_key == std::numeric_limits<std::uintptr_t>::max())
    throw std::overflow_error{"timer space exhausted"};

  n.key = ++next_key;

  auto &head{nodes[key_idx(n.key)]};

  n.prev = &head;
  n.next = head;

  if (head)
    head->prev = &n.next;

  head = &n;
}

inline
void
erase_node(
    node &n)
noexcept
{
  std::unique_lock lock{mtx};

  *n.prev = n.next;

  if (n.next)
    n.next->prev = n.prev;

  n.prev = nullptr;
  n.next = nullptr;

  cond.wait(
      lock,
      [&n]{ return n.acquisitions == 0; });
}


class acquisition
{
private:
  node *m_node;

public:
  explicit
  acquisition(
      std::uintptr_t key)
  noexcept
    : m_node{}
  {
    std::lock_guard lock{mtx};

    for (
        auto *n{nodes[key_idx(key)]};
        n;
        n = n->next)
    {
      if (n->key == key)
      {
        ++n->acquisitions;
        m_node = n;

        break;
      }
    }
  }

  acquisition(acquisition const &) = delete;
  acquisition(acquisition &&)      = delete;

  acquisition &operator=(acquisition const &) = delete;
  acquisition &operator=(acquisition &&)      = delete;

  ~acquisition()
  noexcept
  {
    if (!m_node)
      return;

    std::lock_guard lock{mtx};

    if (--m_node->acquisitions == 0 && !m_node->prev)
      cond.notify_all();
  }


  [[nodiscard]] explicit
  operator bool() const
  noexcept
  { return m_node != nullptr; }

  [[nodiscard]] constexpr
  node *
  get() const
  noexcept
  { return m_node; }
};

} // namespace detail::time


template<
    typename Fn>
class approximate_timer
  : detail::time::node_with_callable<Fn>
{
  using base_type
  = detail::time::node_with_callable<Fn>;

public:
  using duration
  = std::chrono::duration<std::uint32_t, std::milli>;

private:
  SDL_TimerID m_id;

private:
  static
  Uint32 SDLCALL
  callback(
      void       *userdata,
      SDL_TimerID,
      Uint32      interval)
  noexcept
  {
    detail::time::acquisition const acq{reinterpret_cast<std::uintptr_t>(userdata)};
    if (!acq)
      return 0;

    auto    &fn {static_cast<base_type *>(acq.get())->fn};
    duration res{interval};

    try
    {
      if      constexpr (std::convertible_to<std::invoke_result_t<Fn &, duration>, duration>)
      { res = std::invoke(fn, duration{interval}); }
      else if constexpr (std::invocable<Fn &, duration> && std::same_as<std::invoke_result_t<Fn &, duration>, void>)
      {       std::invoke(fn, duration{interval}); }
      else if constexpr (std::convertible_to<std::invoke_result_t<Fn &>          , duration>)
      { res = std::invoke(fn); }
      else if constexpr (std::invocable<Fn &, duration> && std::same_as<std::invoke_result_t<Fn &>          , void>)
      {       std::invoke(fn); }

      return res.count();
    }
    catch (...)
    { std::terminate(); }
  }

public:
  template<
      typename F>
  approximate_timer(
      duration const &interval,
      F             &&fn)
  requires
      std::constructible_from<
          Fn,
          F &&>
   && (std::convertible_to<std::invoke_result_t<Fn &, duration>, duration>
    || (std::invocable<Fn &, duration>
     && std::same_as<std::invoke_result_t<Fn &, duration>, void>)
    || std::convertible_to<std::invoke_result_t<Fn &>          , duration>
    || (std::invocable<Fn &, duration>
     && std::same_as<std::invoke_result_t<Fn &>          , void>))
    : base_type{std::forward<F>(fn)}
    , m_id     {}
  {
    detail::time::insert_node(*this);

    this->m_id = SDL_AddTimer(
        interval.count(),
        &callback,
        reinterpret_cast<void *>(this->key));
    if (!this->m_id)
    {
      detail::time::erase_node(*this);
      throw sdl::error{};
    }
  }

  approximate_timer(approximate_timer const &) = delete;
  approximate_timer(approximate_timer &&)      = delete;

  approximate_timer &operator=(approximate_timer const &) = delete;
  approximate_timer &operator=(approximate_timer &&)      = delete;

  ~approximate_timer()
  noexcept
  {
    SDL_RemoveTimer(this->m_id);

    detail::time::erase_node(*this);
  }
};

template<
    typename F>
approximate_timer(
    typename approximate_timer<std::decay_t<F>>::duration const &,
    F &&)
-> approximate_timer<std::decay_t<F>>;


template<
    typename Fn>
class timer
  : detail::time::node_with_callable<Fn>
{
  using base_type
  = detail::time::node_with_callable<Fn>;

public:
  using duration
  = std::chrono::duration<std::uint64_t, std::nano>;

private:
  SDL_TimerID m_id;

private:
  static
  Uint64 SDLCALL
  callback(
      void       *userdata,
      SDL_TimerID,
      Uint64      interval)
  noexcept
  {
    detail::time::acquisition const acq{reinterpret_cast<std::uintptr_t>(userdata)};
    if (!acq)
      return 0;

    auto    &fn {static_cast<base_type *>(acq.get())->fn};
    duration res{interval};

    try
    {
      if      constexpr (std::convertible_to<std::invoke_result_t<Fn &, duration>, duration>)
      { res = std::invoke(fn, duration{interval}); }
      else if constexpr (std::invocable<Fn &, duration> && std::same_as<std::invoke_result_t<Fn &, duration>, void>)
      {       std::invoke(fn, duration{interval}); }
      else if constexpr (std::convertible_to<std::invoke_result_t<Fn &>          , duration>)
      { res = std::invoke(fn); }
      else if constexpr (std::invocable<Fn &, duration> && std::same_as<std::invoke_result_t<Fn &>          , void>)
      {       std::invoke(fn); }

      return res.count();
    }
    catch (...)
    { std::terminate(); }
  }

public:
  template<
      typename F>
  timer(
      duration const &interval,
      F             &&fn)
  requires
      std::constructible_from<
          Fn,
          F &&>
   && (std::convertible_to<std::invoke_result_t<Fn &, duration>, duration>
    || (std::invocable<Fn &, duration>
     && std::same_as<std::invoke_result_t<Fn &, duration>, void>)
    || std::convertible_to<std::invoke_result_t<Fn &>          , duration>
    || (std::invocable<Fn &, duration>
     && std::same_as<std::invoke_result_t<Fn &>          , void>))
    : base_type{std::forward<F>(fn)}
    , m_id     {}
  {
    detail::time::insert_node(*this);

    this->m_id = SDL_AddTimerNS(
        interval.count(),
        &callback,
        reinterpret_cast<void *>(this->key));
    if (!this->m_id)
    {
      detail::time::erase_node(*this);
      throw sdl::error{};
    }
  }

  timer(timer const &) = delete;
  timer(timer &&)      = delete;

  timer &operator=(timer const &) = delete;
  timer &operator=(timer &&)      = delete;

  ~timer()
  noexcept
  {
    SDL_RemoveTimer(this->m_id);

    detail::time::erase_node(*this);
  }
};

template<
    typename F>
timer(
    typename timer<std::decay_t<F>>::duration const &,
    F &&)
-> timer<std::decay_t<F>>;

} // namespace sdl

#endif // SDLPP_TIME_HPP
