#ifndef SDLPP_STD_UNORDERED_MAP_HPP
#define SDLPP_STD_UNORDERED_MAP_HPP

#include <functional>
#include <unordered_map>
#include <utility>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    class Key,
    class T,
    class Hash      = std::hash     <Key>,
    class KeyEqual  = std::equal_to <Key>,
    class Allocator = sdl::allocator<std::pair<Key const, T>>>
using unordered_map
= std::unordered_map<Key, T, Hash, KeyEqual, Allocator>;

template<
    class Key,
    class T,
    class Hash      = std::hash     <Key>,
    class KeyEqual  = std::equal_to <Key>,
    class Allocator = sdl::allocator<std::pair<Key const, T>>>
using unordered_multimap
= std::unordered_multimap<Key, T, Hash, KeyEqual, Allocator>;

} // namespace sdl

#endif // SDLPP_STD_UNORDERED_MAP_HPP
