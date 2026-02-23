cmake_minimum_required(VERSION 3.24)

project(AstroCosmicThemeSong
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# SFML 3 uses namespaced targets (SFML::Graphics, SFML::Audio, ...)
# See the SFML 3 migration guide for details.
find_package(SFML 3 REQUIRED COMPONENTS Graphics Audio)

add_executable(AstroCosmicThemeSong
    src/main.cpp
)

target_compile_features(AstroCosmicThemeSong PRIVATE cxx_std_26)

target_link_libraries(AstroCosmicThemeSong
    PRIVATE
        SFML::Graphics
        SFML::Audio
)

# Nice-to-have warnings
if (MSVC)
    target_compile_options(AstroCosmicThemeSong PRIVATE /W4)
else()
    target_compile_options(AstroCosmicThemeSong PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy shader + assets next to the executable for the easiest run experience.
add_custom_command(TARGET AstroCosmicThemeSong POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:AstroCosmicThemeSong>/shaders
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:AstroCosmicThemeSong>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders/scramble.frag
        $<TARGET_FILE_DIR:AstroCosmicThemeSong>/shaders/scramble.frag
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:AstroCosmicThemeSong>/assets
)
