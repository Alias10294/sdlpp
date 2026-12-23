#include <chrono>
#include <iostream>
#include <sdlpp/sdl.hpp>
#include <sdlpp/main/main.hpp>

using namespace std::chrono_literals;
using namespace sdl::data_literals;

static
void
test_SDL3()
{
  auto start  = SDL_GetTicksNS();
  SDL_Delay(3000);
  auto finish = SDL_GetTicksNS();
  SDL_Log("approximately: %lluns", finish - start);

  start  = SDL_GetTicksNS();
  SDL_DelayNS(3000000000);
  finish = SDL_GetTicksNS();
  SDL_Log("regular:       %lluns", finish - start);

  start  = SDL_GetTicksNS();
  SDL_DelayPrecise(3000000000);
  finish = SDL_GetTicksNS();
  SDL_Log("precisely:     %lluns", finish - start);

  constexpr SDL_Rect r1{.x{1}, .y{1}, .w{2}, .h{1}};
  constexpr SDL_Rect r2{.x{0}, .y{0}, .w{5}, .h{2}};
  SDL_Rect b;
  SDL_GetRectUnion(&r1, &r2, &b);
  SDL_Log("%s", SDL_RectsEqual(&b, &r2) ? "true" : "false");

  SDL_Log("%s", SDL_GetPixelFormatName(SDL_PIXELFORMAT_RGBA32));
  SDL_Log("%u", SDL_BYTESPERPIXEL     (SDL_PIXELFORMAT_RGBA32));

  std::array<std::byte, 8> buffer{};
  auto             * const ios   {SDL_IOFromMem(buffer.data(), buffer.size())};

  SDL_WriteS32LE(ios, 42);
  SDL_WriteS32BE(ios, 42);

  SDL_Log("%d", *reinterpret_cast<int *>(buffer.data()));
  SDL_Log("%d", *reinterpret_cast<int *>(buffer.data() + 4));
  SDL_CloseIO(ios);

  auto const s1{SDL_CreateSurface(10, 10, SDL_PIXELFORMAT_RGBA32)};
  SDL_Log("%d x %d", s1->w, s1->h);

  int pow_remaining;
  int pow_percentage;
  SDL_GetPowerInfo(&pow_remaining, &pow_percentage);
  if (pow_percentage != -1)
    SDL_Log("remaining battery percentage: %d%%", pow_percentage);
  if (pow_remaining  != -1)
    SDL_Log("remaining time estimate:      %ds" , pow_remaining);
}

static
void
test_sdlpp()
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

  constexpr sdl::rect r1{1, 1, 2, 1};
  constexpr sdl::rect r2{0, 0, 5, 2};
  sdl::log("{}", sdl::rect::approximately_equal(sdl::rect::bounding(r1, r2), r2));

  sdl::log("{}", sdl::pixel_format::rgba32);
  sdl::log("{}", sdl::pixel_format::rgba32.bytes_per_pixel().value());

  std::array<std::byte, 8> buffer{};
  auto                     ios   {sdl::iostream::from_writable_bytes(std::span{buffer})};

  ios << std::endian::little << 42
      << std::endian::big    << 42;

  sdl::log("{}", *reinterpret_cast<int *>(buffer.data()));
  sdl::log("{}", *reinterpret_cast<int *>(buffer.data() + 4));

  sdl::surface const s1{10, 10, sdl::pixel_format::rgba32};
  sdl::log("{} x {}", s1.get_width(), s1.get_height());

  auto const power{sdl::get_power_info()};
  if (power.has_percentage_estimate    ())
    sdl::log("remaining battery percentage: {}%", *power.get_percentage_estimate    ());
  if (power.has_remaining_time_estimate())
    sdl::log("remaining time estimate:      {}" , *power.get_remaining_time_estimate());
}

int
sdl::main(
    int    ,
    char **)
{
  std::cout << "\nSDL3:\n";
  test_SDL3 ();
  std::cout << "\nSDL++:\n";
  test_sdlpp();

  return 0;
}
