project(
    'sdl++',
    'cpp',
    default_options: ['cpp_std=c++23'])


sdl3_dep = dependency('sdl3', fallback: ['sdl3', 'sdl3_dep'])


sdlpp_inc = include_directories('include')
sdlpp_src = files(
    'src/main.cpp')

sdlpp_exe = executable(
    'sdl++',
    sdlpp_src,
    include_directories: sdlpp_inc,
    dependencies: [sdl3_dep])
#   link_args: '-lstdc++exp') for <print>