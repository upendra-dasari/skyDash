cmake_minimum_required(VERSION 3.10)
project(BirdGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# FIX 1: Threads — required for std::thread used in main.cpp (non-blocking input reader).
find_package(Threads REQUIRED)

# FIX 2: Use pkg-config to locate jsoncpp reliably.
#
# The original CMakeLists used:
#   find_package(jsoncpp REQUIRED)
#   target_link_libraries(bird_game jsoncpp)
#
# Problems with that approach:
#   a) The CMake imported target is "jsoncpp_lib" (Ubuntu/Debian) or
#      "jsoncpp::jsoncpp" (vcpkg) — not plain "jsoncpp".
#   b) It did not add the jsoncpp include directory, so #include <json/json.h>
#      would fail to resolve (the header lives at
#      /usr/include/jsoncpp/json/json.h on Ubuntu/Debian).
#
# pkg_check_modules solves both: it provides JSONCPP_INCLUDE_DIRS
# (e.g. /usr/include/jsoncpp) so <json/json.h> resolves correctly,
# and JSONCPP_LINK_LIBRARIES for the linker — no manual target-name guessing.

find_package(PkgConfig REQUIRED)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)

# Source files
add_executable(bird_game
    main.cpp
    bird_game.cpp
)

# Include paths: project root + jsoncpp headers
target_include_directories(bird_game PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${JSONCPP_INCLUDE_DIRS}
)

# Link: jsoncpp + pthreads
target_link_libraries(bird_game
    ${JSONCPP_LINK_LIBRARIES}
    Threads::Threads
)

# Pass any extra compiler flags jsoncpp requires (usually empty)
target_compile_options(bird_game PRIVATE ${JSONCPP_CFLAGS_OTHER})
