#ifndef SDLPP_TIMER_HPP
#define SDLPP_TIMER_HPP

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


namespace detail::timer
{
template<
    typename Fn,
    typename ...Args>
concept void_invocable
=   std::invocable<Fn, Args ...>
 && std::same_as<
        std::invoke_result_t<Fn, Args ...>,
        void>;

template<
    typename Fn,
    typename Duration>
concept invocable
=   std::is_invocable_r_v<Duration, Fn &, Duration>
 || void_invocable       <          Fn &, Duration>
 || std::is_invocable_r_v<Duration, Fn &>
 || void_invocable       <          Fn &>;


namespace registry
{
class node;


namespace internal
{
inline std::mutex              mtx {};
inline std::condition_variable cond{};

inline constexpr std::size_t nb_buckets{256};

inline std::array<node *, nb_buckets> nodes   {};
inline std::uintptr_t                 next_idx{};


[[nodiscard]] inline
std::size_t
node_idx(
    std::uintptr_t key)
noexcept
{ return key % nb_buckets; }

} // namespace internal


class node
{
  friend class acquisition;

private:
  node         **m_prev;
  node          *m_next;
  std::uintptr_t m_idx;
  std::size_t    m_acquisitions;

protected:
  node()
    : m_prev        {}
    , m_next        {}
    , m_idx         {}
    , m_acquisitions{}
  { }


  void
  construct()
  {
    std::lock_guard lock{internal::mtx};

    if (internal::next_idx == std::numeric_limits<std::uintptr_t>::max())
      throw std::overflow_error{"timer space exhausted"};

    this->m_idx = ++internal::next_idx;

    auto &head{internal::nodes[internal::node_idx(this->m_idx)]};

    this->m_prev = &head;
    this->m_next = head;

    if (head)
      head->m_prev = &this->m_next;

    head = this;
  }

  void
  destroy()
  noexcept
  {
    std::unique_lock lock{internal::mtx};

    *this->m_prev = this->m_next;

    if (this->m_next)
      this->m_next->m_prev = this->m_prev;

    this->m_prev = nullptr;
    this->m_next = nullptr;

    internal::cond.wait(
        lock,
        [this]{ return this->m_acquisitions == 0; });
  }

  [[nodiscard]] constexpr
  std::uintptr_t
  idx() const
  noexcept
  { return this->m_idx; }

public:
  node(node const &) = delete;
  node(node &&)      = delete;

  node &operator=(node const &) = delete;
  node &operator=(node &&)      = delete;
};


template<
    typename Fn>
class callable_node
  : public node
{
private:
  [[no_unique_address]] Fn m_fn;

private:
  using node::construct;
  using node::destroy;

protected:
  using node::idx;

public:
  template<
      typename F>
  explicit
  callable_node(
      F &&f)
  requires
      std::constructible_from<
          Fn,
          F &&>
    : m_fn{std::forward<F>(f)}
  { this->construct(); }

  ~callable_node()
  noexcept
  { this->destroy(); }


  template<
      typename Duration>
  Duration
  operator()(
      Duration interval)
  requires
      invocable<Fn &, Duration>
  {
    if      constexpr (std::is_invocable_r_v<Duration, Fn &, Duration>)
    { return std::invoke(this->m_fn, Duration{interval}); }
    else if constexpr (void_invocable       <          Fn &, Duration>)
    {        std::invoke(this->m_fn, Duration{interval}); }
    else if constexpr (std::is_invocable_r_v<Duration, Fn &>)
    { return std::invoke(this->m_fn); }
    else if constexpr (void_invocable       <          Fn &>)
    {        std::invoke(this->m_fn); }

    return interval;
  }
};


class acquisition
{
private:
  node *m_node;

public:
  explicit
  acquisition(
      std::uintptr_t idx)
  noexcept
    : m_node{}
  {
    std::lock_guard lock{internal::mtx};

    for (
        auto *n{internal::nodes[internal::node_idx(idx)]};
        n;
        n = n->m_next)
    {
      if (n->m_idx == idx)
      {
        ++n->m_acquisitions;

        this->m_node = n;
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
    if (!this->m_node)
      return;

    std::lock_guard lock{internal::mtx};

    if (--this->m_node->m_acquisitions == 0 && !this->m_node->m_prev)
      internal::cond.notify_all();
  }


  [[nodiscard]] explicit
  operator bool() const
  noexcept
  { return this->m_node != nullptr; }

  [[nodiscard]] constexpr
  node &
  operator*() const
  noexcept
  { return *this->m_node; }
};

} // namespace registry


template<
    typename Fn,
    typename Duration,
    auto     AddTimer>
class basic_timer
  : protected registry::callable_node<Fn>
{
  using base_type
  = registry::callable_node<Fn>;

public:
  using duration = Duration;
  using rep      = duration::rep;
  using period   = duration::period;

private:
  SDL_TimerID m_id;

private:
  using base_type::idx;


  static
  rep SDLCALL
  callback(
      void       *userdata,
      SDL_TimerID,
      rep         interval)
  noexcept
  {
    registry::acquisition const acq{reinterpret_cast<std::uintptr_t>(userdata)};
    if (!acq)
      return 0;

    try
    {
      return (static_cast<base_type &>(*acq))(
          duration{interval})
         .count();
    }
    catch (...)
    { std::terminate(); }
  }

public:
  template<
      typename F>
  basic_timer(
      duration const &interval,
      F             &&fn)
  requires
      std::constructible_from<Fn, F &&>
   && invocable<Fn &, duration>
    : base_type{std::forward<F>(fn)}
    , m_id     {AddTimer(
          interval.count(),
          &callback,
          reinterpret_cast<void *>(this->idx()))}
  {
    if (!this->m_id)
      throw sdl::error{};
  }

  basic_timer(basic_timer const &) = delete;
  basic_timer(basic_timer &&)      = delete;

  basic_timer &operator=(basic_timer const &) = delete;
  basic_timer &operator=(basic_timer &&)      = delete;

  ~basic_timer()
  noexcept
  { SDL_RemoveTimer(this->m_id); }
};

} // namespace detail::timer


template<
    typename Fn>
class approximate_timer
  : detail::timer::basic_timer<Fn, std::chrono::duration<std::uint32_t, std::milli>, SDL_AddTimer>
{
  using base_type
  = detail::timer::basic_timer<Fn, std::chrono::duration<std::uint32_t, std::milli>, SDL_AddTimer>;

public:
  using typename base_type::duration;
  using typename base_type::rep;
  using typename base_type::period;

public:
  using base_type::base_type;
};

template<
    typename Fn>
approximate_timer(
    typename approximate_timer<std::decay_t<Fn>>::duration const &,
    Fn &&)
-> approximate_timer<std::decay_t<Fn>>;


template<
    typename Fn>
class timer
  : detail::timer::basic_timer<Fn, std::chrono::duration<std::uint64_t, std::nano>, SDL_AddTimerNS>
{
  using base_type
  = detail::timer::basic_timer<Fn, std::chrono::duration<std::uint64_t, std::nano>, SDL_AddTimerNS>;

public:
  using typename base_type::duration;
  using typename base_type::rep;
  using typename base_type::period;

public:
  using base_type::base_type;
};

template<
    typename Fn>
timer(
    typename timer<std::decay_t<Fn>>::duration const &,
    Fn &&)
-> timer<std::decay_t<Fn>>;

} // namespace sdl

#endif // SDLPP_TIMER_HPP
