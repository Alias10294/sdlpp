#ifndef SDLPP_MAIN_MAIN_HPP
#define SDLPP_MAIN_MAIN_HPP

#include "../init.hpp"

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
void
before_main()
noexcept
{ set_main_thread_to_this_thread(); }

inline
void
after_main()
noexcept
{ SDL_Quit(); }

inline
int
main(
    int     const argc,
    char ** const argv)
{
  before_main();

  int res;

  try
  { res = sdl::main(argc, argv); }
  catch (...)
  { after_main(); return EXIT_FAILURE; }

  after_main();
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
