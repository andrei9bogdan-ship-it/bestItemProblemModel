#CMake is not mandatory for your solution, this is provided simply for convenience
#You are welcome to return an xcode project or visual studio project file instead
cmake_minimum_required(VERSION 3.23)

project(
  BestItemProblem
  VERSION 1.0
  LANGUAGES CXX)

# Test executable (Catch2)
add_executable(BestItemProblem
                src/catch2/catch.hpp
                src/main.cpp
                src/bestItem.h
                src/bestItem.cpp
                src/findBestItemTests.cpp
)

set_target_properties(BestItemProblem PROPERTIES
  CXX_STANDARD 17
  CXX_EXTENSIONS OFF
)

include_directories(src)