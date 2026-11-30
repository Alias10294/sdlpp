#include <chrono>
#include <thread>
#include <sdlpp/sdl.hpp>
#include <sdlpp/main/main.hpp>

using namespace std::chrono_literals;

int
sdl::main(
    int    ,
    char **)
{
  auto start  = sdl::clock::now();
  sdl::this_thread::sleep_for_approximately(3s);
  auto finish = sdl::clock::now();
  sdl::log("approximately: {}", finish - start);

  start  = sdl::clock::now();
  sdl::this_thread::sleep_for(3s);
  finish = sdl::clock::now();
  sdl::log("regular:       {}", finish - start);

  start  = sdl::clock::now();
  sdl::this_thread::sleep_for_precisely(3s);
  finish = sdl::clock::now();
  sdl::log("precisely:     {}", finish - start);

  return 0;
}
