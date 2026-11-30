#ifndef SDLPP_DETAIL_STRING_HPP
#define SDLPP_DETAIL_STRING_HPP

#include <concepts>
#include <string>
#include <type_traits>

namespace sdl::detail::string
{
[[nodiscard]] inline
char const *
get_c(
    char const *str)
noexcept
{ return str; }

template<
    typename Traits,
    typename Alloc>
[[nodiscard]]
char const *
get_c(
    std::basic_string<char, Traits, Alloc> const &str)
noexcept
{ return str.c_str(); }


template<
    typename T>
struct is_specialization_of_char_basic_string
  : std::false_type
{ };

template<
    typename T>
inline constexpr bool is_specialization_of_char_basic_string_v
{is_specialization_of_char_basic_string<T>::value};

template<
    typename T>
concept specialization_of_char_basic_string
= is_specialization_of_char_basic_string_v<T>;

template<
    typename Traits,
    typename Alloc>
struct is_specialization_of_char_basic_string<
    std::basic_string<char, Traits, Alloc>>
  : std::true_type
{ };


template<
    typename T>
concept as_c
=   std::convertible_to<T, char const *>
 || specialization_of_char_basic_string<std::remove_cvref_t<T>>;

} // namespace sdl::detail

#endif // SDLPP_DETAIL_STRING_HPP
