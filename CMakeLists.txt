cmake_minimum_required(VERSION 3.16)
project(OceanBreezeLibrary CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(library_cli main.cpp)

add_executable(library_server server.cpp)
target_link_libraries(library_server PRIVATE Threads::Threads)
if(WIN32)
  target_link_libraries(library_server PRIVATE ws2_32)
  target_compile_definitions(library_server PRIVATE _WIN32_WINNT=0x0A00)
  if(MSVC)
    target_compile_options(library_server PRIVATE /bigobj)
  endif()
endif()
