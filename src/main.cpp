#include <chrono>
#include <iostream>
#include <sdlpp/sdl.hpp>
#include <sdlpp/main/main.hpp>

using namespace std::chrono_literals;
using namespace sdl::data_literals;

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

  constexpr sdl::rect r1{1, 1, 2, 1};
  constexpr sdl::rect r2{0, 0, 5, 2};
  sdl::log("{}", sdl::rect::approximately_equal(sdl::rect::bounding(r1, r2), r2));

  sdl::log("{}", sdl::pixel_format::rgba32);
  sdl::log("{}", sdl::pixel_format::rgba32.get_layout().value().bytes_per_pixel());

  constexpr auto mb{1_MB};
  constexpr auto b {45_B};
  constexpr auto d {mb - b};
  sdl::log("{}", d.count());

  std::array<std::byte, 8> buffer{};
  auto                     ios   {sdl::iostream::from_writable_bytes(std::as_writable_bytes(std::span{buffer}))};

  ios << std::endian::little << 42
      << std::endian::big    << 42;

  sdl::log("{}", *reinterpret_cast<int *>(buffer.data()));
  sdl::log("{}", *reinterpret_cast<int *>(buffer.data() + 4));
  return 0;
}
