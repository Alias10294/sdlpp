#include <iostream>
#include <sdlpp/sdl.hpp>
#include <sdlpp/main/main.hpp>

int
sdl::main(
    int    ,
    char **)
{
  std::cout << "start \n";

  auto sys = sdl::init<sdl::init_audio | sdl::init_video>();

  sdl::run_on_main_thread(
      []{ std::cout << "running ...\n"; });

  std::cout << "finish\n";
  return 0;
}