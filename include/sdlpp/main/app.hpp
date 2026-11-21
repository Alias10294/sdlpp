#ifndef SDLPP_MAIN_APP_HPP
#define SDLPP_MAIN_APP_HPP

#if defined(SDL_MAIN_HANDLED) || defined(SDL_MAIN_NOIMPL)
#error "sdl/app_main.hpp"
#endif

#ifndef SDL_MAIN_USE_CALLBACKS
#define SDL_MAIN_USE_CALLBACKS 1
#endif

#include <SDL3/SDL_main.h>

#ifdef main
#undef main
#endif


extern "C" SDLMAIN_DECLSPEC
SDL_AppResult SDLCALL
SDL_AppInit(
    void **appstate,
    int    argc,
    char **argv)
{ }

extern "C" SDLMAIN_DECLSPEC
SDL_AppResult SDLCALL
SDL_AppEvent(
    void      *appstate,
    SDL_Event *event)
{ }

extern "C" SDLMAIN_DECLSPEC
SDL_AppResult SDLCALL
SDL_AppIterate(
    void *appstate)
{ }

extern "C" SDLMAIN_DECLSPEC
SDL_AppResult SDLCALL
SDL_AppQuit(
    void         *appstate,
    SDL_AppResult result)
{ }

#endif // SDLPP_MAIN_APP_HPP
