cmake_minimum_required(VERSION 3.15)
project(snake_cpp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Try SFML 3 first (capitalized components and imported targets SFML::*)
find_package(SFML 3 QUIET COMPONENTS Graphics Window System)

if (SFML_FOUND)
    message(STATUS "Using SFML ${SFML_VERSION} (3.x)")
else()
    # Fallback to SFML 2.x (lowercase components and raw libs sfml-*)
    find_package(SFML 2.5 REQUIRED COMPONENTS graphics window system)
    set(SFML_VERSION "2.x")
    message(STATUS "Using SFML ${SFML_VERSION}")
endif()

add_executable(snake_cpp src/main.cpp
        src/main.cpp)

if (TARGET SFML::Graphics)
    # SFML 3.x style linking
    target_link_libraries(snake_cpp PRIVATE SFML::Graphics SFML::Window SFML::System)
else()
    # SFML 2.x style linking
    target_link_libraries(snake_cpp PRIVATE sfml-graphics sfml-window sfml-system)
endif()

# (Optional) Help the app find frameworks on macOS bundles
if(APPLE)
    set_target_properties(snake_cpp PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_GUI_IDENTIFIER com.example.snake)
endif()
