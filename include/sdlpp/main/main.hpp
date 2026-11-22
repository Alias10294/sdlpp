#ifndef SDLPP_MAIN_MAIN_HPP
#define SDLPP_MAIN_MAIN_HPP

#include <thread>
#include "../init.hpp"
#include "../log.hpp"

#if defined(SDL_MAIN_USE_CALLBACKS) || defined(SDL_MAIN_HANDLED) || defined(SDL_MAIN_NOIMPL)
#error "sdl/main/main.hpp"
#endif

#include <SDL3/SDL_main.h>

#ifdef main
#undef main
#endif

namespace sdl
{
int
main(
    int    argc,
    char **argv);

} // namespace sdl


namespace sdl::detail
{
inline
int
main(
    int     const argc,
    char ** const argv)
{
  set_main_thread_to_this_thread();

  int res;

  try
  { res = sdl::main(argc, argv); }
  catch (...)
  { SDL_Quit(); return EXIT_FAILURE; }

  SDL_Quit();
  return res;
}

} // namespace sdl::detail

#if defined(SDL_MAIN_NEEDED) || defined(SDL_MAIN_AVAILABLE)
extern "C" SDLMAIN_DECLSPEC
int SDLCALL
SDL_main(
    int    argc,
    char **argv)
{ return sdl::detail::main(argc, argv); }

#else

int
main(
    int    argc,
    char **argv)
{ return sdl::detail::main(argc, argv); }

#endif

#endif // SDLPP_MAIN_MAIN_HPP
