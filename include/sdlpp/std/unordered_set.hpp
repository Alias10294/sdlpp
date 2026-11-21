#ifndef SDLPP_STD_UNORDERED_SET_HPP
#define SDLPP_STD_UNORDERED_SET_HPP

#include <functional>
#include <unordered_set>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    class Key,
    class Hash      = std::hash     <Key>,
    class KeyEqual  = std::equal_to <Key>,
    class Allocator = sdl::allocator<Key>>
using unordered_set
= std::unordered_set<Key, Hash, KeyEqual, Allocator>;

template<
    class Key,
    class Hash      = std::hash     <Key>,
    class KeyEqual  = std::equal_to <Key>,
    class Allocator = sdl::allocator<Key>>
using unordered_multiset
= std::unordered_multiset<Key, Hash, KeyEqual, Allocator>;



} // namespace sdl

#endif // SDLPP_STD_UNORDERED_SET_HPP
