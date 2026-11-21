#ifndef SDLPP_STD_FLAT_MAP_HPP
#define SDLPP_STD_FLAT_MAP_HPP

#include <functional>
#include <flat_map>
#include "vector.hpp"

namespace sdl
{
template<
    typename Key,
    typename T,
    typename Compare         = std::less  <Key>,
    typename KeyContainer    = sdl::vector<Key>,
    typename MappedContainer = sdl::vector<T>>
using flat_map
= std::flat_map<Key, T, Compare, KeyContainer, MappedContainer>;

template<
    typename Key,
    typename T,
    typename Compare         = std::less  <Key>,
    typename KeyContainer    = sdl::vector<Key>,
    typename MappedContainer = sdl::vector<T>>
using flat_multimap
= std::flat_multimap<Key, T, Compare, KeyContainer, MappedContainer>;

} // namespace sdl

#endif // SDLPP_STD_FLAT_MAP_HPP
