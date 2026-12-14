# Out-of-tree consumer of an installed Guillaume.
#
# This project is NOT part of the main build. It checks that
# `find_package(guillaume)` works against an install prefix:
#
#   cmake --install build --prefix <prefix>
#   cmake -S tests/package_consumer -B build/package_consumer \
#       -DCMAKE_PREFIX_PATH=<prefix>
#   cmake --build build/package_consumer
#
# The configure currently fails in the installed utilityConfig.cmake, which
# requires a glm package that utility builds but never installs. See
# https://github.com/xider-group/utility/issues/163 and the "Troubleshooting"
# section of docs/GETTING_STARTED.md.
cmake_minimum_required(VERSION 3.10)

project(guillaume_package_consumer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(guillaume REQUIRED)

add_executable(${PROJECT_NAME} main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE guillaume::guillaume)
