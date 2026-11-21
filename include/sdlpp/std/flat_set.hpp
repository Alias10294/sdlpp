#ifndef SDLPP_STD_FLAT_SET_HPP
#define SDLPP_STD_FLAT_SET_HPP

#include <functional>
#include <flat_set>
#include "vector.hpp"

namespace sdl
{
template<
    class Key,
    class Compare      = std::less<Key>,
    class KeyContainer = sdl::vector<Key>>
using flat_set
= std::flat_set<Key, Compare, KeyContainer>;

template<
    class Key,
    class Compare      = std::less<Key>,
    class KeyContainer = sdl::vector<Key>>
using flat_multiset
= std::flat_multiset<Key, Compare, KeyContainer>;

} // namespace sdl

#endif // SDLPP_STD_FLAT_SET_HPP
