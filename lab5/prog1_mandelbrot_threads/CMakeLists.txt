cmake_minimum_required(VERSION 3.16)
project(mandelbrot_threads LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(mandelbrot
    main.cpp
    mandelbrotSerial.cpp
    mandelbrotThread.cpp
    ../common/ppm.cpp
)

target_include_directories(mandelbrot PRIVATE ../common)
target_compile_options(mandelbrot PRIVATE /02)
target_link_libraries(mandelbrot PRIVATE Threads::Threads)
