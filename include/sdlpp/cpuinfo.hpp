#ifndef SDLPP_CPUINFO_HPP
#define SDLPP_CPUINFO_HPP

#include <SDL3/SDL_cpuinfo.h>
#include <cstddef>
#include "data.hpp"

namespace sdl
{
[[nodiscard]] inline
data::ubytes
cache_line_size()
{ return data::ubytes{SDL_GetCPUCacheLineSize()}; }


[[nodiscard]] inline
std::size_t
logical_core_count()
{ return SDL_GetNumLogicalCPUCores(); }


[[nodiscard]] inline
data::ubytes
simd_alignment()
{ return data::ubytes{SDL_GetSIMDAlignment()}; }


[[nodiscard]] inline
std::optional<data::ubytes>
system_page_size()
{
  auto const res{static_cast<std::size_t>(SDL_GetSystemPageSize())};
  if (!res)
    return std::nullopt;

  return data::ubytes{res};
}


[[nodiscard]] inline
data::umebibytes
system_ram()
{ return data::umebibytes{SDL_GetSystemRAM()}; }


[[nodiscard]] inline
bool
has_altivec()
{ return SDL_HasAltiVec(); }


[[nodiscard]] inline
bool
has_arm_simd()
{ return SDL_HasARMSIMD(); }


[[nodiscard]] inline
bool
has_avx()
{ return SDL_HasAVX(); }


[[nodiscard]] inline
bool
has_avx2()
{ return SDL_HasAVX2(); }


[[nodiscard]] inline
bool
has_avx512f()
{ return SDL_HasAVX512F(); }


[[nodiscard]] inline
bool
has_lasx()
{ return SDL_HasLASX(); }


[[nodiscard]] inline
bool
has_lsx()
{ return SDL_HasLSX(); }


[[nodiscard]] inline
bool
has_mmx()
{ return SDL_HasMMX(); }


[[nodiscard]] inline
bool
has_neon()
{ return SDL_HasNEON(); }


[[nodiscard]] inline
bool
has_sse()
{ return SDL_HasSSE(); }


[[nodiscard]] inline
bool
has_sse2()
{ return SDL_HasSSE2(); }


[[nodiscard]] inline
bool
has_sse3()
{ return SDL_HasSSE3(); }


[[nodiscard]] inline
bool
has_sse41()
{ return SDL_HasSSE41(); }


[[nodiscard]] inline
bool
has_sse42()
{ return SDL_HasSSE42(); }


[[nodiscard]] inline
bool
has_sve2()
{ return SDL_HasSSE2(); }

} // namespace sdl::cpu

#endif // SDLPP_CPUINFO_HPP
