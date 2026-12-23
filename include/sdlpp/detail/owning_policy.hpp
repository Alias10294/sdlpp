#ifndef SDLPP_DETAIL_OWNING_POLICY_HPP
#define SDLPP_DETAIL_OWNING_POLICY_HPP

#include <cstdint>

namespace sdl::detail
{
enum class owning_policy
  : std::uint8_t
{ owner, reference, const_reference };

} // namespace sdl::detail

#endif // SDLPP_DETAIL_OWNING_POLICY_HPP