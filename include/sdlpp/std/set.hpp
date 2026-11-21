#ifndef SDLPP_STD_SET_HPP
#define SDLPP_STD_SET_HPP

#include <functional>
#include <set>
#include "sdlpp/memory.hpp"

namespace sdl
{
template<
    typename Key,
    typename Compare   = std::less     <Key>,
    typename Allocator = sdl::allocator<Key>>
using set
= std::set<Key, Compare, Allocator>;

template<
    typename Key,
    typename Compare   = std::less     <Key>,
    typename Allocator = sdl::allocator<Key>>
using multiset
= std::multiset<Key, Compare, Allocator>;

} // namespace sdl

#endif // SDLPP_STD_SET_HPP
