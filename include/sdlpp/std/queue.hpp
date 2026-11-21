#ifndef SDLPP_STD_QUEUE_HPP
#define SDLPP_STD_QUEUE_HPP

#include <queue>
#include "deque.hpp"
#include "vector.hpp"

namespace sdl
{
template<
    typename T,
    typename Container = sdl::deque<T>>
using queue
= std::queue<T, Container>;

template<
    typename T,
    typename Container = sdl::vector<T>,
    typename Compare   = std::less<typename Container::value_type>>
using priority_queue
= std::priority_queue<T, Container, Compare>;

} // namespace sdl

#endif // SDLPP_STD_QUEUE_HPP
