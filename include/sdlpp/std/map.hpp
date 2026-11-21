#ifndef SDLPP_STD_MAP_HPP
#define SDLPP_STD_MAP_HPP

#include <functional>
#include <map>
#include <utility>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename Key,
    typename T,
    typename Compare   = std::less<Key>,
    typename Allocator = sdl::allocator<std::pair<Key const, T>>>
using map
= std::map<Key, T, Compare, Allocator>;

template<
    typename Key,
    typename T,
    typename Compare   = std::less<Key>,
    typename Allocator = sdl::allocator<std::pair<Key const, T>>>
using multimap
= std::multimap<Key, T, Compare, Allocator>;



} // namespace sdl

#endif // SDLPP_STD_MAP_HPP
