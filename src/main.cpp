#include <iostream>
#include <thread>
#include <sdlpp/sdl.hpp>
#include <sdlpp/main/main.hpp>

#include "sdlpp/hints.hpp"
#include "sdlpp/time.hpp"

int
sdl::main(
    int    ,
    char **)
{
  sdl::version const current_version{sdl::get_version()};
  std::cout << (current_version >= sdl::compiled_version) << std::endl;

  auto        ev {sdl::init<sdl::init_events>()};
  std::atomic cnt{0};
  std::thread t1 {
      [&]
      {
        sdl::run_on_main_thread(
            ev,
            [&]{ std::cout << "[sync ] hello, world !\n"; cnt.fetch_add(1); });
      }};
  std::thread t2 {
      [&]
      {
        sdl::async_run_on_main_thread(
            ev,
            [&]{ std::cout << "[async] hello, world !\n"; cnt.fetch_add(1); });
      }};

  while (cnt.load() < 2)
  {
    SDL_PumpEvents();

    std::this_thread::sleep_for(std::chrono::milliseconds{1});
  }

  t1.join();
  t2.join();

  auto const start {sdl::clock::now()};
  sdl::this_thread::sleep_for(std::chrono::seconds{2});
  auto const finish{sdl::clock::now()};

  std::cout << std::chrono::duration_cast<std::chrono::seconds>(finish - start).count() << std::endl;

  return 0;
}
